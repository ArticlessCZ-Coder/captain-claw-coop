#pragma once

// A session choice, independent of checkpoint data. The campaign still has
// one controller and uses the configured single-player saves for either hero.
enum class SoloHero { Claw, Scarlet };

inline SoloHero& SelectedHero()
{
    static SoloHero hero = SoloHero::Claw;
    return hero;
}
