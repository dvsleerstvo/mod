#include "../src/DVRankingData.hpp"
#include <cassert>

using namespace dv::rankings;

int main() {
    std::vector<Player> rows{
        {4, 17, 1, 21, "Four", "PK"},
        {1, 0, 2, 20, "Alpha", "KHK"},
        {2, 87, 3, 20, "Beta", "KHK"},
        {3, 0, 4, 19.99, "Gamma", "KHK"}
    };
    assert(filterPlayers(rows, "", "eta").at(0).rank == 3);
    assert(filterPlayers(rows, "KHK", "beta").at(0).rank == 1);
    assert(filterPlayers(rows, "KHK", "GAMMA").at(0).rank == 3);
    assert(filterPlayers(rows, "PK", "Beta").empty());
    assert(filterPlayers(rows, "", "unknown").empty());
    rows.front().name = "никита тырышкин";
    assert(filterPlayers(rows, "", "НИКИТА ТЫ").size() == 1);
    rows.front().score = 0;
    std::swap(rows[1], rows[2]);
    auto pc = summarize(rows);
    assert(pc.count == 3 && pc.leader == "Alpha");
    rows.front().score = 42;
    auto mobile = summarize(rows);
    assert(mobile.count == 4 && mobile.leader == rows.front().name);

    std::vector<Player> top{
        {1, 0, 1, 30, "Alpha", "KHK", "A", 12.5},
        {2, 0, 2, 25, "Beta", "PK", "B", 12.5},
        {3, 0, 3, 20, "Gamma", "KHK", "C", 12.5},
        {4, 0, 4, 20, "Delta", "KHK", "D", 12.5},
        {5, 0, 5, 20, "Epsilon", "KHK", "E", 13.5}
    };
    auto local = filterPlayers(top, "KHK", "", true);
    assert(local.size() == 4 && local[0].rank == 1 && local[1].rank == 2);
    assert(local[2].rank == 2 && local[3].rank == 4);
    auto reversed = filterPlayers(top, "KHK", "a", true, true);
    assert(reversed.front().name == "Delta" && reversed.front().rank == 2 && reversed.back().rank == 1);
    assert(filterPlayers(top, "", "delta", true, true).front().rank == 4);
    assert(filterPlayers(top, "", "", false, true).front().rank == 5);
    assert(summarize({}).count == 0);
}
