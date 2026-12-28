# Modern Dark Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Preview the Russian level popup in GD 2.2091.

**Architecture:** Keep the existing layer hooks and API contract. Render the popup in cocos2d, using local fonts and Geode preferences.

**Tech Stack:** C++23, Geode 6.1.0, CMake.

**Spec:** ../specs/2026-12-28-modern-dark-design.md

## Global Constraints

All manifest targets 2.2091. Preserve the mod ID, URLs and device keys. Back up the installed package before game testing.

## Review Focus

Long names fit, Cyrillic renders, absent ratings show a dash, device changes clear old records, network errors are distinct from empty results.

### Task 1: SDK
- [ ] Configure the old manifest against 6.1.0 and verify version rejection.
- [ ] Update mod.json and adapt src/ to compile with the installed SDK. Build with `cmake --build build-win -j4`.

### Task 2: Russian Modern Dark
- [ ] Check font coverage for Russian text and inspect live PC/Mobile results.
- [ ] Translate list, region and player controls with a shared language choice. Rebuild DVSLevelPopup::init and updateUI with separate platform controls, statistics and rows.
- [ ] Inspect the package, launch GD, check both platforms, scroll and capture the popup. Restore the backup if startup fails.
