#include "sixdice_host.h"
#include "sixdice.h"

using nlohmann::json;

namespace sixdice {

std::unique_ptr<gk::Host> makeHost(std::function<std::string()> dataDir,
                                   std::function<std::unique_ptr<gk::ScoreTransport>()> transport,
                                   std::function<std::unique_ptr<gk::Claimer>()> claimer) {
    gk::HostConfig c;
    c.claimer = std::move(claimer);
    c.dataDir = std::move(dataDir);
    c.scoreTransport = std::move(transport);
    c.spec = spec();
    c.envPrefix = "SIXDICE";
    c.defaultParams = Params().toJson();
    // {"act": the tapped action, "seq": a counter the view bumps per tap}; {} or act 0 = nothing.
    // The seq lets the same action be tapped twice: the game acts on each change.
    c.input = [](const json& in) {
        if (!in.is_object()) return -1;
        const int act = in.contains("act") && in["act"].is_number_integer() ? in["act"].get<int>() : 0;
        if (act <= 0) return 0;
        const int seq = in.contains("seq") && in["seq"].is_number_integer() ? in["seq"].get<int>() : 0;
        return ((seq & 0x7ff) << 8) | (act & 0xff);
    };
    c.picture = [](const gk::Game& gg, json& out) {
        const Game& g = static_cast<const Game&>(gg);
        out["sd"] = g.picture();
    };
    return std::make_unique<gk::Host>(std::move(c));
}

}
