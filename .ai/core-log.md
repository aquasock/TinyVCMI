## 1 COMMIT Unreleased 2026-12-04T22:04:43-07:00

#### Coming From:

Unreleased acfd0b7

#### Purpose:

Handoff after the ring buffer rollover, recording the live state of the port at entry 96, which is archived as `core-log-2026-12-04T22-04-43-07-00.tar.gz`.

#### Outcome:

Entries 1 to 96 were archived as `archived_logs/core-log-2026-12-04T22-04-43-07-00.tar.gz` (141,814 bytes, 96 entries) and the active log was cleared, which puts the rollover at the user's request rather than at the 100-entry limit; the archive therefore holds the detail of every cycle from the first DDR3 milestone to entry 96 and is behind a file that policy gates behind user approval. At commit `acfd0b7` VCMI 1.7.5 runs on the Tang Console 138K's hard AE350, one A25 core at 750 MHz with cooperative threading, with two frame pages in the DDR3 at `0x7f000000`, 1280x720 on HDMI, the console's keyboard and mouse through TinyTang, and the Heroes III data read from the SD card; v0.2.0 is released and playable. The main menu, the software cursor, the cursor trail and the menu's frame rate are accepted by the user. Entry 96 replaced the dirty-rectangle page copy with a whole-page copy at every present and capped the present at 30 frames a second, which ended the flicker on every screen because the two pages can no longer differ, and the user confirmed the flicker gone; the copy is 23.5 ms on the FPGA blitter against 145.5 ms for `memcpy`, which is why the port spent this long avoiding it, and the game targets 30 fps rather than 60, which is why it can afford it. Three faults remain open. The adventure map draws map tiles outside its own viewport, displaced 128 pixels from their in-map twins and byte-identical to frames from roughly 450 frames earlier, so they are stale content that nothing repaints; the dirty-rectangle copy had been hiding them by never carrying that region across, which is what the user saw as a black rectangle near the screen's centre, and `CanvasClipRectGuard` was read and computes `oldRect.intersect(scaled)` and restores `oldRect`, so the guard is not the suspect. The windmill stutters at about 4.5 distinct pictures a second on a 480-frame 60 Hz capture, which is the game's own rate rather than the presenter repeating a frame. The `sched_yield` that entry 96 added to the engine wait loops in `blit_rect` and `engine_rect` is unproven and is the only non-deterministic change in the running build. On the blitter, a calibrated bench reproduces the board's 23.5 ms page copy at `TURN` 8 where the uncalibrated model said 9.90 ms, and at that calibration `DEPTH` 16 gives exactly the 25.31 ms that `DEPTH` 8 gives, so the deeper FIFO that was proposed earlier in the same cycle was not built; the bench also shows the engine already bursts 8 reads and 7 writes while the port still sees a direction change on every transaction, so the alternation is introduced between the blitter and the memory port and is not localised. Entry 96's build passed and deployed as `vcmi117-full.elf`, reaching the menu in about 100 s, and the user's test passed for the flicker and failed for the map artifact; the rollover itself has no build, deployment or test stage, hence the `N/A` below. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` and `.ai/core-syntax.md` unchanged, verified the archive holds the cleared log's 96 entries as its single member, and validated this handoff's six sections in canonical order with a one-sentence Purpose, single-paragraph Outcome and Next Steps, allowed Status values, numbering starting at 1, and an active log of 1 of the 100 entries the ring buffer allows.

#### Next Steps:

Revert the `sched_yield` from `blit_rect` and `engine_rect` before attributing anything to it, since it is the only unproven change in the build. Then make the map repaint whole by calling `render(to, true)` from `BasicMapView::show`, because the walking path the user reports as correct is that path, and instrument that function to print `pos`, the clip rectangle it sets and the first tile's destination each frame, so the 128-pixel displacement is measured rather than guessed. Only then delete the marking machinery, since `sdl2-tinyvcmi-dirtyblit.patch`, the rectangle merging in `sdl2-tinyvcmi-doublebuffer.patch` and the `markDrawn` call in `ButtonBase::update` now only decide whether a frame drew anything. The battle screen has not been re-tested since entry 96. MiSTer-VCMI's `patches/0004-mapview-batch-tile-blits.patch` and `0005-mapview-fast-pan.patch` remain unread and are the likely answer to the map's cost. Audio stays deferred at the operator's direction and would need an I2S path in the FPGA before any CPU cost is worth planning, since `top.cst` carries no audio pins and `SDL_config_tinyvcmi.h` sets `SDL_AUDIO_DISABLED`. Entry 90's slow engine copy and the known-issues lost DDR3 read remain open.

#### Files Modified:

- .ai/core-log.md
- .ai/archived_logs/core-log-2026-12-04T22-04-43-07-00.tar.gz

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---
