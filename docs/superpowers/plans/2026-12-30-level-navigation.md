# DV Level Navigation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Hide empty trophies, open playable levels from profiles, outline the region flag.

**Architecture:** Gate the badge on PC rank or a verified mobile clear. Resolve the selected GD ID from a profile-origin card using the game's level manager and push the native level scene.

**Tech Stack:** C++ Geode 6.1, GD 2.2091, isolated Proton test.

**Spec:** `docs/superpowers/specs/2026-12-30-level-navigation-design.md`

## Global Constraints
Vanilla RU/EN buttons, 1.02 press scale, retain the ID and website link.

## Review Focus
No flash on loading; partial-only levels; mobile-only rank; close during lookup; Back restores the card.

### Badge — src/main.cpp
- [x] Reproduce `dvs-btn` on Tidal Wave (86407629), PC and mobile unranked.
- [x] Only create the button once a clear is confirmed. Pass mobile to the popup when appropriate.
- [x] Check Tidal Wave, Omicron (63560498), Bloodbath and the ReTraY 404 in the isolated game.

### Profile — src/DVSPlayerPopup.cpp, src/DVSLevelPopup.{cpp,hpp}
- [x] Confirm missing outline and missing transition on a player record.
- [x] Frame the scaled flag; enable `dvs-open-level` for profile records only. Handle failed requests and early close.
- [x] Run `bash /tmp/opencode/dv-build.sh`, test the record → level → Back route in GD, compare installed and tested packages. LeNeL → Knights of Thunder → Back restored the card.

### Native top-right counter — src/DVListLayer.cpp
- [x] Confirm the localized counter uses a flat color instead of GD's gold gradient.
- [x] Check native English gold counter on page one, page two and regional results with the Russian title.
- [x] Confirm «ДВ ЛИСТ» / «DV LIST» and `1 TO 10 OF 141` without the regional code.
