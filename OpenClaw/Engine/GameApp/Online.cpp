// Keep Winsock isolated from the existing SDL/Windows include order.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include "Online.h"
#include "../Audio/Audio.h"
#include "../Resource/Loaders/WavLoader.h"
#include "Internet.h"
#include "../Events/Events.h"
#include "../Events/EventMgr.h"
#include "BaseGameApp.h"
#include "BaseGameLogic.h"
#include "Coop.h"
#include "../Util/Gamepad.h"
#include "../Actor/Actor.h"
#include "../Actor/Components/PositionComponent.h"
#include "../Actor/Components/ControllerComponents/HealthComponent.h"
#include "OnlineView.h"
#include "../Graphics2D/Image.h"
#include "../Resource/ResourceCache.h"
#include "../Resource/Loaders/PidLoader.h"
#include "../Actor/Components/ControllerComponents/ScoreComponent.h"
#include "../Actor/Components/ControllerComponents/AmmoComponent.h"
#include "../Actor/Components/ControllerComponents/LifeComponent.h"
#include "../UserInterface/HumanView.h"
#include "../UserInterface/GameHUD.h"
#include "../Scene/SceneNodes.h"
#include <SDL2/SDL2_gfxPrimitives.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstdint>
#include <string>

namespace
{
    using Word = std::uint32_t;
    // Fixed-width network-order words. No native structs or pointers on wire.
    constexpr Word Magic = 0x434C4157; // CLAW
    constexpr Word Version = 1;
    enum Message : Word { Hello = 1, Welcome, WrongVersion, Input, Snapshot, Leave, ViewHello, Draw, Sound, Ping, Pong };
    enum Button : Word { Jump = 1, Attack = 2, Shoot = 4, Block = 8, Cycle = 16, Regroup = 32 };
    constexpr unsigned SnapshotMs = 50; // 20 Hz
    constexpr unsigned NeutralMs = 250; // Never keep moving on lost input.
    constexpr unsigned DropMs = 3000; // Release the slot on client exit.
    constexpr unsigned MaxPackets = 32; // Bound work per game tick.

    // One session per host process. The socket outlives level transitions.
    struct Host
    {
        SOCKET socketId = INVALID_SOCKET;
        sockaddr_in peer = {};
        Word session = 0, lastInput = 0, sequence = 0;
        Word lastSeen = 0, lastSent = 0;
        Word held = 0, pressed = 0;
        int x = 0, y = 0;
        bool playing = false;
        ~Host()
        {
            if (socketId != INVALID_SOCKET) { closesocket(socketId); WSACleanup(); }
        }
        void Neutral() { x = y = 0; held = pressed = 0; }
        void Drop()
        {
            Neutral();
            session = lastInput = 0;
            LOG("[ONLINE] Partner disconnected");
        }
    };
    Host host;
    // Timestamp echoed unchanged by the guest. Only the host measures elapsed time.
    struct Timing
    {
        Word sent=0, average=0; // Milliseconds. Zero means no complete round trip yet.
        bool outstanding=false;
        void Send(Message type,Word token,Word timestamp)
        {
            Word data[]={Magic,Version,type,token,timestamp,average};
            for (auto& field : data) field=htonl(field);
            sendto(host.socketId,reinterpret_cast<const char*>(data),sizeof(data),0,
                reinterpret_cast<const sockaddr*>(&host.peer),sizeof(host.peer));
        }
    };
    Timing timing;
    // Each chunk fits in 1200 bytes, including a repeated frame header.
    constexpr int HeaderWords = 16, SpriteWords = 6, PerChunk = 46, MaxChunks = 16;
    constexpr int Capacity = HeaderWords + SpriteWords * PerChunk;
    constexpr Word PoseBase = 0x10000000;
    using Sprite = std::array<Word, SpriteWords>;
    struct ViewFrame
    {
        Word seq = 0, arrived = 0;
        int x = 0, y = 0;
        Word score = 0, lives = 0, weapon = 0, ammo = 0, flags = 0;
        std::vector<Sprite> sprites;
    };

