# DV Activity Feed Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans or superpowers:subagent-driven-development to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Browse the latest 20 records and open their DV cards from DV List.

**Architecture:** Add one on-demand popup following DVRankings. The server filters before limiting; an owned request updates only the open popup.

**Tech Stack:** GD 2.2091, Geode 6.1.0, C++23, matjson.

**Spec:** `docs/superpowers/specs/2026-12-31-activity-feed-design.md`

## Global Constraints

Native RU/EN controls, 1.02 press scale, 20 events, no notifications, background polling or website changes.

## Review Focus

Mixed-device links; rapid switching; no matches versus errors; closing mid-request; long names and scrolling.

### Task 1: Feed popup, filters and links

**Files:** `src/DVListLayer.cpp`, new `src/DVActivityFeed.hpp`, `src/DVActivityFeed.cpp`. Test in isolated GD via `/tmp/opencode/dv-feed-test.sh`.

**Interfaces:** `void dv::openActivityFeed()`; `dv::openPlayer(user, mobile)`; `DVSLevelPopup::create(gdLevelId, mobile)`.

- [x] Baseline: DVSListLayer found, expected failure `Expected dvs-feed`.
- [x] Button at (25,111), TaskHolder, v3 server filters and limit=20. Empty mobile progress tested live; HTTP 503, malformed JSON and retry tested with standalone load harness.
- [x] Bounded scrollable rows, DD.MM, percent, device, player and level links. Fixed filter hitboxes after swaps: /tmp/opencode/dv-feed-gaps.py now passes.
- [x] Build and /tmp/opencode/dv-feed-test.sh passed. Verified 20th event after scrolling and returning, mobile gamecheese and JeonGi, PC Firework 90%, empty state, rapid switches and close during load. Review found no blockers.
- [x] Tested and installed packages match via cmp. Source remains with existing uncommitted vanilla work.
