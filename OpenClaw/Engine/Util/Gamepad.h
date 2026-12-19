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

    // Lets the first pad drive the menus, which only understand keys: it
    // pushes the key events a keyboard player would send (COOP.md, "Menu
    // gamepadem"). Call once a frame before the SDL event queue is polled.
    //   bMenuActive: a menu or a non-gameplay screen has the input (main
    //     menu, the in-game menu, score screen, cutscene). Stick and d-pad
    //     send arrows, A sends Return, B sends Escape.
    //   bInGame: a level is loaded (GameState_IngameRunning). Start then
    //     sends Escape, which opens the in-game menu or backs out of it;
    //     elsewhere Start confirms like A.
    // During gameplay with no menu open only Start is looked at, so the
    // button edges player two reads through Read() are left alone.
    void PumpMenuKeys(bool bMenuActive, bool bInGame);
}

#endif