    // Never accept a path over the network. Both ends index the same local
    // archive alphabetically and reserve a disjoint range for Scarlet PNGs.
    struct Catalog
    {
        std::vector<std::string> paths;
        std::map<const Image*, Word> ids;
        std::map<Word, std::weak_ptr<Image>> images;
        void Init()
        {
            if (!paths.empty()) return;
            paths = g_pApp->GetResourceCache()->Match("*.pid");
            std::sort(paths.begin(), paths.end());
            LOG("[ONLINE] Local PID count " + std::to_string(paths.size()));
        }
        std::shared_ptr<Image> Resolve(Word id)
        {
            auto it = images.find(id);
            if (it != images.end())
                if (auto image = it->second.lock()) return image;
            if (id == 0 || id > paths.size()) return nullptr;
            return PidResourceLoader::LoadAndReturnImage(paths[id-1].c_str(), g_pApp->GetCurrentPalette());
        }
    };
    Catalog catalog;
    std::vector<Sprite> drawList;
    bool recording = false, wantsView = false;

    // A client owns no gameplay state. Only complete frames are displayed.
    struct ViewerState
    {
        bool enabled = false, joined = false;
        Word completeFrames = 0;
        Word token = 0, nextInput = 0, lastSend = 0, lastPacket = 0, lastBits = 0;
        Word receivedMask = 0, chunkCount = 0, stateSeq = 0;
        ViewFrame pending, current, previous;
        std::map<Word, Sprite> priorPositions;
        int health = 100;
    };
    ViewerState client;

    // Stable identifiers let two installations omit optional takes independently.
    // Always resolve against local files. The wire never carries a file name.
    Word SoundId(const std::string& path)
    {
        Word id = 2166136261u; // FNV-1a, only for matching resource names.
        for (unsigned char c : path)
            id = (id ^ Word(SDL_tolower(c))) * 16777619u;
        return id;
    }

    struct AudioStream
    {
        using Cue = std::array<Word, 10>; // header, serial, map, sound, volume, angle, distance
        std::map<Word,std::string> files; // Built lazily on the viewer.
        std::vector<Cue> recent, pending; // Repeat over three snapshots to absorb loss.
        Word serial = 0, highest = 0;
        std::array<Word,64> seen = {}; // Accept reordered packets once per serial.
        bool voiceLogged = false, effectLogged = false;

        void Index()
        {
            for (auto path : g_pApp->GetResourceCache()->Match("*.wav"))
            {
                if (path.empty()) continue;
                if (path.front()!='/') path.insert(0,"/");
                files.emplace(SoundId(path),path);
            }
            for (const std::string dir : {"duo-voice/","scarlet-voice/"})
            {
                WIN32_FIND_DATAA data = {};
                auto search=FindFirstFileA((dir+"*.wav").c_str(),&data);
                if (search==INVALID_HANDLE_VALUE) continue;
                do {
                    if (data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) continue;
                    const auto path=dir+data.cFileName;
                    files.emplace(SoundId(path),path);
                } while (FindNextFileA(search,&data));
                FindClose(search);
            }
        }

        void Send()
        {
            for (auto cue : recent)
            {
                for (auto& field : cue) field=htonl(field);
                sendto(host.socketId,reinterpret_cast<const char*>(cue.data()),sizeof(cue),0,
                    reinterpret_cast<const sockaddr*>(&host.peer),sizeof(host.peer));
            }
        }

        void Receive(const Word* msg)
        {
            if (!msg[4] || msg[5]<1 || msg[5]>11 || msg[7]>255 || msg[8]>720 || msg[9]>255) return;
            const Word id=msg[4];
            if (highest>=id && highest-id>=seen.size()) return;
            if (seen[id%seen.size()]==id || pending.size()>=24) return;
            seen[id%seen.size()]=id;
            if (id>highest) highest=id;
            Cue cue;
            std::copy(msg,msg+cue.size(),cue.begin());
            pending.push_back(cue);
        }

