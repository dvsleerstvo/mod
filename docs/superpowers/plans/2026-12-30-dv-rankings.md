# DV Rankings Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** One DV trophy opens both rankings and their detail cards.

**Architecture:** A shared popup owns device, filters and active request. A region detail popup loads records on demand; use the existing player popup via a small public function.

**Tech Stack:** Geode 6.1.0, C++23, matjson, GD 2.2091, site v2/v3.

**Spec:** `docs/superpowers/specs/2026-12-30-dv-rankings-design.md`

## Global Constraints

Native RU/EN panels, 1.02 press scale, black flag outlines. Preserve the underlying list and existing profile rank. Global positions follow site `rank` even on ties. Use the existing vanilla workspace; keep pre-existing edits out of commits.

## Review Focus

- Search must not renumber tied or filtered players.
- Null account IDs must not match the current signed-out user.
- Rapid device changes must not render stale scores.
- Region leader must be device-specific even if combined rank differs.
- Empty, failed and malformed responses must leave navigation usable.

### Task 1: Player ranking

**Files:** `src/DVListLayer.cpp`, `src/DVRankings.hpp`, `src/DVRankings.cpp`, `src/DVSPlayerPopup.cpp`, `src/DVSPlayerPopup.hpp`, `src/DVRankingData.hpp`, `tests/rankings.cpp`.

**Interfaces:** `dv::openRankings(std::string region)`, `dv::openPlayer(const matjson::Value& info, bool mobile)`, `dv::rankings::filterPlayers(const std::vector<Player>& rows, const std::string& region, const std::string& query) -> std::vector<Player>`; rows carry device-specific score, original rank, user and account IDs, name, region and hardest.

- [x] Fixture covers global and regional ties, Cyrillic and Latin substring search, missing account, empty results.
- [x] Confirmed missing helpers and missing `dvs-rankings` on baseline.
- [x] `c++ -std=c++23 tests/rankings.cpp -o /tmp/opencode/dv-ranks` and `/tmp/opencode/dv-ranks` passed.
- [x] Wired trophy, user profile, PC/Mobile, search, filters and My Rank.
- [x] Isolated GD: Dovi retained KHK rank 2 during search; signed-out My Rank message and unlinked profile 416 verified. Positive account lookup covered by fixture, no signed-in game session.

### Task 2: Region ranking and detail

**Files:** `src/DVRankings.cpp`, `src/DVRegionPopup.cpp`, `src/DVRankings.hpp`, `src/DVRankingData.hpp`, `tests/rankings.cpp`.

**Interfaces:** `dv::openRegion(const matjson::Value& row, bool mobile, std::function<void()> showPlayers)`; `dv::rankings::summarize(const std::vector<Player>& rows) -> Summary` with count and leader for active scores.

- [x] Observed missing `summarize` and `dvs-rank-regions` first.
- [x] Implemented region ranking, device-specific summary and up to five clears. `tests/ranking-responses.cpp` with mat-json via `bash /tmp/opencode/dv-test-json.sh` passed on opposite leaders, malformed scores, identifiers and absent hardest.
- [x] In GD checked PC/Mobile PK and KHK vs site, regional player drill-down, rapid changes, empty results, RU/EN, interrupted and successful profile level lookups, scrolling by name and pagination. Malformed data exercised at parser boundary; live network outage/retry not simulated.
- [x] `git diff --check` clean. Built, tested and installed SHA256 `88301e79f5b3590032fb829ef8664971f5358fe53d3de73ccb6e341bc319b9d3`.

### Task 3: Linked profile cubes

**Files:** `src/DVRankings.cpp`, test bridge `/tmp/opencode/dv-cubes.mjs`. Use GD's `GameLevelManager::userInfoForAccountID(int)` and `getGJUserInfo(int)` for visible linked accounts; display `SimplePlayer` only for matching IDs with a valid `m_playerCube`.

- [x] Reproduced the universal placeholder: seven cubes instead of two on PC before the change.
- [x] Load visible profiles, reuse cached scores, render both colors and glow at (11,12) with aligned flag and name. No stale nodes on tab changes, no placeholder on failure.
- [x] Isolated GD: PC 420/446, Mobile 422/433, KHK PC 425/426/417, KHK Mobile none. Search, scroll, profile, close/reopen and rapid device/tab changes passed. Unavailable profiles are retried on reopening.
