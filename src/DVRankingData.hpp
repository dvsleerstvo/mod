#pragma once

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace dv::rankings {
    struct Player {
        int id, account, rank;
        double score;
        std::string name, region, hardest;
        std::optional<double> top6 = std::nullopt;
    };

    struct Summary {
        int count = 0;
        std::string leader = "-";
    };

    inline Summary summarize(const std::vector<Player>& rows) {
        Summary result;
        const Player* best = nullptr;
        for (auto const& player : rows) {
            if (player.score <= 0) continue;
            ++result.count;
            if (!best || player.score > best->score || (player.score == best->score && player.id < best->id))
                best = &player;
        }
        if (best) result.leader = best->name;
        return result;
    }

    // GD handles Latin names; DV also allows Russian nicknames. Both alphabets
    // keep the same UTF-8 byte length when folded, regardless of OS locale.
    inline std::string folded(std::string text) {
        constexpr std::string_view upper = "АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ";
        constexpr std::string_view lower = "абвгдеёжзийклмнопрстуфхцчшщъыьэюя";
        for (size_t i = 0; i < text.size(); ++i) {
            if (text[i] >= 'A' && text[i] <= 'Z') text[i] += 'a' - 'A';
            else if (static_cast<unsigned char>(text[i]) == 0xd0 && i + 1 < text.size()) {
                auto pos = upper.find(std::string_view(text).substr(i, 2));
                if (pos != upper.npos) text.replace(i, 2, lower.substr(pos, 2));
                ++i;
            }
        }
        return text;
    }

    // The API supplies best-first order. Rank before filtering by name or reversing.
    inline std::vector<Player> filterPlayers(const std::vector<Player>& rows, const std::string& region,
                                              const std::string& query, bool top6 = false, bool reverse = false) {
        auto needle = folded(query);
        std::vector<Player> out;
        int count = 0, local = 0;
        const Player* previous = nullptr;
        for (auto const& row : rows) {
            if (!region.empty() && row.region != region) continue;
            ++count;
            if (!previous || previous->score != row.score || (top6 && previous->top6 != row.top6)) local = count;
            previous = &row;
            if (!needle.empty() && folded(row.name).find(needle) == std::string::npos) continue;
            out.push_back(row);
            if (!region.empty()) out.back().rank = local;
        }
        if (reverse) std::reverse(out.begin(), out.end());
        return out;
    }
}