        // Defer opening lines while the client is still loading its level.
        void Play(int level)
        {
            if (pending.empty()) return;
            if (files.empty()) Index();
            for (const auto& cue : pending)
            {
                if (int(cue[5])!=level) continue;
                auto it=files.find(cue[6]);
                if (it==files.end()) continue;
                auto wav=WavResourceLoader::LoadAndReturnSound(it->second.c_str());
                if (!wav) continue;
                SoundProperties props;
                props.volume=int(cue[7]);
                props.angle=int(cue[8]);
                props.distance=int(cue[9]);
                if (g_pApp->GetAudio()->PlaySound(wav.get(),props))
                {
                    bool disk=it->second.front()!='/';
                    bool& logged=disk?voiceLogged:effectLogged;
                    if (!logged) LOG(disk ? "[ONLINE] Remote voice played" : "[ONLINE] Remote effect played");
                    logged=true;
                }
            }
            pending.clear();
        }
    };
    AudioStream audio;
    // Keep at most three batches of eight cues so a busy frame cannot starve input.
    std::array<unsigned,3> batches = {};



    // Header only replies are also used before the peer is accepted.
    void Reply(const sockaddr_in& to, Message type, Word session)
    {
        Word msg[] = {htonl(Magic), htonl(Version), htonl(type), htonl(session)};
        sendto(host.socketId, reinterpret_cast<const char*>(msg), sizeof(msg), 0,
            reinterpret_cast<const sockaddr*>(&to), sizeof(to));
    }

    void Receive(const sockaddr_in& from, Word* msg, int bytes, Word now)
    {
        if (bytes != 16 && bytes != 24) return;
        for (int i = 0; i < bytes / 4; ++i) msg[i] = ntohl(msg[i]);
        if (msg[0] != Magic || !msg[3]) return;
        const bool same = host.session == msg[3] && from.sin_port == host.peer.sin_port &&
            from.sin_addr.s_addr == host.peer.sin_addr.s_addr;
        if ((msg[2] == Hello || msg[2] == ViewHello) && bytes == 16)
        {
            if (msg[1] != Version) { Reply(from, WrongVersion, msg[3]); return; }
            if (host.session && !same) return;
            if (!same)
            {
                wantsView = msg[2] == ViewHello;
                host.peer = from;
                host.session = msg[3];
                host.lastSeen = now;
                host.lastSent = now - SnapshotMs;
                LOG("[ONLINE] Partner joined");
            }
            Reply(from, Welcome, msg[3]);
            return;
        }
        if (!same || msg[1] != Version) return;
        if (msg[2] == Leave && bytes == 16) { host.Drop(); return; }
        if (msg[2]==Pong && bytes==24 && timing.outstanding && msg[4]==timing.sent)
        {
            timing.outstanding=false;
            const Word sample=now==timing.sent ? 1 : now-timing.sent;
            if (sample<1000)
            {
                if (!timing.average) LOG("[ONLINE] First RTT " + std::to_string(sample) + " ms");
                timing.average=timing.average ? (3*timing.average+sample+2)/4 : sample;
            }
            return;
        }
        if (msg[2] != Input || bytes != 24) return;
        const Word delta = msg[4] - host.lastInput;
        if (!delta || delta >= 0x80000000u) return; // Old or duplicate packet.
        const Word bits = msg[5];
        if (bits >= 1024 || (bits & 3) == 3 || ((bits >> 2) & 3) == 3) return;
        host.lastInput = msg[4];
        host.lastSeen = now;
        if (!host.playing) return;
        host.x = int(bits & 3) - 1;
        host.y = int((bits >> 2) & 3) - 1;
        const Word held = bits >> 4;
        host.pressed |= held & ~host.held;
        host.held = held;
    }
}

namespace Online
{
    // Bound only to the loopback adapter; the bridge handles all public traffic.
    int LocalPort()
    {
        sockaddr_in local = {};
        int size = sizeof(local);
        return getsockname(host.socketId,reinterpret_cast<sockaddr*>(&local),&size) ? 0 : ntohs(local.sin_port);
    }

    void ResetTransport()
    {
        CloseViewer();
        if (host.socketId != INVALID_SOCKET) { closesocket(host.socketId); WSACleanup(); }
        host = Host();
        timing = Timing();
        client = ViewerState();
        recording = wantsView = false;
        catalog = Catalog();
        audio = AudioStream();
        batches = {};
        drawList.clear();
    }

