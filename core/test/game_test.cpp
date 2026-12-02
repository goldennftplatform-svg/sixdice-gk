// SixDice's tests: gamekit's test kit (sdk/test/testkit.h: replay, tamper, claim) with a bot that
// plays the same policy as the opponent, a few rules checks, and a smoke test of the module
// surface (sixdice_host) in-process.
// usage: game_test [games] [--show]
#include "sixdice.h"
#include "sixdice_host.h"
#include "bot.h"
#include "check.h"
#include "claim.h"
#include "score.h"
#include "testkit.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sodium.h>

using namespace sixdice;
using nlohmann::json;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { fails++; printf("FAIL %s:%d ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// The scorecard, by hand: upper pays the dice, 84 earns 35; lower pays the card, 180 earns 20;
// the joker needs a five of a kind and adds the upper bonus already earned.
static void rules() {
    int s[kCats];
    for (int i = 0; i < kCats; i++) s[i] = -1;
    const int dice[kDice] = {1, 1, 1, 2, 2, 3};
    int pts = 0;
    CHECK(scoreCategory(0, dice, s, pts) && pts == 3, "ones: %d", pts);
    CHECK(scoreCategory(2, dice, s, pts) && pts == 3, "threes: %d", pts);
    CHECK(scoreCategory(8, dice, s, pts) && pts == 25, "full house: %d", pts);
    CHECK(scoreCategory(13, dice, s, pts) && pts == 10, "chance: %d", pts);
    CHECK(scoreCategory(14, dice, s, pts) == false, "a joker took a hand without five of a kind");
    s[0] = 3;
    CHECK(scoreCategory(0, dice, s, pts) == false, "a used category scored again");

    // Small and large straights.
    const int sdice[kDice] = {1, 2, 3, 4, 6, 6};
    for (int i = 0; i < kCats; i++) s[i] = -1;
    CHECK(scoreCategory(9, sdice, s, pts) && pts == 30, "small straight: %d", pts);
    CHECK(scoreCategory(10, sdice, s, pts) && pts == 0, "large straight: %d", pts);
    const int ldice[kDice] = {2, 3, 4, 5, 6, 6};
    CHECK(scoreCategory(10, ldice, s, pts) && pts == 35, "large straight: %d", pts);

    // Five and six of a kind, and the joker's upper bonus.
    const int fdice[kDice] = {4, 4, 4, 4, 4, 2};
    for (int i = 0; i < kCats; i++) s[i] = -1;
    CHECK(scoreCategory(11, fdice, s, pts) && pts == 50, "five of a kind: %d", pts);
    for (int i = 0; i < kUpperCats; i++) s[i] = 14;   // 84 exactly
    CHECK(upperBonus(s) == 35, "upper bonus: %d", upperBonus(s));
    CHECK(scoreCategory(14, fdice, s, pts) && pts == 22 + 35, "joker: %d", pts);
    const int sixdice[kDice] = {6, 6, 6, 6, 6, 6};
    for (int i = 0; i < kCats; i++) s[i] = -1;
    CHECK(scoreCategory(12, sixdice, s, pts) && pts == 100, "six of a kind: %d", pts);

    // Bonuses at the threshold, not below.
    for (int i = 0; i < kCats; i++) s[i] = -1;
    for (int i = 0; i < kUpperCats; i++) s[i] = 13;   // 78
    CHECK(upperBonus(s) == 0, "upper bonus paid below the line");
    s[0] = 19;                                        // 84
    CHECK(upperBonus(s) == 35, "upper bonus unpaid at the line");
    for (int i = kUpperCats; i < kCats; i++) s[i] = -1;
    s[6] = 30; s[7] = 30; s[8] = 25; s[9] = 30; s[10] = 35; s[13] = 29;   // 179
    CHECK(lowerBonus(s) == 0, "lower bonus paid below the line");
    s[13] = 30;                                       // 180
    CHECK(lowerBonus(s) == 20, "lower bonus unpaid at the line");
    printf("rules: ok\n");
}

static void smokeHost() {
    auto h = makeHost();
    json g = json::parse(h->newGame("{\"practice\":true}"));
    const std::string id = g.value("gameId", "");
    CHECK(g.value("ok", false) && g.contains("params"), "host: newGame: %s", g.dump().substr(0, 200).c_str());
    json f;
    for (int i = 0; i < 8; i++) f = json::parse(h->frame(id, "{\"act\":1,\"seq\":1}"));
    CHECK(f.value("ok", false) && f.contains("sd") && f["sd"].contains("dice"), "host: frame: %s", f.dump().substr(0, 200).c_str());
    const json& sd = f["sd"];
    CHECK(sd["rounds"].get<int>() == 13, "host: rounds: %d", sd["rounds"].get<int>());
    CHECK(sd["dice"].size() == 6, "host: dice count");
    CHECK(sd["you"].contains("total") && sd["ai"].contains("total"), "host: scorecards");
    h->abandon(id);
    printf("host: ok\n");
}

int main(int argc, char** argv) {
    if (sodium_init() < 0) return 2;
    rules();
    gk::test::Options o;
    o.bot = bot;
    o.botEvery = 1;
    o.digestTicks = 45;
    o.games = argc > 1 ? atoi(argv[1]) : 12;
    o.show = argc > 2 && !strcmp(argv[2], "--show");
    o.minWins = 1;
    if (const char* v = getenv("WRITE_VECTORS")) o.vectorsOut = v;
    const gk::Spec sp = spec();
    gk::test::report(sp, o, std::max(2, o.games / 4), "default rules");
    fails += gk::test::run(sp, o);
    smokeHost();
    printf("%s (%d failures)\n", fails ? "FAILED" : "ok", fails);
    return fails ? 1 : 0;
}
