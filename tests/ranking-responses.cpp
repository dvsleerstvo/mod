#include "../src/DVRankingResponse.hpp"
#include <cassert>

using namespace dv::rankings;

int main() {
    auto alice = matjson::makeObject({{"id", 1}, {"username", "Alice"}, {"score_pc", 3.5}, {"score_mobile", 1},
                                      {"gd_account_id", nullptr}, {"rank", 1}});
    auto bob = matjson::makeObject({{"id", 2}, {"username", "Bob"}, {"score_pc", 0}, {"score_mobile", 4}});
    auto users = matjson::Value::array();
    users.push(alice);
    users.push(bob);
    assert(regionSummary(users, false)->leader == "Alice");
    assert(regionSummary(users, false)->count == 1);
    assert(regionSummary(users, true)->leader == "Bob");
    assert(readPlayer(alice, false)->account == 0);
    alice["top6_score_pc"] = 49.33;
    alice["top6_score_mobile"] = nullptr;
    assert(readPlayer(alice, false)->top6 == 49.33);
    assert(!readPlayer(alice, true)->top6);
    alice["top6_score_mobile"] = 952;
    assert(readPlayer(alice, true)->top6 == 952);
    alice["top6_score_pc"] = -1;
    assert(!readPlayer(alice, false)->top6);
    users[1]["score_pc"] = "12bad";
    assert(!regionSummary(users, false));
    users[1]["score_pc"] = nullptr;
    assert(!regionSummary(users, false));
    alice["id"] = 1.5;
    assert(!readPlayer(alice, true));
    alice["id"] = 1e30;
    assert(!readPlayer(alice, false));
    assert(hardestName("—") == "-");
}
