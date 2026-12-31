# Region button implementation plan

**Goal / approved design:** Keep the purple GD frame. Replace the globe with a centered proportional flag, never a corner badge.

**Architecture:** Keep the 36-unit native button and fill only its interior when a flag is available. GD 2.2091, Geode, C++.

### Task 1 — `src/DVListLayer.cpp`, `createRegionButtonSprite()`
- [x] Compare old captures with Pillow; reject changed rim pixels or an off-center flag.
- [x] Center the flag within 18 × 12 units; missing flags retain the globe.
- [x] Build with `bash /tmp/opencode/dv-build.sh`, check two flags, unchanged rim, padding and reset in GD. Install verified package.
