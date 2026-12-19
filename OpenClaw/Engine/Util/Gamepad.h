#ifndef __GAMEPAD_H__
#define __GAMEPAD_H__

#include <SDL2/SDL.h>

// Polled gamepad state for one player. The engine's own input goes through
// the keyboard handler of the human view and knows nothing about gamepads;
// this sits beside it so player two can be read without touching that path.
//
// Pads are opened lazily and reopened after being unplugged, so it does not
// matter whether the pad is connected before the game starts.
struct GamepadState
{
    bool bConnected = false;

    // -1, 0 or 1 after the dead zone; the d-pad and the left stick both count.
    int moveX = 0;
    int moveY = 0;

    bool bJump = false;       // A
    bool bAttack = false;     // X
    bool bStab = false;       // Y
    bool bBlock = false;      // B or right shoulder

    // True only on the frame the button went down.
    bool bNextWeapon = false;
    bool bNextWeaponPressed = false;
    bool bRegroup = false;
    bool bRegroupPressed = false;
    bool bJumpPressed = false;
    bool bAttackPressed = false;
    bool bStabPressed = false;
};

namespace Gamepad
{
    // padIndex counts connected game controllers, 0 is the first one.
    GamepadState Read(int padIndex);
}

#endif
