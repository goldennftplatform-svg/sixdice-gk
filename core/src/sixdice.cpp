#include "sixdice.h"

#include <algorithm>
#include <climits>

using nlohmann::json;

namespace sixdice {

namespace {

const char* kNames[kCats] = {
    "Ones", "Twos", "Threes", "Fours", "Fives", "Sixes",
    "Three of a kind", "Four of a kind", "Full house", "Small straight", "Large straight",
    "Five of a kind", "Six of a kind", "Chance", "Joker"
};

void countsOf(const int vals[kDice], int c[7]) {
    for (int i = 0; i <= 6; i++) c[i] = 0;
    for (int i = 0; i < kDice; i++) {
        const int v = vals[i];
        if (v >= 1 && v <= 6) c[v]++;
    }
}

int sumOf(const int vals[kDice]) {
    int s = 0;
    for (int i = 0; i < kDice; i++) s += vals[i];
    return s;
}

bool hasStraight(const int c[7], int need) {
    int run = 0;
    for (int v = 1; v <= 6; v++) {
        run = c[v] > 0 ? run + 1 : 0;
        if (run >= need) return true;
    }
    return false;
}

int maxCount(const int c[7]) {
    int m = 0;
    for (int v = 1; v <= 6; v++) m = std::max(m, c[v]);
    return m;
}

json scoresJson(const int scores[kCats]) {
    json cats = json::array();
    for (int i = 0; i < kCats; i++) cats.push_back(scores[i]);
    return json{{"cats", cats},
                {"upper", upperSubtotal(scores)},
                {"upperBonus", upperBonus(scores)},
                {"lower", lowerSubtotal(scores)},
                {"lowerBonus", lowerBonus(scores)},
                {"total", totalScore(scores)}};
}

}  // namespace

std::string categoryName(int cat) {
    return (cat >= 0 && cat < kCats) ? kNames[cat] : "";
}

json Params::toJson() const {
    return json{{"rounds", rounds}, {"minTicks", minTicks}, {"maxTicks", maxTicks}};
}

bool Params::fromJson(const json& j, Params& out, std::string& why) {
    out = Params{};
    if (!j.is_object()) { why = "params must be an object"; return false; }
    auto getInt = [&](const char* key, int64_t lo, int64_t hi, int64_t& dst) {
        if (!j.contains(key)) return true;
        if (!j[key].is_number_integer()) { why = std::string(key) + " must be an integer"; return false; }
        const int64_t v = j[key].get<int64_t>();
        if (v < lo || v > hi) {
            why = std::string(key) + " must be between " + std::to_string(lo) + " and " + std::to_string(hi);
            return false;
        }
        dst = v;
        return true;
    };
    if (!getInt("rounds", 1, kCats, out.rounds)) return false;
    if (!getInt("minTicks", 0, 200000, out.minTicks)) return false;
    if (!getInt("maxTicks", 1, 200000, out.maxTicks)) return false;
    if (out.minTicks > out.maxTicks) { why = "minTicks must not be later than maxTicks"; return false; }
    return true;
}

int upperSubtotal(const int scores[kCats]) {
    int s = 0;
    for (int i = 0; i < kUpperCats; i++)
        if (scores[i] >= 0) s += scores[i];
    return s;
}

int upperBonus(const int scores[kCats]) { return upperSubtotal(scores) >= 84 ? 35 : 0; }

int lowerSubtotal(const int scores[kCats]) {
    int s = 0;
    for (int i = kUpperCats; i < kCats; i++)
        if (scores[i] >= 0) s += scores[i];
    return s;
}

int lowerBonus(const int scores[kCats]) { return lowerSubtotal(scores) >= 180 ? 20 : 0; }

int totalScore(const int scores[kCats]) {
    return upperSubtotal(scores) + upperBonus(scores) + lowerSubtotal(scores) + lowerBonus(scores);
}

bool scoreCategory(int cat, const int vals[kDice], const int scores[kCats], int& pts) {
    if (cat < 0 || cat >= kCats || scores[cat] >= 0) return false;
    int c[7];
    countsOf(vals, c);
    const int top = maxCount(c);
    switch (cat) {
        case 0: case 1: case 2: case 3: case 4: case 5:
            pts = c[cat + 1] * (cat + 1);
            return true;
        case 6:  // three of a kind
            pts = top >= 3 ? sumOf(vals) : 0;
            return true;
        case 7:  // four of a kind
            pts = top >= 4 ? sumOf(vals) : 0;
            return true;
        case 8: {  // full house: a three and a pair, or two threes with six dice
            int threes = 0, pairs = 0;
            for (int v = 1; v <= 6; v++) {
                if (c[v] == 3) threes++;
                else if (c[v] == 2) pairs++;
            }
            const bool full = threes >= 2 || (threes >= 1 && pairs >= 1);
            pts = full ? 25 : 0;
            return true;
        }
        case 9:  // small straight
            pts = hasStraight(c, 4) ? 30 : 0;
            return true;
        case 10:  // large straight
            pts = hasStraight(c, 5) ? 35 : 0;
            return true;
        case 11:  // five of a kind
            pts = top >= 5 ? 50 : 0;
            return true;
        case 12:  // six of a kind
            pts = top == 6 ? 100 : 0;
            return true;
        case 13:  // chance
            pts = sumOf(vals);
            return true;
        case 14:  // joker: needs five of a kind; pays the hand plus the upper bonus already earned
            if (top < 5) return false;
            pts = sumOf(vals) + upperBonus(scores);
            return true;
        default:
            return false;
    }
}

int bestCategory(const int dice[kDice], const int scores[kCats]) {
    int best = -1, bestPts = INT_MIN;
    for (int i = 0; i < kCats; i++) {
        int pts = 0;
        if (!scoreCategory(i, dice, scores, pts)) continue;
        if (pts > bestPts) { bestPts = pts; best = i; }
    }
    return best;
}

int chooseHoldMask(const int dice[kDice], const int scores[kCats]) {
    int bestMask = 0, bestVal = INT_MIN;
    int vals[kDice];
    for (int mask = 0; mask < 64; mask++) {
        int held = 0;
        for (int i = 0; i < kDice; i++) {
            if (mask & (1 << i)) { vals[i] = dice[i]; held++; }
            else vals[i] = 3;   // the dice still to come: an average die, as the original did
        }
        const int cat = bestCategory(vals, scores);
        int pts = 0;
        if (cat >= 0) scoreCategory(cat, vals, scores, pts);
        const int heur = pts * 10 + held;   // worth keeping more dice when the hand pays the same
        if (heur > bestVal) { bestVal = heur; bestMask = mask; }
    }
    return bestMask;
}

Game::Game(const std::string& seedHex, const Params& p) : p_(p) {
    for (int i = 0; i < kCats; i++) { scoreP_[i] = -1; scoreA_[i] = -1; }
    rng_.seed(seedHex);
    beginPlayerTurn();
}

void Game::beginPlayerTurn() {
    for (int i = 0; i < kDice; i++) { dice_[i] = 0; held_[i] = false; }
    rollsLeft_ = 3;
    pushUsed_ = false;
    phase_ = kPlayerRoll;
}

void Game::rollPlayer() {
    if (rollsLeft_ <= 0) return;
    for (int i = 0; i < kDice; i++)
        if (!held_[i]) dice_[i] = 1 + (int)rng_.below(6);
    rollsLeft_--;
    if (rollsLeft_ == 0) phase_ = kPlayerScore;
}

void Game::rollAi() {
    for (int i = 0; i < kDice; i++)
        if (!held_[i]) dice_[i] = 1 + (int)rng_.below(6);
    rollsLeft_--;
}

void Game::commitPlayer(int cat) {
    int pts = 0;
    if (!scoreCategory(cat, dice_, scoreP_, pts)) return;
    if (pushUsed_ && pts == 0) pts = -5;   // pushing your luck and scoring nothing costs five
    scoreP_[cat] = pts;
    lastValid_ = true;
    lastByPlayer_ = true;
    lastCat_ = cat;
    lastPts_ = pts;
    // Each write is a chunk: a win needs all of them, each with its proof of work.
    queue_.push_back(gk::Queued{tick_, stateHash32()});
    phase_ = kAiTurn;
    aiStage_ = 0;
    aiWait_ = kAiThinkTicks;
}

void Game::finishTurn() {
    if (round_ >= p_.rounds) {
        finished_ = true;
        const int you = totalScore(scoreP_), ai = totalScore(scoreA_);
        won_ = you > ai;
        why_ = won_ ? "you beat the AI" : you == ai ? "a draw" : "the AI scored more";
        phase_ = kOver;
        return;
    }
    round_++;
    beginPlayerTurn();
}

void Game::aiTick() {
    if (aiWait_ > 0) { aiWait_--; return; }
    switch (aiStage_) {
        case 0:
            rollAi();
            aiStage_ = 1;
            aiWait_ = kAiThinkTicks;
            break;
        case 1: {
            const int mask = chooseHoldMask(dice_, scoreA_);
            for (int i = 0; i < kDice; i++) held_[i] = (mask & (1 << i)) != 0;
            rollAi();
            aiStage_ = 2;
            aiWait_ = kAiThinkTicks;
            break;
        }
        case 2: {
            const int mask = chooseHoldMask(dice_, scoreA_);
            for (int i = 0; i < kDice; i++) held_[i] = (mask & (1 << i)) != 0;
            rollAi();
            aiStage_ = 3;
            aiWait_ = kAiThinkTicks;
            break;
        }
        case 3: {
            const int cat = bestCategory(dice_, scoreA_);
            if (cat >= 0) {
                int pts = 0;
                scoreCategory(cat, dice_, scoreA_, pts);
                scoreA_[cat] = pts;
                lastValid_ = true;
                lastByPlayer_ = false;
                lastCat_ = cat;
                lastPts_ = pts;
            }
            finishTurn();
            aiStage_ = 4;
            break;
        }
        default:
            break;
    }
}

void Game::apply(int act) {
    if (finished_) return;
    if (act == kActRoll) {
        if (phase_ == kPlayerRoll && rollsLeft_ > 0) rollPlayer();
        return;
    }
    if (act >= kActHold0 && act < kActHold0 + kDice) {
        const int i = act - kActHold0;
        if (phase_ == kPlayerRoll && rollsLeft_ > 0 && dice_[i] != 0) held_[i] = !held_[i];
        return;
    }
    if (act == kActPush) {
        if (phase_ == kPlayerRoll && rollsLeft_ == 1 && !pushUsed_) {
            pushUsed_ = true;
            rollsLeft_ = 0;
            phase_ = kPlayerScore;
        }
        return;
    }
    if (act >= kActScore0 && act < kActScore0 + kCats) {
        if (phase_ == kPlayerScore) commitPlayer(act - kActScore0);
    }
}

std::string Game::step(int input, const std::vector<int64_t>& digests) {
    for (int64_t c : digests) {
        if (queue_.empty() || c != digested_) return "a digestion that wasn't waiting";
        queue_.erase(queue_.begin());
        digested_++;
    }
    if (input >= 0 && input != lastInput_) {
        lastInput_ = input;
        const int act = input & 0xff;
        if (act != 0) apply(act);
    }
    if (!finished_ && phase_ == kAiTurn) aiTick();
    if (finished_ && (!won_ || queue_.empty())) over_ = true;
    tick_++;
    return "";
}

uint32_t Game::stateHash32() const {
    uint32_t h = 2166136261u;
    auto mix = [&](uint32_t v) { h ^= v; h *= 16777619u; };
    mix((uint32_t)tick_);
    mix((uint32_t)phase_);
    mix((uint32_t)round_);
    mix((uint32_t)rollsLeft_);
    mix(pushUsed_ ? 1u : 0u);
    mix(finished_ ? 1u : 0u);
    mix(over_ ? 1u : 0u);
    mix(won_ ? 1u : 0u);
    mix((uint32_t)digested_);
    for (int i = 0; i < kDice; i++) { mix((uint32_t)dice_[i]); mix(held_[i] ? 1u : 0u); }
    for (int i = 0; i < kCats; i++) { mix((uint32_t)(scoreP_[i] + 2)); mix((uint32_t)(scoreA_[i] + 2)); }
    return h ? h : 1u;
}

json Game::summary() const {
    return json{{"you", totalScore(scoreP_)}, {"ai", totalScore(scoreA_)},
                {"upper", upperSubtotal(scoreP_)}, {"upperBonus", upperBonus(scoreP_)},
                {"lower", lowerSubtotal(scoreP_)}, {"lowerBonus", lowerBonus(scoreP_)},
                {"rounds", round_}, {"chunks", digested_}, {"won", over_ && won_}};
}

json Game::picture() const {
    json jdice = json::array(), jheld = json::array();
    for (int i = 0; i < kDice; i++) { jdice.push_back(dice_[i]); jheld.push_back(held_[i]); }
    const char* phase = phase_ == kPlayerRoll ? "roll" : phase_ == kPlayerScore ? "score" : phase_ == kAiTurn ? "ai" : "over";
    json avail = json::array();
    for (int i = 0; i < kCats; i++) {
        int pts = 0;
        const bool ok = phase_ == kPlayerScore && scoreCategory(i, dice_, scoreP_, pts);
        if (ok && pushUsed_ && pts == 0) pts = -5;
        avail.push_back(json{{"ok", ok}, {"pts", ok ? pts : 0}});
    }
    json last = lastValid_ ? json{{"by", lastByPlayer_ ? "you" : "ai"}, {"cat", lastCat_},
                                  {"name", categoryName(lastCat_)}, {"pts", lastPts_}}
                           : json();
    return json{{"dice", jdice}, {"held", jheld}, {"rollsLeft", rollsLeft_}, {"pushUsed", pushUsed_},
                {"phase", phase}, {"turn", (phase_ == kAiTurn) ? "ai" : "you"},
                {"round", round_}, {"rounds", p_.rounds},
                {"finished", finished_}, {"won", over_ && won_}, {"why", over_ ? why_ : ""},
                {"you", scoresJson(scoreP_)}, {"ai", scoresJson(scoreA_)},
                {"upperNeed", 84}, {"lowerNeed", 180}, {"avail", avail}, {"last", last},
                {"names", json::array({kNames[0], kNames[1], kNames[2], kNames[3], kNames[4], kNames[5],
                                       kNames[6], kNames[7], kNames[8], kNames[9], kNames[10], kNames[11],
                                       kNames[12], kNames[13], kNames[14]})}};
}

gk::Spec spec() {
    gk::Spec s;
    s.id = kGameId;
    s.rulesVersion = kRulesVersion;
    s.make = [](const std::string& seedHex, const json& params, gk::Limits& lim, std::string& why) -> std::unique_ptr<gk::Game> {
        Params p;
        if (!Params::fromJson(params.is_object() ? params : json::object(), p, why)) return nullptr;
        lim.goalChunks = p.rounds;   // one chunk per write; a win holds them all
        lim.minTicks = p.minTicks;
        lim.maxTicks = p.maxTicks;
        lim.tickHz = kTickHz;
        return std::make_unique<Game>(seedHex, p);
    };
    // The leaderboard ranks finished games by the player's total (higher is better). A lost game
    // can still be posted, but GameShell only offers it after a win.
    s.score = [](const gk::Game& gg, int64_t& score) {
        const Game& g = static_cast<const Game&>(gg);
        if (!g.over()) return false;
        score = totalScore(g.scoresP());
        return true;
    };
    s.lowerIsBetter = false;
    s.scoreUnit = "points";
    return s;
}

}  // namespace sixdice