    // Distinguish a paused host (heartbeats but no frames) from packet loss.
    bool MissingPeer()
    {
        const auto now=SDL_GetTicks();
        return Viewer() ? !client.joined || now-client.lastPacket>1500 :
            !host.session || now-host.lastSeen>1500;
    }

    bool HostIdle()
    {
        return Viewer() && client.current.seq && SDL_GetTicks()-client.current.arrived>1000;
    }

    unsigned RoundTrip() { return timing.average; }

    int ReceivedLevel() { return int(client.current.flags >> 8); }

    bool StartHost()
    {
        WSADATA data;
        if (WSAStartup(MAKEWORD(2,2), &data)) return false;
        host.socketId = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (host.socketId == INVALID_SOCKET) { WSACleanup(); return false; }
        sockaddr_in local = {};
        local.sin_family = AF_INET;
        local.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        int size = sizeof(local);
        u_long nonblocking = 1;
        if (bind(host.socketId, reinterpret_cast<sockaddr*>(&local), size) ||
            getsockname(host.socketId, reinterpret_cast<sockaddr*>(&local), &size) ||
            ioctlsocket(host.socketId, FIONBIO, &nonblocking)) { ResetTransport(); return false; }
        LOG("[ONLINE] Loopback port " + std::to_string(ntohs(local.sin_port)));
        return true;
    }

    // Poll even while paused, but discard movement outside live gameplay.
    void Poll(bool playing)
    {
        if (host.socketId == INVALID_SOCKET || Viewer()) return;
        const Word now = SDL_GetTicks();
        host.playing = playing && Coop().ready;
        if (!host.playing || now - host.lastSeen >= NeutralMs) host.Neutral();
        if (host.session && now - host.lastSeen >= DropMs) host.Drop();
        if (host.session && wantsView && now-timing.sent>=1000)
        {
            timing.sent=now;
            timing.outstanding=true;
            timing.Send(Ping,host.session,now);
        }
        // Keep the guest connected while the host selects a level or pauses.
        if (host.session && !host.playing && now-host.lastSent >= 500)
        {
            Reply(host.peer,Welcome,host.session);
            host.lastSent=now;
        }
        for (unsigned i = 0; i < MaxPackets; ++i)
        {
            sockaddr_in source = {};
            int size = sizeof(source);
            Word msg[7] = {};
            int bytes = recvfrom(host.socketId, reinterpret_cast<char*>(msg), sizeof(msg), 0,
                reinterpret_cast<sockaddr*>(&source), &size);
            if (bytes == SOCKET_ERROR) break;
            Receive(source, msg, bytes, now);
        }
    }

    bool ReadPartner(GamepadState& pad)
    {
        if (host.socketId == INVALID_SOCKET || Viewer()) return false;
        pad = GamepadState();
        if (!host.session || !host.playing) return true;
        pad.bConnected = true;
        pad.moveX = host.x;
        pad.moveY = host.y;
        pad.bJump = (host.held & Jump) != 0;
        pad.bAttack = (host.held & Attack) != 0;
        pad.bStab = (host.held & Shoot) != 0;
        pad.bBlock = (host.held & Block) != 0;
        pad.bNextWeapon = (host.held & Cycle) != 0;
        pad.bRegroup = (host.held & Regroup) != 0;
        pad.bJumpPressed = (host.pressed & Jump) != 0;
        pad.bAttackPressed = (host.pressed & Attack) != 0;
        pad.bStabPressed = (host.pressed & Shoot) != 0;
        pad.bNextWeaponPressed = (host.pressed & Cycle) != 0;
        pad.bRegroupPressed = (host.pressed & Regroup) != 0;
        host.pressed = 0;
        return true;
    }

