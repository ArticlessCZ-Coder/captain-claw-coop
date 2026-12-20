#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include "Internet.h"
#include "Online.h"
#include "OnlineView.h"
#include "BaseGameApp.h"
#include "BaseGameLogic.h"
#include "Solo.h"
#include "../Events/Events.h"
#include "../Events/EventMgr.h"
#include "../Util/Gamepad.h"
#include <SDL2/SDL_ttf.h>
#include <string>
#include <algorithm>
#include <fstream>

namespace
{
    // The game owns one companion. Closing stdin also ends it on game exit.
    struct Link
    {
        HANDLE process = nullptr, input = nullptr, output = nullptr;
        std::string partial; // Worker responses can span multiple pipe reads.
        void Close()
        {
            for (auto h : {input,output,process}) if (h) CloseHandle(h);
            input = output = process = nullptr;
            partial.clear();
        }
        ~Link() { Close(); }
        bool Start(const std::string& command)
        {
            SECURITY_ATTRIBUTES sa = {sizeof(sa),nullptr,TRUE};
            HANDLE read = nullptr, write = nullptr;
            bool ok = CreatePipe(&read,&input,&sa,0) &&
                CreatePipe(&output,&write,&sa,0) &&
                SetHandleInformation(input,HANDLE_FLAG_INHERIT,0) &&
                SetHandleInformation(output,HANDLE_FLAG_INHERIT,0);
            STARTUPINFOW si = {};
            si.cb = sizeof(si);
            si.dwFlags = STARTF_USESTDHANDLES;
            si.hStdInput = read;
            si.hStdOutput = si.hStdError = write;
            PROCESS_INFORMATION pi = {};
            // No code, credentials or other player data on the command line.
            ok = ok && CreateProcessW(L".\\claw-link.exe",nullptr,nullptr,nullptr,TRUE,
                CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi);
            if (read) CloseHandle(read);
            if (write) CloseHandle(write);
            if (ok)
            {
                CloseHandle(pi.hThread);
                process = pi.hProcess;
                DWORD sent = 0;
                ok = WriteFile(input,command.data(),DWORD(command.size()),&sent,nullptr) && sent == command.size();
            }
            if (!ok) Close();
            return ok;
        }
        // Never block the frame loop on DNS, ICE or room polling.
        std::string Next()
        {
            DWORD available = 0;
            if (PeekNamedPipe(output,nullptr,0,nullptr,&available,nullptr) && available)
            {
                char buf[128];
                DWORD size = 0;
                if (ReadFile(output,buf,std::min<DWORD>(sizeof(buf),available),&size,nullptr))
                    partial.append(buf,size);
            }
            auto end = partial.find('\n');
            if (end != std::string::npos)
            {
                auto line = partial.substr(0,end);
                partial.erase(0,end+1);
                return line;
            }
            if (partial.size()>256 || WaitForSingleObject(process,0)==WAIT_OBJECT_0) return "ERROR LOST";
            return "";
        }
    } link;
    enum class Phase { Off, Editing, Connecting, Waiting, Selecting, Watching, Playing, Failed };
    Phase phase = Phase::Off;
    Uint32 missingSince = 0; // Bound reconnection attempts during play.
    bool showStats=false; // Local preference only, never sent to the other player.
    // Read once. Players can compare the installed build before starting a room.
    const std::string& BuildName()
    {
        static std::string version=[] {
            std::ifstream in("version.txt");
            std::string label;
            if (!(in>>label) || label.size()!=15 || label[0]!='v' ||
                label.find_first_not_of("v0123456789.")!=std::string::npos) return std::string("dev");
            return label;
        }();
        return version;
    }
    bool usingRelay = false; // Show fallback progress while both peers pair.
    bool hosting = false; // Determines which game role the companion forwards.
    int device = -1; // Device that selected the online menu item.
    std::string code, message; // Short-lived display state, never logged.
    const std::string letters = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    size_t cursor = 0; // Current character for controller entry.

