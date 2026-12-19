#include "Gamepad.h"
#ifdef _WIN32
#include "../GameApp/Online.h"
#endif
#include "../Logger/Logger.h"

#include <string>

namespace
{
    const int MAX_PADS = 4;
    const Sint16 STICK_DEAD_ZONE = 12000;

    struct PadSlot
    {
        SDL_GameController* pController = NULL;
        GamepadState last;
    };

    PadSlot s_Pads[MAX_PADS];
    bool s_bSubsystemReady = false;

    bool EnsureSubsystem()
    {
        if (s_bSubsystemReady)
        {
            return true;
        }

        if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
        {
            LOG_ERROR("Could not initialize gamepads: " + std::string(SDL_GetError()));
            return false;
        }

        s_bSubsystemReady = true;
        return true;
    }

    // The padIndex-th joystick that SDL recognises as a game controller.
    SDL_GameController* OpenPad(int padIndex)
    {
        int found = 0;
        for (int joyIdx = 0; joyIdx < SDL_NumJoysticks(); joyIdx++)
        {
            if (!SDL_IsGameController(joyIdx))
            {
                continue;
            }

            if (found == padIndex)
            {
                SDL_GameController* pController = SDL_GameControllerOpen(joyIdx);
                if (pController)
                {
                    LOG("Gamepad " + std::to_string(padIndex) + " connected: " +
                        std::string(SDL_GameControllerName(pController)));
                }
                return pController;
            }
            found++;
        }

        return NULL;
    }

    int AxisToDirection(Sint16 value)
    {
        if (value < -STICK_DEAD_ZONE) return -1;
        if (value > STICK_DEAD_ZONE) return 1;
        return 0;
    }

    // Menus ignore key events with repeat set, so holding a direction is
    // repeated here as fresh presses: the first one at once, the next after
    // a pause, then steadily. Close to how keyboard repeat feels.
    const Uint32 MENU_REPEAT_DELAY_MS = 400;
    const Uint32 MENU_REPEAT_INTERVAL_MS = 130;

    // The menu's own view of the pad, kept apart from PadSlot::last so menu
    // presses never eat player two's in-game button edges or the reverse.
    struct MenuPad
    {
        int dirX = 0, dirY = 0;
        Uint32 nextRepeatMs = 0;
        bool bConfirm = false, bBack = false, bStart = false;
    };
    MenuPad s_Menu;

    // A press and release of one key, as a keyboard would send them. The
    // menu code looks at the key code (SDL_GetScancodeFromKey of sym), so
    // both fields are filled.
    void PushKey(SDL_Scancode scancode)
    {
        SDL_Event evt;
        SDL_zero(evt);
        evt.type = SDL_KEYDOWN;
        evt.key.state = SDL_PRESSED;
        evt.key.keysym.scancode = scancode;
        evt.key.keysym.sym = SDL_GetKeyFromScancode(scancode);
        SDL_PushEvent(&evt);
        evt.type = SDL_KEYUP;
        evt.key.state = SDL_RELEASED;
        SDL_PushEvent(&evt);
    }

    // Arrow key for one stick or d-pad axis with the repeat above. Only one
    // axis repeats at a time; vertical wins because menus are lists.
    void PumpDirection(int dir, int& lastDir, SDL_Scancode negative, SDL_Scancode positive, Uint32 nowMs)
    {
        if (dir == 0)
        {
            lastDir = 0;
            return;
        }
        if (dir != lastDir)
        {
            lastDir = dir;
            s_Menu.nextRepeatMs = nowMs + MENU_REPEAT_DELAY_MS;
        }
        else if ((Sint32)(nowMs - s_Menu.nextRepeatMs) >= 0)
        {
            s_Menu.nextRepeatMs = nowMs + MENU_REPEAT_INTERVAL_MS;
        }
        else
        {
            return;
        }
        PushKey(dir < 0 ? negative : positive);
    }
}