    // Queue only events accepted by the host rather than independently rolling voices.
    void QueueSound(const std::string& path,const SoundProperties& props)
    {
        if (!host.session || !wantsView || !host.playing || Viewer() || props.loops || batches[2]>=8) return;
        auto map=g_pApp->GetGameLogic()->GetCurrentLevelData();
        if (!map) return;
        audio.recent.push_back({Magic,Version,Sound,host.session,++audio.serial,
            Word(map->GetLevelNumber()),SoundId(path),Word(props.volume),Word(props.angle),Word(props.distance)});
        ++batches[2];
    }

    // Coordinates use whole pixels. Each snapshot acknowledges the latest input.
    void Publish()
    {
        if (!host.session || !Coop().ready || !host.playing) return;
        const Word now = SDL_GetTicks();
        if (now - host.lastSent < SnapshotMs) return;
        auto claw = g_pApp->GetGameLogic()->GetClawActor();
        if (!claw) return;
        auto hp = MakeStrongPtr(claw->GetComponent<HealthComponent>());
        if (!hp) return;
        const auto p = claw->GetPositionComponent()->GetPosition();
        const auto& team = Coop();
        Word msg[] = {Magic, Version, Snapshot, host.session, ++host.sequence, host.lastInput,
            now, Word(int(p.x)), Word(int(p.y)), Word(hp->GetHealth()),
            Word(int(team.position.x)), Word(int(team.position.y)), Word(team.health),
            Word(team.weapon), Word(team.ammo), Word(team.bubble)};
        for (auto& field : msg) field = htonl(field);
        sendto(host.socketId, reinterpret_cast<const char*>(msg), sizeof(msg), 0,
            reinterpret_cast<const sockaddr*>(&host.peer), sizeof(host.peer));
        host.lastSent = now;
        if (wantsView)
        {
            audio.Send();
            audio.recent.erase(audio.recent.begin(),audio.recent.begin()+batches[0]);
            batches={batches[1],batches[2],0};
        }
        recording = wantsView;
        drawList.clear();
    }

    bool Viewer() { return client.enabled; }

    bool StartViewer(const char* port)
    {
        char* end = nullptr;
        const long value = std::strtol(port, &end, 10);
        if (!end || *end || value < 1 || value > 65535 || !StartHost()) return false;
        client.enabled = true;
        host.peer.sin_family = AF_INET;
        host.peer.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        host.peer.sin_port = htons(static_cast<unsigned short>(value));
        // Correlation only, never a credential. This transport is local only.
        client.token = (GetCurrentProcessId() ^ GetTickCount()) | 1u;
        client.lastSend = SDL_GetTicks() - 500;
        return true;
    }

    void CloseViewer()
    {
        if (client.joined) Reply(host.peer, Leave, client.token);
        client.joined = false;
    }

    void TagPid(const std::shared_ptr<Image>& image, const char* path)
    {
        if (host.socketId == INVALID_SOCKET || !image) return;
        catalog.Init();
        std::string name = Resource(path).GetName();
        if (!catalog.paths.empty() && !name.empty() && !catalog.paths.front().empty() &&
            name.front() != '/' && catalog.paths.front().front() == '/') name.insert(0, "/");
        auto it = std::lower_bound(catalog.paths.begin(), catalog.paths.end(), name);
        if (it == catalog.paths.end() || *it != name) return;
        Word id = Word(it - catalog.paths.begin()) + 1;
        catalog.ids[image.get()] = id;
        catalog.images[id] = image;
    }

    void TagScarlet(const std::shared_ptr<Image>& image, unsigned pose)
    {
        if (host.socketId == INVALID_SOCKET) return;
        catalog.ids[image.get()] = PoseBase + pose;
        catalog.images[PoseBase + pose] = image;
    }

    // Capture only visible actors, preserving the original z order. The
    // static tile layers are rendered by the local level on both computers.
    void Record(unsigned id, const Image* image, const SDL_Rect& rect, int angle, bool mirror, SDL_Color tint, int alpha)
    {
        if (!recording || drawList.size() >= MaxChunks * PerChunk) return;
        auto found = catalog.ids.find(image);
        if (found == catalog.ids.end()) return;
        Word flags = Word(angle + 360) | (mirror ? 1024u : 0u);
        if (id == Coop().scarlet && Coop().bubble) flags |= 2048;
        const Word rgba = (Word(tint.r)<<24) | (Word(tint.g)<<16) | (Word(tint.b)<<8) | Word(alpha);
        drawList.push_back({id, found->second, Word(rect.x), Word(rect.y), flags, rgba});
    }

