# Device Places Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Show available PC and Mobile places together in the GD player and level badges.

**Architecture:** Share a native trophy with localized rank lines. Keep the existing player lookup and check Mobile for each recognized level even when PC already has a rank. Update the PC badge in place.

**Tech Stack:** Geode, C++23, GD 2.2091.

**Spec:** `docs/superpowers/specs/2026-12-31-device-places-design.md`

## Global Constraints

RU/EN. Preserve device selection and 100% clear gating. No catalog rank.

## Review Focus

Two ranks; either single rank; no clears; late response; mobile-only navigation.

### Task 1: Badge and integration

- [x] Reproduced missing mobile label on Wasureta (96/1) and LeNeL (25/9). Checked live API.
- [x] Shared `rankBadge(int pc, int mobile)` in `src/DVPopupUI.hpp`, integrated in `src/DVSPlayerPopup.cpp` and `src/main.cpp`. Fixed overlapping YouTube hint/button after failed layout check. Verified Nizelix 10/3, Wasureta 96/1, Omicron Mobile 2 and opening the correct device. Review clean.
- [x] Built, both ranking suites passed, screenshots saved. `cmp` matched isolated and installed packages. PC-only Bloodbath (215) and unranked Tidal Wave (catalog 8) checked via API only: isolated game exited with SIGTERM and relaunch failed before mod load with Steam unavailable.