    void Fail(const std::string& reason)
    {
        LOG("[ONLINE] Failed: " + reason);
        Online::EndRoom();
        phase = Phase::Failed;
        message = reason;
    }

    // The host socket must exist before its port can be sent over the pipe.
    void Connect()
    {
        if (GetFileAttributesW(L"online-service.txt")==INVALID_FILE_ATTRIBUTES)
            return Fail("Online service not configured");
        if (hosting && !Online::StartHost()) return Fail("Cannot start game connection");
        const auto cmd = hosting ? "host " + std::to_string(Online::LocalPort()) : "join " + code;
        if (!link.Start(cmd+"\n")) return Fail("Missing or unavailable claw-link.exe");
        LOG(std::string("[ONLINE] Link started as ") + (hosting ? "host" : "guest") + ", build " + BuildName());
        phase = Phase::Connecting;
        usingRelay = false;
        message = "Connecting...";
    }

    std::string Formatted()
    {
        return code.size()>4 ? code.substr(0,4)+"-"+code.substr(4) : code;
    }
}

namespace Online
{
    void EndRoom()
    {
        if (phase==Phase::Off && !link.process) return;
        missingSince=0;
        link.Close();
        ResetTransport();
        phase = Phase::Off;
        code.clear();
    }

    void OpenRoom(bool host, int source)
    {
        EndRoom();
        hosting = host;
        device = source;
        phase = Phase::Editing;
        cursor = 0;
        message = "Enter room code";
        if (hosting) Connect();
    }

    bool RoomVisible()
    {
        return phase!=Phase::Off && phase!=Phase::Selecting && phase!=Phase::Playing;
    }

    // Menus remain cancellable during both matchmaking and ICE negotiation.
    bool RoomEvent(const SDL_Event& event)
    {
        if (!RoomVisible()) return false;
        if (event.type!=SDL_KEYDOWN || event.key.repeat) return true;
        auto key = event.key.keysym.sym;
        if (key==SDLK_ESCAPE) { EndRoom(); return true; }
        bool confirm = key==SDLK_RETURN || key==SDLK_KP_ENTER;
        if (phase==Phase::Failed && confirm) OpenRoom(hosting,device);
        else if (phase==Phase::Waiting && (confirm || key==SDLK_c))
            message = SDL_SetClipboardText(Formatted().c_str())==0 ? "Copied! Waiting for Scarlet..." : "Copy failed";
        else if (phase==Phase::Editing)
        {
            if (confirm)
            {
                if (code.size()==8) Connect();
                else message = "Enter all eight characters";
            }
            else if (key==SDLK_v && (event.key.keysym.mod & KMOD_CTRL))
            {
                char* clip = SDL_GetClipboardText();
                code.clear();
                if (clip) for (auto p=clip; *p; ++p)
                {
                    if (*p=='-' || *p==' ') continue;
                    char ch = char(SDL_toupper((unsigned char)*p));
                    if (code.size()==8 || letters.find(ch)==std::string::npos) { code.clear(); break; }
                    code+=ch;
                }
                SDL_free(clip);
                cursor = code.size();
                message = cursor==8 ? "Ready to connect" : "Invalid room code";
            }
            else if (key==SDLK_BACKSPACE || key==SDLK_LEFT)
            {
                if (cursor) --cursor;
                code.resize(cursor);
            }
            else if (key==SDLK_RIGHT && cursor<8)
            {
                if (cursor==code.size()) code+='A';
                ++cursor;
            }
            else if ((key==SDLK_UP || key==SDLK_DOWN) && cursor<8)
            {
                if (cursor==code.size()) code+='A';
                else code[cursor]=letters[(letters.find(code[cursor])+(key==SDLK_UP?1:31))%32];
            }
            else if (key>0 && key<128 && cursor<8)
            {
                char c = char(SDL_toupper(key));
                if (letters.find(c)!=std::string::npos) {code.resize(cursor);code+=c;++cursor;}
            }
        }
        return true;
    }

