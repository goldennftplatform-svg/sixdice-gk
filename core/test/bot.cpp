#include "bot.h"
#include "sixdice.h"

namespace sixdice {

int bot(const gk::Game& gg) {
    const Game& g = static_cast<const Game&>(gg);
    const int64_t t = g.tick();
    // A unique seq per tick, so the same action twice in a row still reads as a new tap.
    auto tap = [&](int act) { return (int)(((t & 0x7ff) << 8) | (act & 0xff)); };

    if (g.phase() == Game::kPlayerRoll) {
        const int* d = g.dice();
        bool any = false;
        for (int i = 0; i < kDice; i++) any = any || d[i] != 0;
        if (!any) return tap(kActRoll);
        const int mask = chooseHoldMask(d, g.scoresP());
        for (int i = 0; i < kDice; i++) {
            const bool want = (mask & (1 << i)) != 0;
            if (g.held(i) != want) return tap(kActHold0 + i);
        }
        return tap(kActRoll);
    }
    if (g.phase() == Game::kPlayerScore) {
        const int cat = bestCategory(g.dice(), g.scoresP());
        if (cat >= 0) return tap(kActScore0 + cat);
    }
    return 0;
}

}