    void FinishView()
    {
        if (!recording) return;
        recording = false;
        auto player = g_pApp->GetGameLogic()->GetClawActor();
        if (!player || drawList.empty()) return;
        auto score = MakeStrongPtr(player->GetComponent<ScoreComponent>());
        auto lives = MakeStrongPtr(player->GetComponent<LifeComponent>());
        auto ammo = MakeStrongPtr(player->GetComponent<AmmoComponent>());
        if (!score || !lives || !ammo) return;
        const auto camera = g_pApp->GetHumanView()->GetCamera()->GetCameraRect();
        const Word chunks = (Word(drawList.size()) + PerChunk - 1) / PerChunk;
        for (Word i = 0; i < chunks; ++i)
        {
            Word msg[Capacity] = {Magic, Version, Draw, host.session, host.sequence, i, chunks,
                Word(camera.x), Word(camera.y), Word(score->GetScore()), Word(lives->GetLives()),
                Word(ammo->GetActiveAmmoType()), ammo->GetRemainingActiveAmmo(),
                Word(Coop().reviveMs), Word(Coop().charging) | (Word(g_pApp->GetGameLogic()->GetCurrentLevelData()->GetLevelNumber()) << 8), Word(drawList.size())};
            int n = HeaderWords;
            for (size_t j = i * PerChunk; j < (i+1)*PerChunk && j < drawList.size(); ++j)
                for (Word v : drawList[j]) msg[n++] = v;
            for (int j = 0; j < n; ++j) msg[j] = htonl(msg[j]);
            sendto(host.socketId, reinterpret_cast<const char*>(msg), n * 4, 0,
                reinterpret_cast<const sockaddr*>(&host.peer), sizeof(host.peer));
        }
    }

    // Drop partial or stale frames rather than mixing two ticks' actors.
    static void AcceptDraw(const Word* msg, int words, Word now)
    {
        if (words < HeaderWords || msg[4] <= client.current.seq || msg[4] < client.pending.seq) return;
        // The level is an index into local game data, never a remote path.
        if ((msg[14]>>8)<1 || (msg[14]>>8)>11 || msg[11]>=AmmoType_Max ||
            msg[9]>999999999 || msg[10]>999 || msg[12]>999 || msg[13]>60000) return;
        const Word i = msg[5], count = msg[6], total = msg[15];
        if (!total || total > MaxChunks * PerChunk || count != (total+PerChunk-1)/PerChunk || i >= count) return;
        const Word first = i*PerChunk;
        const Word length = total-first < PerChunk ? total-first : PerChunk;
        if (words != HeaderWords + int(length)*SpriteWords) return;
        auto& next = client.pending;
        if (next.seq != msg[4])
        {
            next.seq = msg[4];
            next.x = int(msg[7]);
            next.y = int(msg[8]);
            if (next.x < -100000 || next.x > 100000 || next.y < -100000 || next.y > 100000)
            { next.seq = 0; return; }
            next.score = msg[9]; next.lives = msg[10]; next.weapon = msg[11]; next.ammo = msg[12];
            next.flags = msg[14];
            next.sprites.resize(total);
            client.receivedMask = 0;
            client.chunkCount = count;
        }
        if (next.flags != msg[14] || next.sprites.size() != total || client.chunkCount != count) return;
        for (Word j = 0; j < length; ++j)
        {
            const Word* data = msg + HeaderWords + j*SpriteWords;
            if (int(data[2]) < -32768 || int(data[2]) > 32767 || int(data[3]) < -32768 ||
                int(data[3]) > 32767 || data[4] >= 4096) return;
            std::copy(data, data + SpriteWords, next.sprites[first+j].begin());
        }
        client.receivedMask |= 1u << i;
        if (client.receivedMask != (1u << count)-1) return;
        next.arrived = now;
        client.previous = std::move(client.current);
        client.current = std::move(next);
        next = ViewFrame();
        client.priorPositions.clear();
        for (const auto& s : client.previous.sprites) client.priorPositions[s[0]] = s;
        Coop().reviveMs = int(msg[13]);
        Coop().charging = (client.current.flags & 1) != 0;
        if (!client.previous.seq) client.completeFrames = 0;
        if (++client.completeFrames == 20) LOG("[ONLINE] Received 20 complete frames");
        if (!client.previous.seq) LOG("[ONLINE] First complete frame, actors " + std::to_string(total));
    }