    // Stop only this session. The standalone loopback test keeps its quit shortcut.
    bool LeaveGuest()
    {
        if (phase!=Phase::Playing || hosting) return false;
        EndRoom();
        IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Enter_Menu()));
        return true;
    }

    bool WaitingForInput()
    {
        return phase==Phase::Playing && hosting && missingSince!=0;
    }

    // A right stick click is available even when both players use gamepads.
    bool StatsEvent(const SDL_Event& event)
    {
        if (phase!=Phase::Playing) return false;
        if ((event.type==SDL_KEYDOWN && !event.key.repeat && event.key.keysym.sym==SDLK_F3) ||
            (event.type==SDL_CONTROLLERBUTTONDOWN && event.cbutton.button==SDL_CONTROLLER_BUTTON_RIGHTSTICK))
        {
            showStats=!showStats;
            LOG(showStats ? "[ONLINE] Stats on" : "[ONLINE] Stats off");
            return true;
        }
        return false;
    }

    // Draw a short connection status over the last good frame.
    void DrawConnection(SDL_Renderer* renderer)
    {
        if (phase!=Phase::Playing || (!missingSince && !HostIdle() && !showStats)) return;
        auto status=BuildName()+"   "+(hosting?"Host":"Guest")+"   RTT "+
            (RoundTrip()?std::to_string(RoundTrip())+" ms":"...");
        if (HostIdle()) status="Waiting for host...";
        if (missingSince) status="Reconnecting...";
        auto font=g_pApp->GetConsoleFont();
        if (!font) return;
        auto surface=TTF_RenderUTF8_Blended(font,status.c_str(),
            SDL_Color{255,224,142,255});
        if (!surface) return;
        auto texture=SDL_CreateTextureFromSurface(renderer,surface);
        int w,h;
        SDL_GetRendererOutputSize(renderer,&w,&h);
        float sx,sy;
        SDL_RenderGetScale(renderer,&sx,&sy);
        SDL_Rect dst={int((w/sx-surface->w)/2),int(h/sy)-surface->h-8,surface->w,surface->h};
        SDL_FreeSurface(surface);
        if (!texture) return;
        SDL_SetRenderDrawColor(renderer,32,14,4,255);
        SDL_RenderFillRect(renderer,&dst);
        SDL_RenderCopy(renderer,texture,nullptr,&dst);
        SDL_DestroyTexture(texture);
    }

    // A guest starts only after receiving a complete frame from the chosen map.
    void PumpRoom()
    {
        if (!link.process) return;
        auto logic = g_pApp->GetGameLogic();
        auto state = logic->GetGameState();
        if (phase==Phase::Playing && (state==GameState_LoadingMenu || state==GameState_Menu))
        { EndRoom(); return; }
        if (phase==Phase::Playing && state==GameState_IngameRunning && MissingPeer())
        {
            if (!missingSince) missingSince=SDL_GetTicks();
            if (SDL_GetTicks()-missingSince>20000)
            {
                IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Enter_Menu()));
                return Fail("Connection timed out");
            }
        }
        else missingSince=0;
        const auto line = link.Next();
        // Companion diagnostics never contain the room code or addresses.
        if (line.find("INFO ")==0) LOG("[ONLINE] Link: " + line.substr(5));
        if (line=="INFO trying encrypted WebSocket relay")
        {
            usingRelay=true;
            phase=Phase::Connecting;
            message="Trying backup connection...";
        }
        if (line.find("ERROR ")==0)
        {
            LOG("[ONLINE] Link: " + line);
            if (phase==Phase::Playing)
                IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Enter_Menu()));
            if (phase==Phase::Selecting)
                IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Menu_SwitchPage("MenuPage_OnlineCoop")));
            if (line=="ERROR DIRECT") return Fail("Direct link failed. Update both games");
            if (line=="ERROR RELAY") return Fail("Backup failed. Try a new code");
            if (line=="ERROR FULL") return Fail("Room is full");
            if (line=="ERROR INVALID") return Fail("Invalid or expired code");
            if (line=="ERROR VERSION") return Fail("Different builds. Run Update.exe");
            if (line=="ERROR SERVICE") return Fail("Online service unavailable");
            if (line=="ERROR LIMIT") return Fail("Too many attempts. Try later");
            return Fail("Connection lost or timed out");
        }
        if (line.find("CODE ")==0 && hosting)
        {
            code=line.substr(5);
            message="Waiting for Scarlet...";
            phase=Phase::Waiting;
            LOG("[ONLINE] Room created, waiting for the guest");
        }
        if (line.find("READY ")==0)
        {
            SelectedHero()=SoloHero::Claw;
            code.clear();
            if (hosting)
            {
                Gamepad::Assign(device,0);
                phase=Phase::Selecting;
                IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Menu_SwitchPage("MenuPage_LocalCoop")));
            }
            else
            {
                if (!StartViewer(line.c_str()+6)) return Fail("Cannot start viewer");
                Gamepad::Assign(Gamepad::Keyboard,device<0?0:device);
                phase=Phase::Watching;
                message="Connected! Host is choosing a level";
            }
            if (usingRelay) { LOG("[ONLINE] Relay connected"); }
            else { LOG("[ONLINE] WebRTC connected"); }
        }
        if (phase==Phase::Selecting && state==GameState_IngameRunning)
        {
            phase=Phase::Playing;
            LOG("[ONLINE] Host level running");
        }
        if (phase==Phase::Watching)
        {
            TickViewer();
            int level=ReceivedLevel();
            if (level)
            {
                logic->SelectCampaign(true);
                phase=Phase::Playing;
                LOG("[ONLINE] Host chose level " + std::to_string(level));
                IEventMgr::Get()->VQueueEvent(IEventDataPtr(new EventData_Menu_LoadGame(level,true,0)));
            }
        }
    }

    // Render text on the original campaign background using its gold palette.
    void DrawRoom(SDL_Renderer* renderer)
    {
        int w,h;
        SDL_GetRendererOutputSize(renderer,&w,&h);
        auto draw=[&](std::string text,int y,int height)
        {
            if (text.empty()) return;
            auto font=g_pApp->GetConsoleFont();
            if (!font) return;
            auto surf=TTF_RenderUTF8_Blended(font,text.c_str(),SDL_Color{255,224,142,255});
            if (!surf) return;
            auto tex=SDL_CreateTextureFromSurface(renderer,surf);
            const int wide=std::min(w*9/10,h*height*surf->w/(480*surf->h));
            SDL_Rect dst={(w-wide)/2,h*y/480,wide,h*height/480};
            SDL_FreeSurface(surf);
            if (!tex) return;
            SDL_SetTextureColorMod(tex,30,10,5);
            SDL_RenderCopy(renderer,tex,nullptr,&dst);
            dst.x-=2;dst.y-=2;
            SDL_SetTextureColorMod(tex,255,255,255);
            SDL_RenderCopy(renderer,tex,nullptr,&dst);
            SDL_DestroyTexture(tex);
        };
        draw(message,206,23);
        auto shown=Formatted();
        if (phase==Phase::Editing)
        {
            std::string padded=code+std::string(8-code.size(),'_');
            if (cursor<8 && SDL_GetTicks()%900<300) padded[cursor]=' ';
            shown=padded.substr(0,4)+"-"+padded.substr(4);
        }
        draw(shown,239,38);
        if (phase==Phase::Editing)
        {
            draw("Ctrl+V / D-pad: up, down, right",298,17);
            draw("A / Enter: Connect",324,20);
        }
        if (phase==Phase::Waiting) draw("A / Enter: Copy Code",302,20);
        if (phase==Phase::Failed) draw("A / Enter: Retry",302,20);
        draw("B / Esc: Back",361,17);
        draw("Build "+BuildName(),409,15);
    }
}
