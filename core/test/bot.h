#pragma once
// A deterministic bot for SixDice's tests: it plays the same policy as the opponent, so the bot
// and the AI are evenly matched. It acts once per tick while the player is to move.
#include "game.h"

namespace sixdice {
int bot(const gk::Game& g);
}
