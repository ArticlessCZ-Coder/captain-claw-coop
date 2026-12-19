#pragma once

// The same eight drawings and 24 phases drive both controllers.
constexpr unsigned ScarletFlipDuration = 24 * 15;
inline void ScarletFlipPose(unsigned elapsed, bool backward, int& frame, int& angle)
{
    // The last drawing is already upright. Space the tucked poses
    // through the turn and ease into the landing over the final steps.
    static const int keyAngles[] = { 0, 45, 90, 135, 180, 225, 270, 360 };
    static const int phases[] = {
          0,  15,  30,  45,  60,  75,  90, 105,
        120, 135, 150, 165, 180, 195, 210, 225,
        240, 255, 270, 290, 310, 330, 348, 360
    };
    // The source drawings turn backwards. Traverse the angle curve in
    // reverse for a front flip, including the interpolated SDL rotations.
    const int phase = phases[elapsed / 15];
    const int target = backward ? phase : 360 - phase;
    int key = 0;
    while (key < 7 && target > (keyAngles[key] + keyAngles[key + 1]) / 2) ++key;
    frame = 30 + key;
    angle = target - keyAngles[key];
}
