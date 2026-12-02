#pragma once
// SixDice on gamekit: a head-to-head dice game for one player, played against a deterministic
// opponent. Six dice, up to three rolls, fifteen categories, thirteen rounds: each round both
// play a hand and write it in one of the categories still open. Upper half (ones to sixes) pays
// the dice; 84 points or more there earns a 35-point bonus. Lower half (three of a kind to joker)
// pays as the card says; 180 points or more there earns a 20-point bonus. Highest total wins.
//
// Deterministic by construction (gamekit rules): integers only, gk::Rng from the game seed, a
// fixed tick, a fixed update order. Nothing comes from the window.
//
// Inputs are taps, not held keys: the view (or a bot) sends an action code, and the game acts on
// the change. `seq` lets the same action be sent twice in a row: a tap is (seq << 8) | act.

#include <cstdint>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>
#include "game.h"

namespace sixdice {

constexpr const char* kGameId = "sixdice";
constexpr int kRulesVersion = 1;
constexpr int kTickHz = 30;

constexpr int kDice = 6;
constexpr int kCats = 15;
constexpr int kUpperCats = 6;

// Action codes (the low byte of an input). Holds are 2..7; scores are 9..23.
constexpr int kActRoll = 1;
constexpr int kActHold0 = 2;                 // + die index 0..5
constexpr int kActPush = 8;
constexpr int kActScore0 = 9;                // + category 0..14

// How long the opponent takes between actions: 0.7 s, so a turn is watchable.
constexpr int64_t kAiThinkTicks = 21;

struct Params {
    int64_t rounds = 13;        // each player commits one category per round
    int64_t minTicks = 600;     // a win faster than this is refused
    int64_t maxTicks = 54000;   // 30 minutes: the game ends here
    nlohmann::json toJson() const;
    static bool fromJson(const nlohmann::json& j, Params& out, std::string& why);
};

// The fifteen categories, in the order the scorecard shows them.
std::string categoryName(int cat);

// What a hand scores in a category. False when the category can't take this hand: it is already
// used, or it is the joker and the hand has no five of a kind.
bool scoreCategory(int cat, const int vals[kDice], const int scores[kCats], int& pts);
int upperSubtotal(const int scores[kCats]);
int upperBonus(const int scores[kCats]);
int lowerSubtotal(const int scores[kCats]);
int lowerBonus(const int scores[kCats]);
int totalScore(const int scores[kCats]);

// The opponent's policy, shared with the tests' bot: which dice to keep before a reroll, and
// which open category pays best for a hand. Deterministic; ties go to the lower index.
int chooseHoldMask(const int dice[kDice], const int scores[kCats]);
int bestCategory(const int dice[kDice], const int scores[kCats]);

class Game : public gk::Game {
public:
    enum Phase { kPlayerRoll = 0, kPlayerScore = 1, kAiTurn = 2, kOver = 3 };

    Game(const std::string& seedHex, const Params& p);

    std::string step(int input, const std::vector<int64_t>& digests) override;
    int64_t tick() const override { return tick_; }
    bool over() const override { return over_; }
    bool won() const override { return over_ && won_; }
    std::string why() const override { return over_ ? why_ : ""; }
    int64_t chunks() const override { return digested_; }
    const std::vector<gk::Queued>& queue() const override { return queue_; }
    uint32_t stateHash32() const override;
    nlohmann::json summary() const override;

    // What the view draws: the hand, whose turn it is, the scorecard and what each open category
    // would pay. One object, so the view needs no rules.
    nlohmann::json picture() const;

    // For the tests and the bot.
    int phase() const { return phase_; }
    int round() const { return (int)round_; }
    int rounds() const { return (int)p_.rounds; }
    int rollsLeft() const { return rollsLeft_; }
    bool pushUsed() const { return pushUsed_; }
    bool finished() const { return finished_; }
    const int* dice() const { return dice_; }
    bool held(int i) const { return held_[i]; }
    const int* scoresP() const { return scoreP_; }
    const int* scoresA() const { return scoreA_; }

private:
    void beginPlayerTurn();
    void apply(int act);
    void rollPlayer();
    void rollAi();
    void commitPlayer(int cat);
    void aiTick();
    void finishTurn();

    Params p_;
    gk::Rng rng_;
    int64_t tick_ = 0;
    int lastInput_ = -1;

    int dice_[kDice] = {0, 0, 0, 0, 0, 0};
    bool held_[kDice] = {false, false, false, false, false, false};
    int rollsLeft_ = 3;
    bool pushUsed_ = false;
    int phase_ = kPlayerRoll;     // whose turn, and what they do
    int64_t round_ = 1;
    int scoreP_[kCats];
    int scoreA_[kCats];

    int aiStage_ = 0;
    int64_t aiWait_ = 0;

    bool finished_ = false;
    bool won_ = false;
    bool over_ = false;
    std::string why_;

    int64_t digested_ = 0;
    std::vector<gk::Queued> queue_;

    bool lastValid_ = false;
    bool lastByPlayer_ = false;
    int lastCat_ = 0;
    int lastPts_ = 0;
};

gk::Spec spec();

}
