# Mobile DV List Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Switch between PC and Mobile level places in DV List and remove № from both trophy badges.

**Architecture:** Keep existing compact PC API. Load mobile pages by device, page and region; attach positions by GD ID only to DV list cells. Forward selected device to rankings.

**Tech Stack:** GD 2.2091, Geode, C++23, matjson.

**Spec:** `docs/superpowers/specs/2026-12-31-mobile-list-design.md`

## Global Constraints

Native RU/EN controls, no №, preserve query and region, reset page, only confirmed clears.

## Review Focus

Partial last page; empty region; delayed requests; search preserving rank; no labels in ordinary GD search.

### Task 1: Device-specific list and badges

- [x] Verified missing `dvs-list-mobile` before, checked site PC 391, Mobile 62, KHK Mobile 10 and MO Mobile 0.
- [x] `src/DVPopupUI.hpp` removed #. `src/DVListLayer.{hpp,cpp}` added `selectDevice(bool)` and page-aware `loadList`, actual rank above View. `src/DVRankings.{hpp,cpp}` pass device to `openRankings(std::string,bool)`.
- [x] Built and checked in GD: pages 1/6/7, KHK Omicron 1, empty MO, fast switching, KHK mobile players 476/467. Fixed retry after failure (503 harness red → green). Final build: Wasureta search 96 → 1, no № in either badge, ordinary GD search clean. Ranking tests passed. Installed and tested packages match (`cmp`, SHA256 `31d537db8918db35c1358b74a2d5d74c21ac6b6cbe6737ba73ff6ef7a95a6549`).
