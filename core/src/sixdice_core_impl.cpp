#include "sixdice_core_impl.h"
#include "sixdice_host.h"
#include "delivery_scores.h"
#include "rln_claim.h"

// Every method is gk::Host's (shared by all gamekit games) or the game's own, registered in
// sixdice_host.cpp; the module only forwards.
struct SixDiceCorePrivate { std::unique_ptr<gk::Host> host; };

SixDiceCoreImpl::SixDiceCoreImpl() : d(new SixDiceCorePrivate) {
    // The leaderboard: scores travel on this Basecamp's Logos Delivery node; the board and the
    // nickname live in this module's own data.
    d->host = sixdice::makeHost([this] { return instancePersistencePath(); },
                                [] { return gk::deliveryTransport("sixdice_core"); },
                                [] { return std::make_unique<gk::RlnClaim>("sixdice_core", gk::ClaimTarget::fromEnv("SIXDICE")); });
}
SixDiceCoreImpl::~SixDiceCoreImpl() { delete d; }

std::string SixDiceCoreImpl::snapshot() { return d->host->snapshot(); }
std::string SixDiceCoreImpl::newGame(const std::string& optionsJson) { return d->host->newGame(optionsJson); }
std::string SixDiceCoreImpl::frame(const std::string& gameId, const std::string& inputJson) { return d->host->frame(gameId, inputJson); }
std::string SixDiceCoreImpl::abandon(const std::string& gameId) { return d->host->abandon(gameId); }
std::string SixDiceCoreImpl::record(const std::string& gameId) { return d->host->record(gameId); }
std::string SixDiceCoreImpl::checkRecord(const std::string& seedHex, const std::string& recordJson) { return d->host->checkRecord(seedHex, recordJson); }
std::string SixDiceCoreImpl::produce_auth(const std::string& requestJson) { return d->host->produceAuth(requestJson); }
std::string SixDiceCoreImpl::verify_auth(const std::string& requestJson) { return d->host->verifyAuth(requestJson); }
std::string SixDiceCoreImpl::postScore(const std::string& gameId) { return d->host->postScore(gameId); }
std::string SixDiceCoreImpl::leaderboard() { return d->host->leaderboard(10); }
std::string SixDiceCoreImpl::nickname() { return d->host->nickname(); }
std::string SixDiceCoreImpl::setNickname(const std::string& name) { return d->host->setNickname(name); }
std::string SixDiceCoreImpl::claim(const std::string& gameId) { return d->host->claim(gameId); }
std::string SixDiceCoreImpl::claimStatus(const std::string& gameId) { return d->host->claimStatus(gameId); }