    // Keyboard is local to the second window. The host still uses its own
    // keyboard. Send changes immediately and refresh held input at 60 Hz.
    static Word InputBits()
    {
        GamepadState pad = Gamepad::Read(0);
        const auto keys = SDL_GetKeyboardState(nullptr);
        const int x = keys[SDL_SCANCODE_RIGHT] - keys[SDL_SCANCODE_LEFT];
        const int y = keys[SDL_SCANCODE_DOWN] - keys[SDL_SCANCODE_UP];
        Word bits = Word(1+(x ? x : pad.moveX)) | (Word(1+(y ? y : pad.moveY)) << 2);
        if (pad.bJump || keys[SDL_SCANCODE_SPACE]) bits |= Jump << 4;
        if (pad.bAttack || keys[SDL_SCANCODE_LCTRL]) bits |= Attack << 4;
        if (pad.bStab || keys[SDL_SCANCODE_LALT]) bits |= Shoot << 4;
        if (pad.bBlock || keys[SDL_SCANCODE_LSHIFT]) bits |= Block << 4;
        if (pad.bNextWeapon || keys[SDL_SCANCODE_RCTRL]) bits |= Cycle << 4;
        if (pad.bRegroup || keys[SDL_SCANCODE_BACKSPACE]) bits |= Regroup << 4;
        return bits;
    }

    void TickViewer()
    {
        const Word now = SDL_GetTicks();
        for (unsigned i = 0; i < MaxPackets; ++i)
        {
            Word msg[Capacity] = {};
            sockaddr_in source = {};
            int size = sizeof(source);
            int bytes = recvfrom(host.socketId, reinterpret_cast<char*>(msg), sizeof(msg), 0,
                reinterpret_cast<sockaddr*>(&source), &size);
            if (bytes == SOCKET_ERROR) break;
            if (bytes < 16 || bytes%4 || source.sin_port != host.peer.sin_port ||
                source.sin_addr.s_addr != host.peer.sin_addr.s_addr) continue;
            for (int j = 0; j < bytes/4; ++j) msg[j] = ntohl(msg[j]);
            if (msg[0] != Magic || msg[1] != Version || msg[3] != client.token) continue;
            if (msg[2] == Welcome && bytes == 16)
            {
                if (!client.joined)
                {
                    LOG("[ONLINE] Viewer joined");
                    client.completeFrames = 0; // Recheck stream health after reconnection.
                }
                client.joined = true;
                client.lastPacket = now;
            }
            else if (client.joined && msg[2] == Snapshot && bytes == 64 && msg[4] > client.stateSeq)
            {
                if (msg[9]>999 || msg[12]>999 || msg[13]>=AmmoType_Max || msg[14]>999 ||
                    msg[15]>1 || msg[10]>100000 || msg[11]>100000) continue;
                client.stateSeq = msg[4];
                client.lastPacket = now;
                client.health = int(msg[9]);
                auto& team = Coop();
                team.position = Point(int(msg[10]), int(msg[11]));
                team.health = int(msg[12]); team.weapon = int(msg[13]); team.ammo = int(msg[14]);
                team.bubble = msg[15] != 0;
                team.connected = true;
            }
            else if (client.joined && msg[2]==Ping && bytes==24)
            {
                if (msg[5]<1000) timing.average=msg[5];
                timing.Send(Pong,client.token,msg[4]);
            }
            else if (client.joined && msg[2] == Sound && bytes == 40) audio.Receive(msg);
            else if (client.joined && msg[2] == Draw) AcceptDraw(msg, bytes/4, now);
        }
        if (client.joined && now - client.lastPacket > DropMs)
        {
            client.joined = Coop().connected = false;
            LOG("[ONLINE] Viewer reconnecting");
        }
        if (!client.joined)
        {
            if (now-client.lastSend >= 500)
            {
                Reply(host.peer, ViewHello, client.token);
                client.lastSend = now;
            }
            return;
        }
        auto logic = g_pApp->GetGameLogic();
        const int level = ReceivedLevel();
        if (level && logic->GetGameState()==GameState_IngameRunning &&
            logic->GetCurrentLevelData()->GetLevelNumber()!=level)
        {
            // Change maps only after an entire authoritative frame has arrived.
            client.previous = ViewFrame();
            client.priorPositions.clear();
            logic->SetLevelData(std::make_shared<LevelData>(level,true,0));
            IEventMgr::Get()->VTriggerEvent(IEventDataPtr(new EventData_Request_Reset_Level()));
            return;
        }
        if (level && logic->GetGameState()==GameState_IngameRunning) audio.Play(level);
        // The guest cannot steer through the level picker or the host pause screen.
        const Word bits = logic->GetGameState()==GameState_Menu || HostIdle() ? 5 : InputBits();
        if (bits == client.lastBits && now-client.lastSend < 16) return;
        Word msg[] = {Magic, Version, Input, client.token, ++client.nextInput, bits};
        for (auto& field : msg) field = htonl(field);
        sendto(host.socketId, reinterpret_cast<const char*>(msg), sizeof(msg), 0,
            reinterpret_cast<const sockaddr*>(&host.peer), sizeof(host.peer));
        client.lastSend = now;
        client.lastBits = bits;
    }

