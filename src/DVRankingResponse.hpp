#pragma once

#include "DVRankingData.hpp"
#include <matjson.hpp>
#include <cmath>
#include <limits>
#include <optional>

namespace dv::rankings {
    inline int positiveId(const matjson::Value& v) {
        auto n = v.asDouble().unwrapOr(0);
        return n > 0 && n <= std::numeric_limits<int>::max() && std::trunc(n) == n ? static_cast<int>(n) : 0;
    }

    inline std::string hardestName(const matjson::Value& value) {
        auto text = value.asString().unwrapOr("");
        return text.empty() || text == "—" ? "-" : text;
    }

    inline std::optional<Player> readPlayer(const matjson::Value& p, bool mobile, bool ranked = true) {
        if (!p.isObject()) return std::nullopt;
        auto id = positiveId(p["id"]);
        auto name = p["username"].asString().unwrapOr("");
        auto score = p[mobile ? "score_mobile" : "score_pc"].asDouble().unwrapOr(-1);
        if (!id || name.empty() || !std::isfinite(score) || score < 0) return std::nullopt;
        Player player{id, 0, 0, score, std::move(name), {}, {}};
        if (ranked) {
            player.rank = positiveId(p["rank"]);
            player.account = positiveId(p["gd_account_id"]);
            if (!player.rank || (!p["gd_account_id"].isNull() && !player.account)) return std::nullopt;
            player.region = p["region"].asString().unwrapOr("");
            player.hardest = hardestName(p[mobile ? "hardest_mobile_name" : "hardest_pc_name"]);
            auto average = p[mobile ? "top6_score_mobile" : "top6_score_pc"].asDouble().unwrapOr(-1);
            if (std::isfinite(average) && average > 0) player.top6 = average;
        }
        return player;
    }

    inline std::optional<Summary> regionSummary(const matjson::Value& users, bool mobile) {
        if (!users.isArray()) return std::nullopt;
        std::vector<Player> players;
        for (size_t i = 0; i < users.size(); ++i) {
            auto player = readPlayer(users[i], mobile, false);
            if (!player) return std::nullopt;
            players.push_back(std::move(*player));
        }
        return summarize(players);
    }
}
