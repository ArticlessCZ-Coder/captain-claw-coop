#include "Gamepad.h"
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
}

GamepadState Gamepad::Read(int padIndex)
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