// Menu polling must not consume the remote partner's button edges.
static GamepadState ReadPhysicalPad(int padIndex)
{
    GamepadState state;
    if (padIndex < 0 || padIndex >= MAX_PADS || !EnsureSubsystem())
    {
        return state;
    }

    PadSlot& slot = s_Pads[padIndex];

    SDL_GameControllerUpdate();

    if (slot.pController && !SDL_GameControllerGetAttached(slot.pController))
    {
        LOG("Gamepad " + std::to_string(padIndex) + " disconnected");
        SDL_GameControllerClose(slot.pController);
        slot.pController = NULL;
    }

    if (!slot.pController)
    {
        // Checking for a newly plugged pad is a walk over the joystick list;
        // cheap, but there is no reason to do it every single frame.
        static Uint32 s_LastScanMs[MAX_PADS] = { 0 };
        const Uint32 nowMs = SDL_GetTicks();
        if (nowMs - s_LastScanMs[padIndex] < 1000 && s_LastScanMs[padIndex] != 0)
        {
            slot.last = state;
            return state;
        }
        s_LastScanMs[padIndex] = nowMs;

        slot.pController = OpenPad(padIndex);
        if (!slot.pController)
        {
            slot.last = state;
            return state;
        }
    }

    SDL_GameController* pPad = slot.pController;
    state.bConnected = true;

    state.moveX = AxisToDirection(SDL_GameControllerGetAxis(pPad, SDL_CONTROLLER_AXIS_LEFTX));
    state.moveY = AxisToDirection(SDL_GameControllerGetAxis(pPad, SDL_CONTROLLER_AXIS_LEFTY));
    if (SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) state.moveX = -1;
    if (SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) state.moveX = 1;
    if (SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_DPAD_UP)) state.moveY = -1;
    if (SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) state.moveY = 1;

    state.bJump = SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_A) != 0;
    state.bAttack = SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_X) != 0;
    state.bStab = SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_Y) != 0;
    state.bBlock = SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_B) != 0 ||
        SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;

    state.bNextWeapon = SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
    state.bNextWeaponPressed = state.bNextWeapon && !slot.last.bNextWeapon;
    state.bRegroup = SDL_GameControllerGetButton(pPad, SDL_CONTROLLER_BUTTON_BACK) != 0;
    state.bRegroupPressed = state.bRegroup && !slot.last.bRegroup;
    state.bJumpPressed = state.bJump && !slot.last.bJump;
    state.bAttackPressed = state.bAttack && !slot.last.bAttack;
    state.bStabPressed = state.bStab && !slot.last.bStab;

    slot.last = state;
    return state;
}

GamepadState Gamepad::Read(int padIndex)
{
#ifdef _WIN32
    GamepadState remote;
    if (padIndex == 0 && Online::ReadPartner(remote)) return remote;
#endif
    return ReadPhysicalPad(padIndex);
}

void Gamepad::PumpMenuKeys(bool bMenuActive, bool bInGame)
{
    if (!EnsureSubsystem())
    {
        return;
    }

    // In a menu nobody else reads the pad, so Read() can do the work. It
    // also keeps player two's last state current, so the A that closes the
    // menu is not taken for a jump when the game resumes.
    // A pad that is not open yet is picked up by Read() too.
    PadSlot& slot = s_Pads[0];
    GamepadState state;
    if (bMenuActive || !slot.pController)
    {
        state = ReadPhysicalPad(0);
    }
    else
    {
        SDL_GameControllerUpdate();
    }
    if (!slot.pController)
    {
        s_Menu = MenuPad();
        return;
    }

    const bool bStart = SDL_GameControllerGetButton(slot.pController, SDL_CONTROLLER_BUTTON_START) != 0;
    const bool bStartPressed = bStart && !s_Menu.bStart;
    s_Menu.bStart = bStart;

    if (!bMenuActive)
    {
        // Gameplay: the buttons belong to the players. Forget the menu's
        // held state so a button held into the next menu is not a press.
        s_Menu.dirX = s_Menu.dirY = 0;
        s_Menu.bConfirm = s_Menu.bBack = true;
        if (bStartPressed && bInGame) PushKey(SDL_SCANCODE_ESCAPE);
        return;
    }

    const Uint32 nowMs = SDL_GetTicks();
    if (state.moveY != 0)
    {
        s_Menu.dirX = 0;
        PumpDirection(state.moveY, s_Menu.dirY, SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, nowMs);
    }
    else
    {
        s_Menu.dirY = 0;
        PumpDirection(state.moveX, s_Menu.dirX, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, nowMs);
    }

    // A and B on their own, not bJump/bBlock: Block also counts the right
    // shoulder, which must not back out of menus.
    const bool bConfirm = SDL_GameControllerGetButton(slot.pController, SDL_CONTROLLER_BUTTON_A) != 0;
    const bool bBack = SDL_GameControllerGetButton(slot.pController, SDL_CONTROLLER_BUTTON_B) != 0;
    if (bConfirm && !s_Menu.bConfirm) PushKey(SDL_SCANCODE_RETURN);
    if (bBack && !s_Menu.bBack) PushKey(SDL_SCANCODE_ESCAPE);
    s_Menu.bConfirm = bConfirm;
    s_Menu.bBack = bBack;

    if (bStartPressed) PushKey(bInGame ? SDL_SCANCODE_ESCAPE : SDL_SCANCODE_RETURN);
}