    // Interpolate over one snapshot interval. Snap on teleports.
    static int Smooth(int from, int to)
    {
        const Word age = SDL_GetTicks() - client.current.arrived;
        if (!client.previous.seq || age >= SnapshotMs || std::abs(to-from) > 160) return to;
        return from + int(age)*(to-from)/int(SnapshotMs);
    }

    bool Camera(int& x, int& y)
    {
        if (!Viewer() || !client.current.seq) return false;
        x = Smooth(client.previous.x, client.current.x);
        y = Smooth(client.previous.y, client.current.y);
        return true;
    }

    void DrawActors(SDL_Renderer* renderer)
    {
        for (const auto& s : client.current.sprites)
        {
            auto image = catalog.Resolve(s[1]);
            if (!image) continue;
            int x = int(s[2]), y = int(s[3]);
            auto prev = client.priorPositions.find(s[0]);
            if (prev != client.priorPositions.end())
            {
                x = Smooth(int(prev->second[2]), x);
                y = Smooth(int(prev->second[3]), y);
            }
            SDL_Rect rect = {x, y, image->GetWidth(), image->GetHeight()};
            auto texture = image->GetTexture();
            SDL_SetTextureAlphaMod(texture, Uint8(s[5]));
            SDL_SetTextureColorMod(texture, Uint8(s[5]>>24), Uint8(s[5]>>16), Uint8(s[5]>>8));
            SDL_RenderCopyEx(renderer, texture, nullptr, &rect, int(s[4]&1023)-360,
                nullptr, (s[4]&1024) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
            if (s[4]&2048)
                aacircleRGBA(renderer, x+rect.w/2, y+rect.h/2-6, 54, 205,240,255,210);
        }
    }

    void UpdateHud(ScreenElementHUD* hud)
    {
        if (!Viewer() || !client.current.seq) return;
        static Word shown = 0;
        const auto& state = client.current;
        if (shown == state.seq) return;
        shown = state.seq;
        hud->UpdateHealth(client.health > 0 ? client.health : 0);
        hud->UpdateScore(state.score);
        hud->UpdateLives(state.lives);
        hud->UpdateAmmo(state.ammo);
        hud->SetElementVisible("pistol", state.weapon == AmmoType_Pistol);
        hud->SetElementVisible("magic", state.weapon == AmmoType_Magic);
        hud->SetElementVisible("dynamite", state.weapon == AmmoType_Dynamite);
    }
}
