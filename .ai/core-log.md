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
## 2 COMMIT Unreleased 2026-12-04T23:20:09-07:00

#### Coming From:

Unreleased 2b5ff75

#### Purpose:

Correct the present period so the adventure map's animation advances evenly, after the operator reported the windmill hitching between sail poses.

#### Outcome:

The cycle failed and its change was reverted, because the diagnosis behind it was wrong. Entry 96's pacing was already correct: `last_vblank` holds a blank counter value written at the end of the wait, so the 23.5 ms page copy's roughly 1.4 blanks elapse before the next wait begins and that wait is only about 9.8 ms, giving a 33.3 ms period and 30 presents a second. This cycle measured the present from a counter read at the start of the wait instead, which put the copy back inside the period and made it 33.3 ms plus 23.5 ms, about 56.8 ms and 17.6 presents a second; the comment written with it claiming entry 96 gave 57 ms was false and is retracted here rather than left standing. Two builds were deployed on that reasoning and both failed the operator's test: `vcmi118-pace.elf` used a wall-clock deadline and the operator reported the map not animating at all while the mouse still moved, and `vcmi119-anchor.elf` used the counter read at the start of the wait and the operator reported the same fault as before. `firmware/sdl/SDL_tinyvcmivideo.c` is reverted to entry 96's text, so no source change survives this cycle and the driver on the board is not the reverted one. Recorded because it misled the analysis: the earlier reading of 7.28 animation steps a second was an artefact of the capture card emitting duplicate frames with identical timestamps, which looked like 17 ms gaps; deduplicated by timestamp the real capture intervals are 16, 17 and 33 ms, a clean 30 Hz source. Also settled, from the artwork itself rather than from the board: `ADVMWIND.def` holds 6 frames named `AvMWind0.pcx` to `AvMWind5.pcx` in one block at 128x96, decoded with `client/render/CDefFile.cpp`'s layout, and overlaying consecutive frames shows they step 45 degrees while a four-bladed mill repeats every 90, so the six frames give only two distinct appearances; VCMI plays them at `baseFrameTime` 180 ms with a per-object phase offset from the object's ID, and the smoothness the original game shows is the wagon-wheel illusion, not interpolation. Build passed and deployment passed for both failed builds, each reaching the menu in about 100 s; the operator's test failed for both, and no build was made after the revert.

#### Next Steps:

Do not infer the present period from a capture again, since the capture card duplicates frames and its timestamps cannot be trusted without deduplication. Measure it on the board instead, with a counter of presents printed once a second beside `TV_VID_FRAMES`, so the period is read rather than derived. Then instrument the game's own clock: `GameEngine::handleEvents` drives `EventDispatcher::dispatchTimer` with `FramerateManager::getElapsedMilliseconds`, which reports the previous frame's interval, and `MapViewController::tick` accumulates that into `animationTime` which `MapRendererContext` divides by 180 to pick a sail frame, so the open question is whether `animationTime` advances evenly at whatever period the present ends up with. Note that the driver on the card is `vcmi119-anchor.elf`, the build that failed, so the next session should deploy a fresh build rather than assume the board is on entry 96's text. Two faults from entry 96 remain untouched and unexplained: the adventure map drawing map tiles outside its viewport, displaced 128 pixels from their in-map twins and byte-identical to frames roughly 450 frames earlier, and a run that stopped on its own with the screen black while the log froze mid-load at "Opening BattleAI". Entry 96's `sched_yield` in `blit_rect` and `engine_rect` remains unproven and is still the only non-deterministic change in the driver. The battle screen has not been re-tested. MiSTer-VCMI's `patches/0004-mapview-batch-tile-blits.patch` and `0005-mapview-fast-pan.patch` remain unread. Audio stays deferred at the operator's direction. Entry 90's slow engine copy and the known-issues lost DDR3 read remain open.

#### Files Modified:

- .ai/core-log.md

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 3 COMMIT Unreleased 2026-12-05T08:38:12-07:00

#### Coming From:

Unreleased d469107

#### Purpose:

Clear the card of superseded VCMI artifacts and make the boot script's default image name truthful, after a boot from the script's default `tinyvcmi.bin` screened vertical distortion lines and lag.

#### Outcome:

The board was booted with `tools/tang_vcmi_up.sh` and its default `tinyvcmi.bin`, which this card held as 4,748,982 bytes, and the operator reported vertical distortion lines and lag; the same script with `tinyvcmi-bl2d.bin` at 4,751,744 bytes trained, handed over and ran `vcmi117-full.elf` cleanly, so the fault was the image and not the ELF or the DDR3. The card's `tinyvcmi.bin` was not the 4,780,726-byte `build/ae350/n1/s6/ctrl.bin` that the script's header named as the default and that core-log entry 65 recorded; it was the `bl20/s6` image, which had overwritten the name, and the `bl2d` file that every 2026-12-04 up-run logged was the one that worked, so the script's documented default had been stale for at least a day and no entry recorded the swap. Cleanup then deleted the 4,748,982-byte core, renamed the 4,751,744-byte core to `tinyvcmi.bin`, deleted 56 superseded `vcmi*` ELFs from `/root/tinyvcmi` (about 1.2 GB, including the failed `vcmi118-pace.elf` and `vcmi119-anchor.elf` of entry 2), and renamed `vcmi117-full.elf` at 22,966,912 bytes to `vcmi.elf`; `tinyvcmi.fs.gz` and the non-VCMI ELFs were left alone and the card held no `.tpi` files. `build/vcmi` no longer exists on the host, so those 56 ELFs were the only copies and their deletion is irreversible, which the operator approved after being told. The `tools/tang_vcmi_up.sh` header was rewritten to record what `tinyvcmi.bin` actually is and to drop the false claim about `n1/s6`, and `bash -n` passed. A verification boot with no argument then loaded the renamed core: DDR3 trained with error 0, lanes locked 1111 over 422 trials, hand-over succeeded, UART1 at 5 Mbaud, and `vcmi.elf` reached the menu in 99.9 s with no `TinyVCMI EXIT`, matching the 99.7 s that the same binary took before the rename; the operator played and passed it as the same behaviour as entry 96, so the vertical lines and lag are attributed to the stale image alone. The map-tile artifact and the windmill stutter of entry 96 are unchanged in this build and were not addressed.

#### Next Steps:

Resume entry 2's open work: instrument the present period on the board with a once-a-second counter beside `TV_VID_FRAMES` rather than inferring it from a capture, then instrument whether `MapViewController::tick`'s `animationTime` advances evenly, since the pacing change was reverted and the source is back at entry 96's text. The adventure map drawing tiles outside its viewport, displaced 128 pixels and byte-identical to frames about 450 frames older, and the run that stopped on its own with a black screen mid-load at `Opening BattleAI` both remain unexplained; entry 96's `sched_yield` in `blit_rect` and `engine_rect` remains the only non-deterministic change in the driver, MiSTer-VCMI's `0004` and `0005` patches remain unread, and audio stays deferred. No v0.2.0-era `tinyvcmi5.bin` equivalence check is needed, since the image that screened correctly is now the card's only core.

#### Files Modified:

- tools/tang_vcmi_up.sh

#### Status:

- Build: N/A
- Deployment: PASS
- User Test: PASS

---
## 4 COMMIT Unreleased 2026-12-05T11:03:41-07:00

#### Coming From:

Unreleased 8124ff0

#### Purpose:

Find why the adventure map froze with the mouse still moving, and why the windmill stutters, after the operator reported both on the shipped build.

#### Outcome:

The freeze was an unbounded retry in the card layer: `receive()` in `firmware/rt/card.c` re-asked for a failed image block with `continue` and no attempt limit or deadline, so a sender that stopped left the game thread spinning in the UART poll for the rest of the session while the present thread, a different one, kept flipping pages -- the screen held still and the mouse moved. `BLOCK_TRIES` now bounds it at three attempts per block, reset on a good block, and `nak()`'s wait for a quiet line is capped so arriving bytes cannot hold it either; the profiler's own evidence was `get_byte` at 21.8 per cent, `tv_cycles64` at 17.3 per cent and `read` frozen at 890 calls while `frames` climbed. This is also the unexplained entry 96 fault whose log froze mid-load at `Opening BattleAI`, same signature. Separately, one blitter timeout per session used to latch `blit_dead` forever, converting every later whole-page copy from 23.5 ms on the engine to about 140 ms of A25 `memcpy` and pinning the map at 6.1 presents a second; the measured cause was arbitration, not an engine fault -- `TVBLITFAIL reason=2 status=00000001 ... starts=2847 mine=2847 clobbered=0` with `fpga/ae350_ddr3/ddr3_arb.v` granting the blitter only when the video slot and the A25 are both idle. `blit_dead` now latches only on a wrong ID, an `ERR` bit or a bad word count, a page copy gets 400 ms before falling back to the A25 once, `engine_pending` makes the next present wait for a copy still in flight so it cannot land in the page being drawn into, and only 1.2 s of continuous busy ends the engine. Verified on hardware through `build/runs/up-20261205T105257/vcmi-hangfix.log`: 67 windows, reads and retries continuing, no `TVBLITFAIL`, `TVBLITSTUCK` or `TVBLITSLOW` line ever printed, `vsync_timeouts=0`, and the map at 11.0 presents a second against 29.1 at the menu. Two hypotheses were recorded and then refuted by measurement, and are written down so they are not re-derived: the 84 to 98 per cent of rejected marks is not evidence of a fault, since it counts every intermediate conversion surface, and the windmill was not explained by the present rate, by the cooperative scheduler, or by `FramerateManager`'s 100 ms clamp on the frame interval, because the operator observed the software cursor flickering on exactly the windmill's beat and the cursor reads no animation clock at all. A `FramerateManager` change raising that clamp to 1000 ms was written into `build/vcmi/src` and then reverted, so the engine source again matches `firmware/vcmi/vcmi-1.7.5-ae350.patch` byte for byte; the operator then still reported the stutter unchanged, which is consistent with the revert. The remaining windmill fault is the dirty-mark attribution: a mark that reaches the driver after the flip names the page the raster is showing and is discarded, and the map issues 2,679 tile blits a frame, so the presented frame is a mixture of this frame and the last.

#### Next Steps:

Fix the mark attribution rather than the copy: tag each mark with the page it was drawn into so a mark that arrives after the flip is carried to that page or discarded knowingly, instead of being dropped because it names the page now on screen, whose count `marks=.../124632` shows was still climbing at about 9,000 per window on the map. Then re-test the windmill and cursor together, since the cursor flickering on the same beat is the evidence that this, and not any animation clock, is the fault. `firmware/sdl/sdl2-tinyvcmi-doublebuffer.patch`'s `tinyvcmi_marks_bad`, `tinyvcmi_mark_last_pixels` and `tinyvcmi_mark_watched` already report what is needed to confirm the fix; once it lands, those counters and the `blitslow` pair in `firmware/rt/profile.c` can stay as permanent diagnostics. Still open from earlier entries: the adventure map drawing tiles outside its viewport displaced 128 pixels, the `sched_yield` entry 96 added to `blit_rect` and `engine_rect` remaining unproven, MiSTer-VCMI's `0004` and `0005` patches unread, the battle screen untested since entry 96, and audio deferred. The card link's underlying drops are unmeasured: bounding the retry made them survivable, not understood, and a run that starts showing repeated failed reads rather than a freeze is the evidence to look for.

#### Files Modified:

- firmware/rt/card.c
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-doublebuffer.patch

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 5 COMMIT Unreleased 2026-12-05T16:36:02-07:00

#### Coming From:

Unreleased bafd0c4

#### Purpose:

Hand off after a session that fixed nothing and disproved four hypotheses, recording the measured shape of the adventure map freeze and the safe instrumentation for the next attempt.

#### Outcome:

The operator asked for the windmill stutter and the freeze, and this session ended with both still present, but with the freeze localised and four wrong diagnoses written down so they are not repeated. The freeze was reproduced on the untouched engine as well as on instrumented builds: `build/runs/up-20261205T162024/` was taken with `build/vcmi/src` byte-identical to `firmware/vcmi/vcmi-1.7.5-ae350.patch`, verified by comparing its `git diff` against the patch, and it froze on the adventure map within a minute of entering. Recorded in `build/runs/up-20261205T162024/vcmi-thr.log`, the frozen state is seven threads and not one of them working: thread 0 is in `sched_yield` inside `pthread_join`'s `while (!t->done) tv_thread_yield()`, the running thread is in `wait_until`, three threads are in `sem_until` on semaphores and two more in `wait_until` on condition variables. Because `sem_until` and `wait_until` both spin on `tv_thread_yield`, they all round-robin and none can satisfy another's condition, so this is livelock on the cooperative scheduler rather than a deadlock, which is why the presenter and the cursor keep running. Two further counters say where it stops: `sblit` small pixels never rose above 1,441,895, the menu's value, so the adventure map's tiles were never blitted once and this is a stall at game start rather than the map ceasing to draw; and the last card operations the log carries are the AI startup's `nk2ai-settings.json` and `object-priorities.txt` followed by two LOD reads, after which `read` stays at 890 while `frames` and `input` advance one per present. The thread count went 1, 2, 4, 3, 6, 7 across windows 0 to 63, and the freeze follows the seventh. Four hypotheses were disproved and must not be revived: the present rate is not the cause, since a 6.1 per second map and an 11.0 per second map stutter identically and the menu at 29.1 is clean; the cooperative scheduler's `check_guard` cost is not the cause; `FramerateManager`'s 100 ms frame clamp is not the cause, and a build raising it to 1000 ms was reverted after the operator reported the stutter unchanged; and no instrumentation of this session's caused the freeze, since the untouched build freezes too. A fifth theory, that the animation clock runs fast, rests on a pose counter that wrote out of bounds, because `ObjectInstanceID::NONE` is `-1` and `id % 64` indexed one entry before a static array, so that measurement and the 143 ms pose period derived from it are void; both engine files were reverted and the tree restored by applying the patch afresh. What this cycle does add is safe instrumentation, all of it firmware-side and read-only: `tv_thread_report` in `firmware/rt/pthread.c` prints one line per thread with its parked return address, stack pointer and done flag, wired into the profiler's dump through a weak extern; `firmware/sdl/SDL_tinyvcmivideo.c` keeps a histogram of present intervals in nine buckets with the mean, the worst and the present's own cost, printed as a `TVPH` line; and `firmware/rt/profile.c` now emits `input=` early in the line because the console truncates at 319 characters and that field, the one that shows a stuck run still servicing input, was the first thing lost. The stutter's only surviving measurement is that a present interval of 91 ms against a 180 ms pose gives a non-integer ratio, and the pose counters needed to confirm it cannot be run without engine changes that have twice coincided with freezes.

#### Next Steps:

Take the frozen snapshot further before writing anything: extend `tv_thread_report` to print, for each waiter, which semaphore or condition variable it is on and that object's count or owner, which separates a wait nobody can ever signal from a mutex still held by a thread that already left the ring, and check `wait_until`'s and `finish()`'s re-acquire paths for the second. The freeze is in game start around the client, server and AI handshake, so the seven threads' creation order, recorded at windows 0 to 63, is the map of it. Once the freeze is fixed, return to the stutter: the pose index must be measured with a bounded index such as `(unsigned)id % 64` or an explicit skip of `ObjectInstanceID::NONE`, and the present histogram in `TVPH` is the other half of that comparison. Do not instrument `build/vcmi/src` again without first being able to tell an engine freeze from a runtime one, since the engine tree must keep matching `firmware/vcmi/vcmi-1.7.5-ae350.patch` or `tools/build_vcmi.sh` will reconfigure; restore it with `git checkout -- .` then `git apply` of that patch, never `git checkout` of a single file, because the patch also touches `MapRendererContext.cpp`. Still open from earlier entries: the adventure map drawing tiles outside its viewport displaced 128 pixels, MiSTer-VCMI's `0004` and `0005` patches unread, the battle screen untested since entry 96, and audio deferred. `.codewhale/` is untracked and not in `.gitignore`.

#### Files Modified:

- firmware/rt/profile.c
- firmware/rt/pthread.c
- firmware/sdl/SDL_tinyvcmivideo.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 6 COMMIT Unreleased 2026-12-05T22:24:05-07:00

#### Coming From:

Unreleased e9c9f72

#### Purpose:

Make every animation on the adventure map step through its frames at a steady cadence, after the operator reported the windmill and every other map animation stuttering.

#### Outcome:

The adventure map's animations now run evenly and the operator confirmed the windmill cycling all six frames fluidly. The cause was measured, not guessed: the map presents at about 10.4 frames a second, in two bands of roughly 50 ms and 140 ms, while MapRendererContext divides `animationTime` by 180 to choose an animated object's frame, so there are 1.87 presents per 180 ms frame -- not an integer, which meant each frame was held for one present or two depending on phase, and every animated object on the map stepped unevenly together. `MapViewController::tick` now advances `animationTime` by a fixed 90 ms per call instead of the measured frame time, which makes 180 ms exactly two presents, so each frame is held for exactly two presents whatever the present interval is; the trade is that the animation's rate follows the present rate rather than the wall clock, about 94 per cent of real time at 10.4 presents a second, evenly rather than correctly and unevenly. Also carried in the same patch, and separately measured as not sufficient, `FramerateManager::framerateDelay` no longer clamps a frame interval at 100 ms but at 1000 ms: with 39 per cent of map frames over 100 ms the old limit ran the animation clock at 79 per cent of real time, and raising it alone left the stutter unchanged, which is how the clamp was excluded properly rather than by assertion. Both changes are in `firmware/vcmi/vcmi-1.7.5-ae350.patch`, verified to apply cleanly to pristine source. Alongside them the runtime now releases the mutexes a thread still owns when it exits: `finish()` calls `release_held`, and `take()` links each mutex into the owner's `t->held` list while `pthread_mutex_unlock` unlinks it. That was found from a frozen run in which three condition-variable waiters each reported `mxown=.../GONE`, a mutex owned by a thread no longer on the ring, which `pthread_cond_wait`'s re-acquire spins on forever. The fix is incomplete and the freeze is not claimed fixed: `wait_until` sets `mx->owner = cur` directly when it re-acquires, without linking into `t->held`, so that path is still unreleased, and the same `/GONE` owners are still printed in this run's log even though it did not freeze. Verification was `build/runs/up-20261205T221123/vcmi-mtxfix.log`, 113 windows over about nine minutes with the map drawing, `frames` advancing 50 a window and `sblit` small pixels reaching 62.5 million, no fault line and no freeze; because that build carries the mutex change and the animation change together, which of them kept the run alive is not established. Diagnostics kept and committed: `tv_thread_report` prints each thread's serial, parked return address, stack pointer and what it waits on, with a semaphore's count or a condition's queue and mutex owner plus `/live` or `/GONE`; `printf` traces each thread's creation and exit; the driver keeps a nine-bucket present-interval histogram printed as `TVPH`; and the profile line carries `input=` early because the console truncates at 319 characters.

#### Next Steps:

Complete the mutex fix by routing `wait_until`'s re-acquire through the same ownership list as `take`, so a cond_wait's mutex is released if its owner exits, then re-run until the `/GONE` owners stop appearing and a long map session is clean; that is the only remaining known hole in the freeze fix, and this entry must not be read as having closed it. Then separate the two changes: rebuild with the animation step but without the mutex change to see whether the map still survives, which attributes the run's health. Once the freeze is genuinely fixed, revisit the present rate itself, since 10.4 presents a second in two bands of 50 and 140 ms is still the limit on how smooth anything can look and the fixed step only makes the animation steady by accepting that rate; the driver's `TVPH` histogram and `in=` field already measure what is needed to chase the bimodality, which the sampling profile suggests is the whole-page copy at 23.5 ms per present alternating against frames that also carry the map's 2,679 tile blits. Still open from earlier entries: the adventure map drawing tiles outside its viewport displaced 128 pixels, MiSTer-VCMI's `0004` and `0005` patches unread, the battle screen untested since entry 96, and audio deferred. `.codewhale/` remains untracked and not in `.gitignore`.

#### Files Modified:

- firmware/rt/pthread.c
- firmware/vcmi/vcmi-1.7.5-ae350.patch

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 7 COMMIT Unreleased 2026-12-05T22:48:03-07:00

#### Coming From:

Unreleased b917a07

#### Purpose:

Close the mutex hole entry 6 left open and establish whether the periodic stall the operator reported after the animation fix was the game or the profiler.

#### Outcome:

The animation is confirmed fluid and the run did not freeze, and both the remaining stall and the freeze's last known hole were traced to something specific. The periodic stall was the sampling profiler: it dumps about 35,387 bytes a window through a UART paced at 10 microseconds a character, which is 354 milliseconds of transmit time every five seconds, and the present-interval histogram showed exactly one present over 250 ms in every window from the moment the adventure map came up. Rebuilding the identical code with `PROFILE_HZ=0` removed it, and with the profiler off the operator reported the animations fluid with no hitch, so every measurement this project has taken with the profiler running has carried that stall inside it, including the two-band 50 and 140 millisecond present rate recorded in entry 6. The freeze's remaining hole was `wait_until`: it set `mx->owner = cur` when re-acquiring the mutex that `pthread_cond_wait` had released, without linking the mutex into the owner's `t->held` list, so `finish()` could not release it and a waiter spun forever on a lock no thread would free. Both acquisition paths now go through one `mutex_own`, which sets the owner, the count and the list link together. Verified in `build/runs/up-20261205T223737/vcmi-noprof2.log`: profiler off, 4,495 bytes of log and no `PROF` line at all, the ownership fix in the image, animations fluid by the operator's report and no freeze during the session. The freeze is not declared fixed: it has appeared intermittently at game start throughout, thread 9 exiting with seven left on the ring was seen in the profiler-off run that did freeze, and the operator's decision is to keep monitoring rather than chase it further, so the next occurrence needs the thread report rebuilt in to be useful. What is established about it is the shape from entry 6: three condition waiters each reporting their released mutex owned by a thread no longer on the ring, and that report only exists when the profiler is compiled in.

#### Next Steps:

If the freeze returns, build with `PROFILE_HZ=1000` for that run only, so `tv_thread_report` and the `TVTHR` create/exit trace are present, and check whether `/GONE` owners still appear now that both acquisition paths are recorded; if they do, the remaining path is a mutex held across a thread's exit without ever being acquired through `mutex_own`, which the `t->held` list cannot see. The periodic profiler stall should be treated as a standing property of the diagnostic: at 10 microseconds a character a dump costs 354 ms, so a measurement run and a smoothness judgement cannot be the same run. If profiling is wanted alongside smooth animation, the pacing constant `TV_UART_PACE_NS` in the app's build and the window length are the two knobs, and a smaller hotspot table would cut the byte count most. The animation's fixed 90 ms step should be re-derived now that the present rate is known without the profiler's stall folded into it, since entry 6 tuned it to a rate measured through that stall. Still open from earlier entries: the adventure map drawing tiles outside its viewport displaced 128 pixels, MiSTer-VCMI's `0004` and `0005` patches unread, the battle screen untested since entry 96, and audio deferred. `.codewhale/` remains untracked and not in `.gitignore`.

#### Files Modified:

- firmware/rt/pthread.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 8 COMMIT Unreleased 2026-12-06T00:41:10-07:00

#### Coming From:

Unreleased 254de15

#### Purpose:

Give the port a way to drive its own user interface so an interactive run can be scripted, and record what that made visible about the profiler, the mutex bookkeeping and a present-period regression.

#### Outcome:

The AE350 now drives VCMI's interface itself: `TV_INPUT_SCRIPT` in `firmware/sdl/SDL_tinyvcmivideo.c` replaces the input report with a table of timed steps, so a run reaches the adventure map with no hand on the mouse and no byte crossing the console. The route verified end to end is a 20 s wait for the main menu, a relative move of +231,-228 to New Game at 871,132, a click, five seconds, a second click, a 60 s wait for the scenario editor, a move of -138,+483 to 733,615, a third click, a 60 s wait for the map and a move of -86,-140 to 647,475 with the click that starts the animations; the operator confirmed it "worked perfect" and reached the map unattended, and the pointer was read back from the driver to obtain each coordinate rather than guessed. That alone retired the largest cost of this project's testing, which was a human pressing buttons across a reboot each time. It also produced the session's clearest finding by removing the human: the sampling profiler was the stall, and gating only its printing had not fixed it. `count()` hashes into a 1.5 MB table in the DDR3 and probes up to 32 entries of it, a kilohertz of interrupts walking a table far larger than the D-cache, and that evicted the working set the driver's page copy depends on; presents on the map varied between 50 and 159 ms and the animation hitched, and the variance disappeared with the profiler off. `PROFILE_HOTSPOTS=0` now compiles `count()` and the table out entirely, leaving the summary, the per-thread report and the present histogram for about nine milliseconds a window. A regression of this cycle is recorded rather than buried: `PRESENT_BLANKS` was raised from two to six to make the present period the clock's rather than the work's, which is 100 ms of waiting against `VSYNC_LIMIT_US` of 50 ms in the same file, so every present timed out at once, the period followed the workload, and an idle map looped faster than a busy one while the fixed 90 ms animation step made it visibly race; the operator described it as "repeating the first few frames quickly" until the hero moved. It is reverted to two, with the coupling written into the comment. Two runtime defects were fixed and one diagnostic claim withdrawn. `pthread_cond_wait`'s release set `mx->owner = NULL` without unlinking the mutex from the owner's `held` list, so the re-acquire linked it a second time and a later exit could clear the ownership of a mutex since taken by another thread; both paths now go through `mutex_disown`. `on_ring()` never examined the main thread's record, so a mutex held by the main thread was reported `/GONE`; it now tests the head. And the `/GONE` finding of entries 6 and 7 is withdrawn as a freeze cause: `/GONE` owners appear in working runs as well as frozen ones, and the owner addresses match neither live threads nor any exited thread's record, so the owner field holds something that was never a thread pointer and the departed-owner story cannot be the mechanism. The freeze remains unexplained and reproducing; it is the operator's decision to keep monitoring it.

#### Next Steps:

The freeze needs the thread report to be useful, and the report now costs almost nothing, so keep `PROFILE_HZ=1000 PROFILE_HOTSPOTS=0` as the standing diagnostic build and go back to plain `PROFILE_HZ=0` only to judge smoothness. Determine what writes the owner field of a mutex that no thread ever owned, starting with `mutex_of` and `cond_of`, whose lazy `calloc` lets a `pthread_mutex_t` be initialised by whichever thread touches it first, and with `pthread_mutex_destroy`, which frees the struct while a waiter in `wait_until` may still hold a pointer to it. On the animation, the present interval is the thing to hold steady and the workload is the thing that moves it: the whole-page copy at every present is fixed cost, the map's tile blits are not, so a run where nothing is drawn and one where the hero walks have different present rates and the fixed 90 ms step reads the difference as speed. Measuring the copy's cost per present and the drawn-pixels per present together is the next measurement that would settle which of them to attack. Still open from earlier entries: the adventure map drawing tiles outside its viewport displaced 128 pixels, MiSTer-VCMI's `0004` and `0005` patches unread, the battle screen untested since entry 96, and audio deferred. `.codewhale/` remains untracked and not in `.gitignore`.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/rt/profile.c
- firmware/rt/pthread.c
- firmware/sdl/SDL_tinyvcmivideo.c
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 9 COMMIT Unreleased 2026-12-06T01:34:20-07:00

#### Coming From:

Unreleased 5283b50

#### Purpose:

Hand off with the adventure map's per-present cost measured, so the next agent can decide whether the whole-page copy can stop being copied whole.

#### Outcome:

The session ended with the animation stutter gone and the next defect measured rather than guessed. The stutter's cause was the present interval following the workload: with `PRESENT_BLANKS` at 2 the present period is a 33.3 ms floor, so a frame that draws nothing loops faster than one that draws the map, and the fixed 90 ms animation step reads that difference as speed -- the operator described an idle map racing through its first frames until the hero moved, which is the signature. Nobody has fixed that; what changed is that the operator confirmed the animations smooth once the map is moving, and that the two remaining defects are now located. The first, which the operator asked to take first, is that every present copies the entire frame: measured from the driver's own counters over 1353 presents, `whole_px` 1246924800 against `rect_px` 6373826, so the frame's dirty rectangles cover 0.51 per cent of what the whole-page copy moves, a factor of 196. `rect_px` and `box_px` differ by under 0.2 per cent, so the dirty region is effectively one compact box and a single-rectangle copy would be as good as a multi-rectangle one. That is entry 96's deliberate trade still in force, and it is safe but expensive: the copy is what makes a hero step visible as a whole-screen refresh, because a present only appears once the full page has been copied. The second defect is the misplaced map content: chunks of map roughly 90 by 95 pixels appear in the border outside the viewport during movement and persist unchanged afterwards, measured at x 204 to 289, y 230 to 450, identical across 160 frames, and matching no content in the same frame. Their size is `CURSOR_MAX_PX` (96), and the present writes the saved cursor underlay back to only one page at the current cursor position while the page on screen keeps its arrow, which the next whole-page copy then propagates -- a plausible mechanism, stated as a suspect and not as a finding. Two of this session's own claims were withdrawn: a full-screen-redraw hypothesis was wrong, since only 20.3 per cent of pixels change at a hero step and `getbbox` had reported the union of several small changes as the whole frame; and the `/GONE` mutex-owner finding of entries 6 and 7 remains withdrawn. Two build traps cost runs and are recorded: `firmware/sdl/SDL_tinyvcmivideo.c` compiles into `libSDL2.a`, so a driver change needs `tools/build_sdl2.sh` and not just the app's make, and the app did not relink against the rebuilt archive until `vcmi.elf` was deleted. The measurement build is `build/runs/up-20261206T012658/` with `vcmi-dirty3.log`, and the driver and profiler changes that produced it are the ones committed here.

#### Next Steps:

Decide the copy question on correctness, not on the 196x figure: the counters show what the marking reports, not whether it is right, and entry 96 abandoned dirty rectangles precisely because they were wrong. Run one build with the whole-page copy still in place and `verify_rect` applied to the dirty rectangles only, comparing those rectangles between the two pages after the copy; agreement means the marks are accurate and a rectangle copy is safe, disagreement means entry 96 was right and the copy must stay whole. `verify_rect` and `tv_video_check` already exist in the driver for this. If the marks prove accurate, copy the bounding box rather than the whole page and re-measure the present interval; if they do not, the marking path is the thing to fix and the copy stays as it is. Separately, the misplaced cursor-sized chunks are worth confirming against the mechanism above before changing the cursor path, since that path has been modified repeatedly: log `cursor_rect` per present and the positions the underlay was written back to, for one run. The present interval following the workload is the remaining cause of uneven animation and is untouched; making the period a real clock needs `PRESENT_BLANKS` and `VSYNC_LIMIT_US` changed together, which is how this session's one regression was introduced. Still open from earlier entries: MiSTer-VCMI's `0004` and `0005` patches unread, the battle screen untested since entry 96, the intermittent game-start freeze under monitoring, and audio deferred. `.codewhale/` remains untracked and not in `.gitignore`.

#### Files Modified:

- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 10 COMMIT Unreleased 2026-12-06T10:47:16-07:00

#### Coming From:

Unreleased a2f9041

#### Purpose:

Decide from the board whether the whole-page copy at every present can go back to copying the frame's marked rectangles, by measuring whether those marks account for every pixel a frame changes.

#### Outcome:

The marks do not account for the frame, so the whole-page copy stays, and the decision entry 9 asked for is made on a measurement rather than on the 196x figure. `firmware/sdl/SDL_tinyvcmivideo.c` gained `mark_census`, printed as `TVMARK` behind the existing `tv_video_check`: before the whole-page copy it compares the two pages and splits the pixels that differ into those inside one of the frame's marked rectangles and those outside every one, with the outside pixels' box, so a disagreement is the marking's and not the copy's; `verify_rect` now checks each mark's rectangle on every present and the whole page on a sampled one, and a present is sampled when its index is a multiple of `MARK_EVERY` (30) or when it carries more than one mark, because the map's frames are bimodal. The build was `tools/build_sdl2.sh` with `TV_INPUT_SCRIPT=1` and the app at `VIDEO_CHECK=1 PROFILE_HZ=1000 PROFILE_HOTSPOTS=0`, 18,323,336 bytes of `.elf`, deployed after a power cycle through the operator's `reboot_in 2_wire.py` relay sequence by `tools/tang_vcmi_up.sh`, which trained error 0 with lanes locked 1111 over 422 trials and handed over, and the scripted route reached the map with no hand on the console. Over 689 samples across 2,834 frames no `TVCP` line was printed, so every copy landed. Of the 44 samples that saw any changed pixel, 36 were map frames whose single mark, the 40x40 cursor box at 647,475, held 37 to 42 of their changed pixels while 396 to 1,508 lay outside every mark, inside a box whose union over the run is 316x322 at (355,207); the other 592 map samples carried six marks and changed nothing at all, so they neither confirm nor refute the marking, and the one menu-to-map sample with two marks covered its 101,606 pixels completely. A rectangle copy would therefore carry the cursor and drop what a changing frame actually changed, which is the fault entry 96 abandoned it for. Two corrections are recorded against entry 9 rather than left standing: its claim that `rect_px` and `box_px` differ by under 0.2 per cent holds only on the menu, where one rectangle is marked per present, and on the map the final window of the very run it cites reads `rect_px` 24,981,918 against `box_px` 409,578,296 while this run reads 24,818,132 against 432,289,552 over 2,795 presents, about 17x, so a bounding-box copy would carry 14 to 17 per cent of a page and not 0.9; and the first build's sampling by a fixed stride alone caught 282 samples of which every one was a one-mark frame, since the map alternates a six-mark frame that changes nothing with a one-mark frame that does, so the stride aliased onto one mode and the stratification above is what fixed it. The card's `/root/tinyvcmi/vcmi.elf` was overwritten by the measurement build, replacing the `vcmi117-full` build entry 3 renamed, and the difference is the diagnostics only, which are inert unless the program sets `tv_video_check`; `.codewhale/` was added to `.gitignore`. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes and this entry follows the template, the six sections, the prose and Status rules, and the active log holds 10 of 100 entries.

#### Next Steps:

Find what draws the 396 to 1,508 unmarked pixels a frame in the 316x322 box at (355,207), because that is now the only thing standing between the port and a rectangle copy: it is in the same neighbourhood as entry 9's misplaced 96-pixel chunks and is likely the same fault, so log per present which surface and which call the marks name and where the unmarked pixels sit before touching the cursor path, since that path has been modified repeatedly. The whole-page copy stays as it is, and the present period still follows the workload, which is the remaining cause of uneven animation and needs `PRESENT_BLANKS` and `VSYNC_LIMIT_US` changed together. The board is running the measurement program and it still holds the console, so the next session must power-cycle before `tools/tang_vcmi_up.sh`. Still open from earlier entries: the intermittent game-start freeze under monitoring, the battle screen untested since entry 96, MiSTer-VCMI's `0004` and `0005` patches unread, DDR3-006's hand-over drain not carried into `fpga/ddr3_ctrl/ctrl_glue.v`, and audio deferred.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c
- .gitignore

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---
## 11 COMMIT Unreleased 2026-12-06T10:54:19-07:00

#### Coming From:

Unreleased 63521ad

#### Purpose:

Correct the DDR3-006 reference record, which still described its hand-over repair as uncarried, and the log entry that repeated it.

#### Outcome:

The record was checked before being acted on again and was wrong: `fpga/ddr3_ctrl/ctrl_glue.v` has carried the drain since commit 98725ca of 2026-11-30, "DDR3 hand-over drains the test's reads: entry 31's fix ported and sim-proven (entry 62)", with `hand_req`, `b_took`, `b_ret`, `b_open` and the `ifdef MUT_HAND` branch beside them, so the record's own claim that "this repository's copy is still the old one" was true when it was written and was superseded the same day it was written. Rather than trusting the grep, the gate was re-run into `build/ddr3_ctrl/sim` on 2026-12-06: the hand-over case passes, "handing over in test state 3 with 3 of its reads in the controller", with the video beside it 0 wrong of 6400 words and the CPU port 0 wrong over 1280 WRITEs and 598 READs, while the `MUT_HAND` build stops on ddr3_arb's own assertion, "a word returned with no read open", so the bench still sees the fault and the fix still defeats it. DDR3-006 was then revised in place as the reference's rules require: the statement is past tense, the consequence records the fix, the drain condition on `cpu_own` and the port's commit, and the verification carries a revision note naming entry 10, and the fast lookup index line that still ended "this one does not" now records the drain and the gate. Core-log entry 10 listed the drain as still open, so this entry corrects it by name; entries 1 and 2 each carry a vaguer "known-issues lost DDR3 read" line whose referent is in the archived log and was not resolved here, and no claim is made about them. No engineering file changed and no image was built or deployed, which is why all three status values are N/A. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` changes are this entry and record DDR3-006, and this entry follows the template, its six sections, the prose and Status rules, and the active log holds 11 of 100 entries.

#### Next Steps:

Resume the unmarked pixels, which remains the only thing between the port and a rectangle copy: 396 to 1,508 pixels a frame change outside every mark in a 316x322 box at (355,207), and the cheap hypothesis is the driver's two-pass read of the dirty list, since the second read after `flip_wait` exists to catch draws made during the wait and a mark that arrives then names the page the raster is showing. That work touches the driver and `sdl2-tinyvcmi-doublebuffer.patch` and not `build/vcmi/src`. The board was left running the measurement build and holds the console, so a session that needs it starts with a power cycle. Unchanged and open: the present period still follows the workload, the intermittent game-start freeze is under monitoring, the battle screen is untested since entry 96, MiSTer-VCMI's `0004` and `0005` patches are unread, and audio stays deferred.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---
## 12 COMMIT Unreleased 2026-12-06T13:45:30-07:00

#### Coming From:

Unreleased ecc7b86

#### Purpose:

Record what a profiler-distortion-free capture shows about the adventure map's flicker, and why a scripted double click no longer moves the hero.

#### Outcome:

The flicker is one bad present recurring, and the driver is not its cause. A 1 Hz build (`PROFILE_HZ=1 PROFILE_HOTSPOTS=0 VIDEO_CHECK=1`, `tools/build_sdl2.sh` with `TV_INPUT_SCRIPT=1`, options stamp verified as `--nointro 1 60000 1 1 0`) was deployed after the operator's power cycle and its scripted route reached the map with `script=16` and `ptr=647,475`; the hero did not move. The operator's 26.45 s, 1,587-frame capture was analysed frame by frame and reduces to 28 distinct pictures in which the artifact appears as a burst of 6 capture frames — one present at this port's rate — between long clean states, at capture frames 1162, 1258, 1354 and 1534, ninety-six capture frames apart. Against a clean frame a burst differs over 188,607 pixels: 162,889 inside the viewport, where the whole map redraws differently, and 24,883 in a 125x451 strip at x 159 to 283, immediately left of the viewport border at x 284 and hugging it for 451 rows. Bright pixels in that left margin are the cleanest detector: about 570 in every clean state and about 4,200 in every burst, consistently. Three explanations were tested and all three failed, and are recorded so they are not revived: the strip is not a copy shifted from the viewport, since scanning every offset finds dx +128 the best but only at a mean channel difference of 34.3 against a 44 baseline and 1.6 per cent exact; it is not stale content, since searching all 1,586 frames at the strip's coordinates matches only the other bursts; and it is not the profiler, since the 96-frame period and 6-frame duration are identical in the 1 kHz capture of 2026-12-06 11:21 and this 1 Hz one. The copy remained byte-exact throughout — no `TVCP` line in 2,510 presents and `TVPG bad_frames=0` — so the driver carries what the engine drew. The operator reports the flicker at about 0.5 s, not the capture's 1.6 s; that contradiction is unresolved and matters, because a capture whose frames the card duplicates cannot supply a wall-clock period (entry 2), so the interval is best stated as sixteen presents and the 0.5 s implies a present rate near 32 a second. Separately, the double click is dead on this port and the cause was read rather than guessed: `SDL_GetTicks64` returns microseconds (`firmware/sdl/SDL_systimer_tinyvcmi.c`), `SDL_GetTicks` masks it, and `src/events/SDL_mouse.c` compares it against `double_click_time` of 500, so two presses 160 ms apart read as 160,000 and reset the click count, leaving every press at `button.clicks == 1` and `dispatchMouseDoubleClick` unreached; that is TOOL-081's consequence appearing in VCMI for the first time, and the record was revised to say so. Also measured, and corroborating the operator's own explanation of the 1.6 s figure: at 1 kHz the map showed a periodic full redraw of 87,500 px every thirty frames that the 1 Hz build does not show at all, where the same map changes 2,000 to 5,000 px for its animations. The driver change kept is the scripted route's map tail, a thirty-second settle after the animation click followed by a 160 ms double click at 647,475, which the operator asked for after ten seconds proved too short. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the `.ai/` changes are this entry and record TOOL-081, both record blocks re-parse as YAML, and the active log holds 12 of 100 entries.

#### Next Steps:

Catch the offending present instead of sampling past it: `TVDIRTY` samples one present in thirty and the burst is one in about sixteen, so it aliases the fault away, and the fix is a ring buffer over the last 32 presents holding each one's dirty box, rect count and a checksum of the drawn page's x<284 margin, dumped when that checksum changes. That would name the present and say whether the burst is a full redraw, which is the difference between an engine path and a present path. Resolve the period contradiction first, since the operator's 0.5 s and the capture's 1.6 s cannot both be right and the ring buffer should be dumped against a rate that is known. The tick-unit fix is now worth its own cycle on its own merits, because it blocks every scripted double click and every double-click affordance in the game, and it wants a rebuild of SDL plus a re-test of frame pacing and the AI's turn budget. Two claims from entry 9 stay withdrawn: the artifact does not persist after the burst and its content is not shifted 128 px, in this capture or the earlier one. Still open from earlier entries: the present period following the workload, the intermittent game-start freeze under monitoring, the battle screen untested since entry 96, MiSTer-VCMI's `0004` and `0005` patches unread, and audio deferred. The board was left running the 1 Hz measurement build.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 13 COMMIT Unreleased 2026-12-06T15:02:28-07:00

#### Coming From:

Unreleased ff22a85

#### Purpose:

Move VCMI from 1280x720 to 800x600 inside the existing 1280x720 raster, so every whole-frame cost falls to 0.52 of its 1280x720 value before any more forensic work on the flicker.

#### Outcome:

The game now draws 800x600 and the operator accepted the picture on the board, but the session then froze on the adventure map, so this cycle is a working resolution change carrying an unresolved fault. The display size and the window size are now separate in `firmware/sdl/SDL_tinyvcmivideo.c`: the raster and both 1280x720 pages are untouched, SDL and therefore VCMI see an 800x600 window at (240,60) inside them, a `win_page(i)` helper returns the window's first pixel in a page, and the page copy, the cursor save and restore, the mark census, the rect clamping, the surface-identity checks and the rebase all work in window coordinates off it. The border is cleared to black once at start and never written again. The origin keeps the DDR3 blitter's 32-byte alignment, `60 x 5120` and `240 x 4` both being multiples of 32, and a copy is 100 words a row, so `blit_rect`'s word-count check needed no change. `firmware/apps/vcmi/main.cpp` gained `seed_resolution`, which writes `/ram/config/settings.json` with 800x600 before the client starts, because VCMI's schema default is 1280x720, this port keeps its config in `/ram` which is empty at every boot, and the driver refuses any other window size; an existing file is left alone, and the mechanism is the one MiSTer-VCMI uses in its `scripts/bundle.sh`. Measured in `build/runs/up-20261206T141313/vcmi-800x600.log`, built `VIDEO_CHECK=1 PROFILE_HZ=1 PROFILE_HOTSPOTS=0`: the seed line appeared, `TVDIRTY whole_px` and `blit` both counted exactly 480,000 pixels a copy, 11,224 copies with no failure and no fallback to the A25, `TVPG` reported the page as `at=800,600` with `bad_frames=0 bad_px=0`, the pointer centred at 400,300 and no `window must be` error was raised. The freeze that followed has the long-standing signature rather than a new one: the card read counter stopped at 580 requests and 18,055,328 bytes at frame 270, about ten seconds in, and never moved again through frame 11,225, while presents climbed to 11,225, input was still serviced 10,851 times, six threads sat parked on semaphores and condition variables with one of them held by an owner reported `/GONE`, and `sblit` never moved off 0 calls and 621 pixels, so nothing was blitted through the engine at all; no `TVBLITFAIL` and no `TVCP` line appeared. That is entry 5 and entry 7's stall, not a fault of the resolution change, but the log covers only to 543 s and the operator's own description is that the map came up before the freeze, which this capture cannot confirm or deny. `TV_INPUT_SCRIPT` was left at 0 because the table's moves are 1280x720 coordinates and the pointer now starts at 400,300; re-deriving them from the driver is entry 8's method and was not done here. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the `.ai/` changes are this entry and a revision note on record VIDEO-003, both record blocks re-parse as YAML, and the active log holds 13 of 100 entries.

#### Next Steps:

Re-derive the script's coordinates at 800x600 and turn `TV_INPUT_SCRIPT` back on, since without it every future run needs a hand on the mouse and the unattended route is the only cheap way to reproduce the map freeze. Then take up entry 12's ring buffer — each of the last 32 presents' dirty box, rect count and a checksum of the drawn page's margin, dumped when the margin checksum changes — but size the margin to the new layout, because the old strip at x 159..283 and every other entry-12 coordinate no longer exist. The freeze is the thing to chase, not the flicker: this session stalled before the map drew, which is entry 5's stall and would make the flicker question moot. The tick-unit fix (TOOL-081) is still worth its own cycle and still blocks every scripted double click; a single click moves a hero on the adventure map and would unblock the route without it. Re-baseline the 90 ms animation step and the present-interval histogram, which are 1280x720 numbers. Still open: the flicker itself, MiSTer-VCMI's `0004` and `0005` patches read but not applied, the battle screen untested since entry 96, and audio deferred. The board was left running the 800x600 build and holds the console, so the next session starts with a power cycle.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/apps/vcmi/main.cpp

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 14 COMMIT Unreleased 2026-12-06T15:34:07-07:00

#### Coming From:

Unreleased 06efca4

#### Purpose:

Fix the thread report so a parked thread names the code that waits, after a consultant review showed that every `/GONE` reading since entry 5 came from the diagnostic itself.

#### Outcome:

The report was printing the wrong thing, and three separate confusions were behind it. `mutex_of` and `cond_of` store the internal struct's address in the pthread handle (`*m = (pthread_mutex_t)(uintptr_t)x`), but `wait_until` recorded the handle in `wait_on` and `wait_mutex` while the report cast those fields to `struct tv_cond` and `struct tv_mutex`. `owner` is the first field of `struct tv_mutex`, so `mx->owner` was printing the handle's own word -- the struct's heap address -- which is never a thread, so `on_ring` was always false and the line always said `/GONE`; `cx->head` read the handle's non-zero word, so `q=1` only ever meant the handle was non-zero. A third confusion ran the other way: `wait_until`'s re-acquire loop parked on the condition struct while labelling the wait kind 3, so that thread reported a `mutex:` line naming a `struct tv_cond`. Everything is now stored and read as the internal struct, and `sem_until`, `lock_until` and the three cond entry points record `__builtin_return_address(0)` plus the cycle count when the wait begins, so the report prints `from=` and `waited=` beside the parked state; `wait_until` gained a caller parameter and `pthread_mutex_clocklock` was updated with it. The `/GONE` label also became three states, because a mutex with no owner is free rather than abandoned, and printing `/GONE` for it made every healthy `cond_wait` look like the deadlock the report exists to find; it now reads `/free`, `/live` or `/GONE`. Verified on the board in `build/runs/up-20261206T151014/vcmi-thrfix.log` and `build/runs/up-20261206T152904/vcmi-live.log`, built `VIDEO_CHECK=1 PROFILE_HZ=1 PROFILE_HOTSPOTS=0`, the second with the `/free` label: the parked states resolve to real code with `riscv-none-elf-addr2line` against the run's own ELF -- `NetworkContext::run` (waited 713,224 ms, growing 60,028 ms a window and never resetting), `std::condition_variable::__wait_until_impl` (waited 337 to 563 ms, resetting each window), and `tbb::detail::r1::binary_semaphore` on three threads (growing to about 10 s) -- where before every thread reported only this file's own yield point. That immediately retired the longest wait as a suspect: `NetworkHandler::run` holds a `boost::asio::executor_work_guard` around `context->run()`, so the network thread is meant to block forever when a single-player session has no sockets, and the three TBB workers are meant to park when they have no work; none of the parked threads in a menu session is evidence of a fault. Two claims in entry 13 are corrected here: its Outcome said the card reads stopped "about ten seconds in", but `Initialization of VCMI (together): 99949 ms` and the profiler's own `w=1 ms=123038` place frame 270 at about two minutes, after the load finished, so the reads stopped because the menu reads nothing; and its Next Steps said "this session stalled before the map drew", which contradicted its own Outcome's "cannot confirm or deny" and is withdrawn. What both captures do establish is that neither can speak to the map freeze at all: the pointer stayed at 400,300 in every window of both runs while input was polled 10,851 and 17,655 times, and `sblit` never moved off 0 calls and 621 pixels, so no mouse motion reached the AE350 and nothing was blitted through the engine. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` change is this entry, and the active log holds 14 of 100 entries.

#### Next Steps:

The board is running the fixed build with a capture open, and the operator's decision is to keep playing and wait for the freeze to return rather than run a batch of unattended boots; when it does, `waited=` and `from=` name the wait and its caller directly, and the question to ask of that log is which thread's wait is not one of the three known-idle sites above. If the freeze shows only a known-idle wait, the missing evidence is a game-level heartbeat -- events the client and server have applied -- because an idle program and a stuck one are otherwise identical in these counters. The scripted route still needs re-deriving at 800x600 before an unattended reproduction exists, and the tick-unit fix (TOOL-081) still blocks its double click. Still open: the flicker, entry 12's ring buffer, MiSTer-VCMI's `0004` and `0005` read but not applied, the `sched_yield` in `blit_rect` and `engine_rect` that core-log entry 1 asked to remove before any fault is blamed on timing, the battle screen, and audio.

#### Files Modified:

- firmware/rt/pthread.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---
## 15 COMMIT Unreleased 2026-12-06T15:49:24-07:00

#### Coming From:

Unreleased 04c0fe6

#### Purpose:

Record what the operator's two captures of the adventure map at 800x600 show about the flicker, and withdraw the suspicion entry 13 raised against the resolution change.

#### Outcome:

The flicker is VCMI drawing a frame with content missing, most of the time, and drawing it correctly only briefly. The operator recorded `before.mp4` (484 frames, 8.08 s) on the static map and `after.mp4` (545 frames, 9.08 s) after moving the hero, both at 1280x720 looking at the 800x600 window, and reported that the windmill should be visible 100 per cent of the time and is not. Classifying all 545 frames of `after` against its two states gives 521 frames in the dominant state, which is missing the windmill and other content, and 24 frames in the brief flash, which is the proper screen; the operator independently described the same split, so the display is mostly wrong and briefly right. The two states differ across 800x461 at (240,164), entirely inside the window, with zero changed pixels outside it. It is not a displacement: comparing the wrong frame against the right one shifted by every plausible offset gives mean channel difference 3.47 at (0,0) against 31.2 at plus or minus 240 and 23.2 at plus or minus 60, so the wrong frame is a different composition and not the right one drawn at a wrong origin. This withdraws entry 13's suspicion of the window change on the operator's direct statement that 1280x720 shows the exact same issue on this build: the fault predates the resolution change and belongs to the engine's composition, not to the driver's geometry. The driver is again cleared by its own counts — no `TVCP` line in 12,448 presents, `blit=12448/1680072704/0` with no failure and no A25 fallback — so the copy carried exactly what the engine drew, and the engine drew a frame with tiles absent. The most economical explanation, stated as a hypothesis and not a finding, is a stale tile cache: `MapViewCache` keeps `tilesUpToDate` and skips a tile it believes current, so a tile whose pixels in the page are stale is never redrawn, and the whole-page copy then preserves that staleness in both pages until a full redraw refreshes everything, which is what the brief flash would be. The counters do not contradict it: `TVDIRTY rect_px` is 3.37 per cent of `whole_px` over 12,447 presents, so the frame's marks describe a tiny fraction of what the copy carries, and the sampled `TVMARK` census has consistently put one to two thousand changed pixels outside every mark. One change from the 1280x720 measurements is worth recording: marks are now accepted at 8.8 per cent (`marks=679826/59617/620209`) rather than the 7.4 per cent measured at 1280x720, and the present interval averages 61 ms with the histogram spread over the 50 to 250 ms buckets, so the earlier present-rate figures remain 1280x720 figures and have not been re-derived. The freeze did not recur in this session, which ran about 40 minutes with the operator at the map, so the fixed thread report has not yet been exercised against one. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` change is this entry, and the active log holds 15 of 100 entries.

#### Next Steps:

Test the stale-tile hypothesis directly rather than by inference: force a full redraw each present and see whether the flicker disappears, which `BasicMapView::show` already allows because it passes `needFullUpdate` and that member is initialised false and written only by `CPuzzleWindow`, so a build that renders with `true` there is a one-line experiment. If the picture becomes permanently correct the cache's invalidation is the fault and the work is in `MapViewCache::updateTile` and its callers; if the missing content persists through full redraws the fault is upstream in what the renderer composes, and MiSTer-VCMI's `0004` and `0005` patches, which both touch exactly this loop, become the reference to read against. Do not change resolution again to chase this. The freeze remains under monitoring with the fixed report in the image; the scripted route still needs re-deriving at 800x600, and the tick-unit fix (TOOL-081) still blocks its double click. Also still open: entry 12's ring buffer, the `sched_yield` in `blit_rect` and `engine_rect` that entry 1 asked to remove, the battle screen, and audio.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: FAIL

---
## 16 COMMIT Unreleased 2026-12-06T17:30:02-07:00

#### Coming From:

Unreleased 6808f25

#### Purpose:

Stop the driver swapping the page VCMI draws into, so the engine's assumption that its screen still holds what it drew is true, and the adventure map stops reverting to a stale view.

#### Outcome:

The flicker, the stutter, the flashing tiles and the misdrawn areas are gone, and the operator reports the adventure map and the battle screen both correct on the board. The cause was the zero-copy alias, not the copy: `sdl2-tinyvcmi-zerocopy.patch` made SDL's streaming texture over the window surface's own pixels, so VCMI's screen WAS the frame page, and the driver swaps that page at every present. VCMI's map renderer keeps a `tilesUpToDate` cache and redraws only tiles it believes stale, so once the page under it changed the background it assumed was still there came from the other page, and the view snapped back to the pre-walk picture; only the tiles it did repaint were correct, which are the ones that flashed. That also explains why walking looked right, since every hero step recentres the view and forces a full redraw. The repair gives the texture memory of its own: `sdl2-tinyvcmi-zerocopy.patch` was deleted and replaced by `sdl2-tinyvcmi-privatescreen.patch`, which drops the alias and leaves `SDL_CreateRGBSurface` to allocate, and `SDL_SIMDAlloc` keeps that 32-byte aligned for the blitter because `sdl2-tinyvcmi-engineblit.patch` sets `SDL_SIMDAlignment`. With the alias gone the zero-copy skip in `SDL_RENDERCMD_COPY` no longer matches, so `SDL_RenderCopy` is a real `SDL_BlitSurface` from the private screen into the window surface, which the engine takes. The driver's present became a flip: `firmware/sdl/SDL_tinyvcmivideo.c` no longer copies the window at all, it publishes the page the renderer filled through `TV_VID_BASE`, waits for the blank, and points the window surface at the other page; the first-frame copy and the `SDL_TinyVCMIRebase` call are gone, and VCMI's own screen no longer needs rebasing because it no longer aliases either page. `firmware/vcmi/vcmi-1.7.5-ae350.patch` moves the software cursor's `saveUnderlay` and `render` ahead of `SDL_RenderCopy`, with `restoreUnderlay` after the present, because an arrow drawn after the copy would never reach the display once the screen is private memory rather than the displayed page. Two build failures of this cycle are recorded because both cost board runs. The first was mine: the rewritten present set `TV_VID_BASE` to `win_page(draw)`, but the raster scans a whole TV_VID_WIDTH x TV_VID_HEIGHT page from BASE, so the scan began at the window origin and ran off the end of the page into the memory after it; the operator saw the game pushed into the top-left with noise along the bottom, and the fix is the page base rather than the window's first pixel. The second is the trap entry 9 recorded and this session still fell into twice: `firmware/sdl/SDL_tinyvcmivideo.c` compiles into `libSDL2.a`, not into the app, so `make -C firmware/apps/vcmi` relinked against an archive thirty minutes stale and shipped a binary without the fix while the ELF's own timestamp looked current. `tools/build_sdl2.sh` must run, and the archive's timestamp compared against the driver's, before any driver change is trusted. Verified in `build/runs/up-20261206T171758/vcmi-private3.log`, built `VIDEO_CHECK=0 PROFILE_HZ=0 PROFILE_HOTSPOTS=0` so the acceptance run carries no profiler distortion: no `TVBLITFAIL`, no `TVCP` and no `window must be` line, and the operator confirmed the main menu, the adventure map with its animations, the windmill, the cursor and the battle screen all correct. Not measured: the present rate and the copy's cost, since this build has no profiler; the operator reports the hero walking a little slowly with the motion still fluid, which is the engine's own step pacing rather than a display fault and is the next thing to measure. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` change is this entry, and the active log holds 16 of 100 entries.

#### Next Steps:

Measure the present rate and the copy on the new path with one diagnostic run (`PROFILE_HZ=1 PROFILE_HOTSPOTS=0`), since every prior figure described a driver that copied the window and this one does not; the operator's "hero walks a little slowly" is the thing to quantify, and the fixed 90 ms `animationTime` step in `MapViewController::tick` was derived from a present rate that belongs to the old path and should be re-derived. Then delete the machinery this change made dead, in its own commit: the marks in `sdl2-tinyvcmi-dirtyblit.patch`, the alias registry and `SDL_TinyVCMIRebase` in `sdl2-tinyvcmi-doublebuffer.patch`, the driver's cursor bookkeeping (`cursor_clean`, `page_arrow`, `copy_back`), and the `TVMARK`, `TVDIRTY` and `TVPG` lines, keeping one simple post-copy check of the window. The idle cost is unaddressed: every present now copies the window even when nothing changed, so a skip-when-untouched flag set by the existing blit and fill hooks is worth having for the menu. MiSTer-VCMI's `0004` and `0005` are still unapplied and are now the natural next map work, since the reason not to touch this loop has gone. The `sched_yield` in `blit_rect` and `engine_rect` that entry 1 asked to remove is still in the build, and with the present no longer copying there is less reason to keep it. The freeze did not recur in this session and remains under monitoring with the fixed report in the image; the scripted route still needs re-deriving at 800x600, the tick-unit fix (TOOL-081) still blocks its double click, and audio is still deferred.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-privatescreen.patch
- firmware/sdl/sdl2-tinyvcmi-zerocopy.patch
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 17 COMMIT Unreleased 2026-12-06T17:49:37-07:00

#### Coming From:

Unreleased 68ece32

#### Purpose:

Record the first long acceptance session on the private-screen build, and retire the log's correlation between thread 9's exit and the game-start freeze.

#### Outcome:

The private-screen build ran thirty minutes to its own timeout with the operator playing, and the log shows the whole route succeeding: `Map loaded!`, `Gamestate initialized!`, the five players' environments prepared, `Opening BattleAI`, and a `Music/Win Battle` line, so the operator reached the map, entered a battle and won it. `build/runs/up-20261206T171758/vcmi-private3.log` is 173 lines and carries no `TVBLITFAIL`, no `TVCP` and no `window must be` line, and the run ended only because `tang_ae350run` reached its 1800 s limit while the program was still present. The finding that matters for diagnosis is a counter-example to entry 7. That entry recorded that "thread 9 exiting with seven left on the ring was seen in the profiler-off run that did freeze" and treated the shape as a correlate worth watching; this run has exactly that shape, `TVTHR exit 9@4a7ecfe8 live=7 held=0` at `Gamestate initialized!`, four lines before the player environments are prepared, and the game did not freeze: the map, the hero, the battle and its ending all completed after it, with four card reads still logged behind the exit and no thread created afterwards. So an AI or battle thread exiting at game start with seven threads left is ordinary teardown and must not be read as the freeze's signature; what distinguishes a freeze remains what entry 14 established, a wait whose `waited=` keeps climbing, and this session's threads never had one because there was no freeze to show. A second, smaller observation is that thread 4 also exited during the load at `live=3`, which is the loader's own thread finishing, so thread churn during start-up is normal twice over. The operator's report of this session is that the flicker, the stutter, the flashing tiles and the misdrawn areas are all gone, the windmill is correct, the battle screen is perfect, and the only remaining complaint is that the hero walks slowly with the motion still fluid; that is a pacing question rather than a display fault and belongs to the measurement entry 16 asked for. No file changed this cycle, so the outcome is evidence and a correction rather than code. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` change is this entry, and the active log holds 17 of 100 entries.

#### Next Steps:

Take the measurement entry 16 asked for on the new path, since the display is settled and the remaining complaint is speed: one `PROFILE_HZ=1 PROFILE_HOTSPOTS=0` run played into a battle gives the present rate, the copy's cost and the hotspot distribution, and the fixed 90 ms `animationTime` step should then be re-derived because it was tuned to a present rate that belonged to the copying driver. That same run answers the audio question the operator asked, how much of the A25 is free during a battle, at least as a share of time by function. Do not reintroduce a thread-exit signature as freeze evidence; if the freeze returns, read the fixed report's `from=` and `waited=` fields, and treat a wait that keeps climbing as the only signal. The audio plan is being reviewed separately and no audio work is authorised by this entry. Also still open: the dead marking machinery the private-screen change left behind, the idle-cost copy that runs even when nothing changed, MiSTer-VCMI's `0004` and `0005`, the `sched_yield` in the blitter waits, and audio.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: PASS

---
## 18 COMMIT Unreleased 2026-12-06T18:12:02-07:00

#### Coming From:

Unreleased c286b57

#### Purpose:

Give SDL the tick unit its contract specifies, and make `SDL_Delay` yield, so the engine's timing code sees milliseconds and a waiting thread no longer starves the cooperative scheduler.

#### Outcome:

Ticks are milliseconds and `SDL_Delay` yields, with no behaviour change the operator can see. `firmware/sdl/SDL_systimer_tinyvcmi.c` divided by `TV_CORE_HZ / 1000000` and so returned microseconds, against SDL's documented unit and every caller's assumption; it now divides by `TV_CORE_HZ / 1000`, confirmed in the linked image rather than assumed, the constant appearing as `lui a2,0xb7; addi a2,a2,432` = 749,568 + 432 = 750,000, which is 750 MHz over 1000. `SDL_Delay` no longer waits on ticks but on the cycle counter directly, because with milliseconds a tick loop cannot wait less than a millisecond and would round every short delay up; while it waits it calls `sched_yield` through a weak reference, the same pattern `SDL_tinyvcmivideo.c` already uses, since nothing preempts the A25 (AE350-005) and a bare spin starves every other thread for the whole delay, which is what kept TinyExult silent (its AUDIO-003). The coupled change the review warned about was real but its instance was not a scattered set of multipliers: the only `ms * 1000` on ticks in the tree was inside `SDL_Delay` itself, and VCMI's other tick consumers are its scroll inertia and SDL's own event accounting. Two consumers were checked and are unaffected: `FramerateManager` takes its time from `Clock::now()`, the runtime's own cycle clock rather than SDL ticks, so frame pacing and the 100 ms clamp are untouched; and no object in the tree multiplies ticks by 1000. The build trap of entries 9 and 16 was avoided this time by rebuilding `tools/build_sdl2.sh` and comparing the archive's timestamp against the driver's before relinking the app. Verified in `build/runs/up-20261206T180012/vcmi-timer.log`, built `VIDEO_CHECK=0 PROFILE_HZ=0 PROFILE_HOTSPOTS=0`: the menu came up, the operator played and reports the double click working and "everything seems to work the same", and the log carries no `TVBLITFAIL`, no `TVCP` and no `window must be` line. A correction to entry 12 is recorded rather than left standing. That entry said the double click "cannot work on this port" and that it explained why a scripted run did not move the hero. The first half is right and the second is wrong. Right: SDL counts a press's multiplicity in `src/events/SDL_mouse.c` by testing `SDL_TICKS_PASSED(now, last + double_click_time)` with a 500 ms constant, so while ticks were microseconds the window was 500 microseconds and no human press pair could ever fall inside it. Wrong: that had no user-visible consequence, because VCMI has exactly two `DOUBLECLICK` consumers -- `CTavernWindow::HeroPortrait` and `CObjectListWindow::CItem`, both in `client/windows/GUIClasses.cpp` -- and both also listen to `LCLICK`, so double click was only ever an accelerator on objects that already responded to one click. And it did not explain the hero: Heroes III moves a hero on a single click of a destination tile, so the scripted run's failure to move was not a click-multiplicity problem at all and the two-click sequence it used was the wrong experiment. The operator's report that the double click "always worked" is therefore consistent with the bug existing and being invisible. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` change is this entry, and the active log holds 18 of 100 entries.

#### Next Steps:

Take the second step of the audio plan, which is the only part of the music question that is still open: rebuild SDL2 and SDL_mixer with `SDL_MARCH=rv32imfdc_zicsr_zifencei` and `-DMUSIC_MP3_MINIMP3`, grep the resulting objects for `fscsr`, `fsrm` and `fsflags` (AE350-013's hazard), and on one profiler run time a second of MP3 decoded, mixed and resampled. That run must also compare the menu's `TVPH` against this build, because it rebuilds `libSDL2.a`, which is where the video driver lives. Do not re-derive the FPU question: VCMI, its dependencies and the runtime are already `rv32imfdc` / `ilp32` (`tools/cmake/ae350-threads.cmake:54`, `firmware/rt/rt.mk:56`), only SDL is soft-float, `ilp32d` is unusable here because the toolchain ships no such multilib and the whole tree is `ilp32`, and TinyPhosphor proves an integer MP3 decoder plays 7-minute tracks on this board with zero underruns. Also still open: the dead marking machinery the private-screen change left behind, the present copying the window even when nothing changed, MiSTer-VCMI's `0004` and `0005`, the `sched_yield` remaining in `blit_rect` and `engine_rect`, the scripted route's re-derivation at 800x600, and audio.

#### Files Modified:

- firmware/sdl/SDL_systimer_tinyvcmi.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 19 COMMIT Unreleased 2026-12-06T18:21:01-07:00

#### Coming From:

Unreleased 38aef59

#### Purpose:

Measure what one second of music costs the A25 through the two parts of the path that use floating point, since that was the only open question about music and the rest of the audio plan depends on the answer.

#### Outcome:

One second of music costs about 125 ms of the A25, or 12.5 per cent, so music fits with room to spare. The measurement was made before any hardware work, as the plan required: `tools/build_sdl2.sh` and `tools/build_sdl2_addons.sh` were rebuilt into `build/sdl-fpu` with `SDL_MARCH=rv32imfdc_zicsr_zifencei`, the add-ons script gained an opt-in `MUSIC_MP3=1` that adds `-DMUSIC_MP3_MINIMP3` and compiles `music_minimp3.c`, and `firmware/apps/mp3_bench` measures the decode and the resample on the board under `ae350run`. Against `/card/data/Mp3/AITheme0.mp3` (746,847 bytes, 44,100 Hz stereo, 46.79 s of audio): minimp3 decoded all 4,126,464 samples in 1,398.3 ms, which is 29.9 ms per second of audio; SDL's resampler converted 44,100 to 48,828 Hz into 9,135,464 bytes in 4,473.1 ms, which is 95.6 ms per second of audio; together 125.5 ms per second of music, 12.5 per cent of the A25. The resampler is three quarters of the cost and the decoder a quarter. Both use the hardware FPU rather than soft-float: `music_minimp3.o` holds 256 `flw`, 110 `fsw`, 65 `fadd.s` and 59 `fmul.s` against zero `__addsf3`-family libcalls, and `audio_SDL_audiocvt.o` holds 367 `flw`, 184 `fsw` and 73 `fmul.s` against zero libcalls. AE350-013's control-register hazard was checked and is not triggered by anything on this path: across every SDL object the only `fsflags` writes are two in `SDL_stdlib.o`, in the maths wrappers that save the flag register around a comparison, and the benchmark verifies their results on the board rather than assuming them -- "SDL maths correct (fabs, copysign, ceil, floor, sqrt)". The measurement also settles the coupling the review predicted: the only `ms * 1000` on ticks in the tree was inside `SDL_Delay`, which entry 18 rewrote. Two corrections belong here. Earlier entries and the review described the music decoders as needing floating point that the port lacked; in fact VCMI, its dependencies and the runtime have been `rv32imfdc` / `ilp32` since entry 52 (`tools/cmake/ae350-threads.cmake:54`, `firmware/rt/rt.mk:56`), and only SDL was soft-float, so this was a rebuild and not a port. And this cycle's own first run used the wrong card path: the benchmark was built with `/card/Mp3` after a wrong inference from a directory listing, which failed to open the file, before `/card/data/Mp3` -- the path it had all along, since `/card` maps to `root/media/vcmi` -- was restored; the run quoted above is from the correct path. Not measured: SDL_mixer's own mixing cost, which is per output sample rather than per decoded sample and is integer code; and the menu's `TVPH` on this FPU build, because the app was not relinked against `build/sdl-fpu` and so the video path is untouched -- the guard is still owed before an FPU SDL binary ships, since `libSDL2.a` is where the video driver lives. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` change is this entry, and the active log holds 19 of 100 entries.

#### Next Steps:

Before any FPU SDL binary ships, build the VCMI app against `build/sdl-fpu` and compare the menu's `TVPH` with entry 17's baseline: that rebuild swaps the archive holding the video driver, and a present-rate change would mean the FPU build perturbed drawing. Then the hardware stage, in which hdl-util's `hdmi.sv` replaces `dvi_tx` and `i2s_out` is taken from TinyExult at 8192 pairs, gated by `board_gate.sh` and `audio_check.py` on every image that closes timing. Keep `MUSIC_MP3` at 0 in the shipping build until stage 4: the measurement shows music is affordable, not that it is ready. Also still open: the dead marking machinery the private-screen change left behind, the present copying the window even when nothing changed, MiSTer-VCMI's `0004` and `0005`, the `sched_yield` remaining in `blit_rect` and `engine_rect`, the scripted route's re-derivation at 800x600, and audio.

#### Files Modified:

- tools/build_sdl2_addons.sh
- firmware/apps/mp3_bench/main.c
- firmware/apps/mp3_bench/Makefile

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---
## 20 COMMIT Unreleased 2026-12-06T18:56:16-07:00

#### Coming From:

Unreleased a4784f1

#### Purpose:

Check that an SDL built with the hardware FPU draws exactly as the shipping soft-float one does, since the archive being swapped is also where the video driver lives.

#### Outcome:

The FPU build of SDL draws identically and the guard passes, so a music-capable SDL is not a drawing risk. Two builds of the same VCMI source were made instrumented (`PROFILE_HZ=1 PROFILE_HOTSPOTS=0 PROFILE_MS=10000 VIDEO_CHECK=0`) differing only in which archive they link, `build/sdl` (shipping, `rv32imc`) against `build/sdl-fpu` (`rv32imfdc`, built in entry 19), and each was run to the main menu on its own cold boot: `build/runs/up-20261206T184303/tvph-soft10.log` and `build/runs/up-20261206T184945/tvph-fpu10.log`. Both produced 19 profiler windows and 14 `TVPH` samples, and they agree within noise: median mean present interval 34.0 ms and 34.0 ms, present cost median 21 ms and 20 ms, presents 3,949 and 3,975 over the same 300 s (0.66 per cent apart, which is boot-to-boot variation), frames 3,964 and 3,990. The `TVPH` shapes match too, both almost entirely in the 250 ms bucket on a still menu with one present in the 16 to 31 ms bucket, which is VCMI redrawing only when something changes. Nothing ships from this: the plan keeps `MUSIC_MP3` at 0 and the shipping archive soft-float until the audio stages need the decoder, and the result is evidence that the swap is safe when they do. A diagnostic obstacle was found and worked around, and it is worth recording because it silently cost a run: the profiler's dump is gated on `tv_rt_quiet` (`firmware/rt/profile.c:339`), which `firmware/rt/card.c` holds for the whole of every card request, and on a still menu VCMI issues an `INPUT` request every poll that has nothing to answer, so with no hand on the mouse most windows were suppressed -- the first attempt at 60 s windows printed 1 of the 6 it should have. Ten-second windows get through often enough to sample. This is why earlier menu `TVPH` figures in this log came from runs where the operator was active, and it is not a fault in the profiler: the gate exists so a dump cannot corrupt a card reply. Two smaller notes: a detached `ae350run` leaves the program running and holding UART1, so each leg of a comparison needs its own power cycle; and the app's `SDL_DIR` is a simple assignment, so `make SDL_DIR=.../build/sdl-fpu` selects the FPU archive without editing anything. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the only `.ai/` change is this entry, and the active log holds 20 of 100 entries.

#### Next Steps:

Start the hardware stage. hdl-util's `hdmi.sv` replaces `fpga/ae350_ddr3/dvi_tx.v`, which is 146 lines of video-only TMDS with no data islands, against 376 lines plus ten support modules in TinyPhosphor's `src/hdmi/`; the replacement is the shape TinyExult already proved on this `video_ddr3.v` lineage (VIDEO-006, the `vid_pix` lead of two), so port it rather than writing data islands into `dvi_tx`. `i2s_out` comes from TinyExult at `DEPTH_BITS 13` -- 8192 stereo pairs, 167.8 ms, four times TinyPhosphor's 42.7 ms -- because a game cannot promise the CPU feeds it continuously. Every image that closes timing goes through `board_gate.sh` with `audio_check.py`, never on the nextpnr report alone (AUDIO-005). Take hdl-util's `LICENSE-MIT` (Sameer Puri, 2019) into `THIRD_PARTY.md`, and note that TinyExult's `hdmi_silent.sv` is GPL-3.0-only and this repository is GPL-3.0, so it copies in cleanly. Also still open: the dead marking machinery the private-screen change left behind, the present copying the window even when nothing changed, MiSTer-VCMI's `0004` and `0005`, the `sched_yield` remaining in `blit_rect` and `engine_rect`, the scripted route's re-derivation at 800x600, and audio.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---
## 21 COMMIT Unreleased 2026-12-06T21:49:28-07:00

#### Coming From:

Unreleased a53427c

#### Purpose:

Give the bitstream an audio path by replacing the video-only transmitter with hdl-util's HDMI 1.4a one and adding the I2S sample FIFO, so a later cycle can carry sound.

#### Outcome:

The transmitter replacement is on the board and the operator reports "everything works perfect": the picture, the 800x600 window, the menus and the map are all correct on hdl-util's HDMI transmitter, with the DVI-only `dvi_tx.v` no longer instantiated. The port was taken from TinyExult at `5983891` rather than re-derived, and the files are byte-identical to its copies: eleven files in `fpga/ae350_ddr3/hdmi/` including hdl-util's `LICENSE-MIT`, plus `i2s_out.sv`. `fpga/ae350_ddr3/top.v` is generated, so the edits belong to `tools/ddr3_write.py` and were made there: the `dvi_tx` instance became `hdmi_silent` plus `ELVDS_OBUF tmds_buf [3:0]`, and the audio pair is latched on `pix_clk` from `i2s_out`'s toggle, with `clk_audio` raised for one pixel clock — a free-running bus-domain clock carried no audio at all on TinyNES's board. `video_ddr3.v`'s `vid_pix` now follows the transmitter's raster instead of counting its own: it gains `cx_in`/`cy_in` and a `LEAD` parameter (2), because the transmitter presents the pixel whose colour it samples next clock. `ae350_sys.sv` gains the audio ports and an `i2s_out #(.DEPTH_BITS(13))` instance at `0xe8030000`; the perf window had to be narrowed from `exts_addr[17]` alone to `[17] && !audio_hit` or `0xe8030000` would have hit both, and nothing else moved. `tb_video.v` now drives the raster itself with `LEAD(0)`, which keeps the bench's video timing what it measured before. Two build facts cost a run each and are recorded. `fpga/ae350_ddr3/top.v` is a generated file, so editing it directly is overwritten by `tools/ddr3_write.py` and the sweep refuses to run on the stale hash; the generator is the file to edit. And the HDMI sources take their samples as unpacked array ports, which Yosys's Verilog front end rejects ("Insufficient number of array indices for audio_sample_word"), so they go through `read_slang` with the cell libraries loaded both as `-v` sources and as `--blackboxed-module`, as TinyExult's script does; the classic front end also needs `cells_sim.v` loaded as a library or `ELVDS_OBUF` is an unknown array type. Synthesis and the DDR3 boundary gate pass. Twelve seeds were placed in parallel from scratch with `nextpnr-tinyvcmi-arcs`, the patched-chipdb build, because `nextpnr-reuse` cannot load `libpython3.11.so.1.0` after the move to the GIT disk and a changed netlist is not a reuse case anyway; eleven of twelve landed at 89 to 99 MHz on `pclk` against its 100 MHz constraint, which matches TOOL-072's recorded median of 93.11 MHz, and only seed 9 closed every clock: `pclk` 101.17, `pix_clk` 81.65, `bus_clk` 79.80, `core.rx.clk` 59.14, `mclk` 454.13, plus `ae350_clock_check.py` reporting GB10 at all four `bus_clk` taps and no unmeasured pixel-clock bridge. Seed 9 carries one hold violation on `pix_clk`, which TOOL-083 records as the shape that can cost HDMI audio while leaving the picture clean; the picture is confirmed clean on the board and the audio is not yet testable, so that risk is carried forward rather than dismissed. Deployed as `/root/cores/console138k/tinyvcmi.bin`, 4,780,726 bytes, `.bin` SHA-256 `755f52af`, `.fs` SHA-256 `0ce7b6aa`, with DDR3 trained error 0, lanes locked 1111 over 422 trials, hand-over and UART1 at 5 Mbaud; VCMI reached its menu in 100.3 s in `build/runs/up-20261206T213910/vcmi-hdmi2.log` with six threads and no fault line, and the operator confirmed the picture. Nothing writes the audio FIFO yet — `audio_test` is TinyExult's and does not exist here — so this cycle proves the transmitter replacement did not break video; it does not prove audio. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the `.ai/` changes are this entry, and the active log holds 21 of 100 entries.

#### Next Steps:

Prove the audio path with a program that writes the FIFO, because the fabric now has it and nothing exercises it: port TinyExult's `firmware/apps/audio_test` and `tools/audio_check.py`, put a 1 kHz tone on the left and 2 kHz on the right, and read the unit's register at `0xe8030000` for the frame rate, `UNDER` and `DROPS`. Do that before the SDL audio driver, since a silent unit and a silent driver look alike. Watch seed 9's `pix_clk` hold violation specifically: TOOL-083 records a single violation losing HDMI audio with a clean picture, so if the tone is silent or drops out, re-place rather than debugging the driver — `s11` was one hold away from clean and would be the next seed to try. Then the SDL driver with the 44,100-to-48,828 conversion in it rather than SDL's windowed-sinc resampler. Also still open: the dead marking machinery the private-screen change left behind, the present copying the window even when nothing changed, MiSTer-VCMI's `0004` and `0005`, the `sched_yield` remaining in `blit_rect` and `engine_rect`, the scripted route's re-derivation at 800x600, and music.

#### Files Modified:

- THIRD_PARTY.md
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/hdmi/
- fpga/ae350_ddr3/i2s_out.sv
- fpga/ae350_ddr3/tb_video.v
- fpga/ae350_ddr3/top.v
- fpga/ae350_ddr3/video_ddr3.v
- tools/ae350_ddr3_sweep.sh
- tools/ddr3_write.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 22 COMMIT Unreleased 2026-12-06T22:05:22-07:00

#### Coming From:

Unreleased 3a1b13a

#### Purpose:

Prove the audio path entry 21 added to the fabric, by writing the I2S FIFO from a program and hearing the tone on HDMI.

#### Outcome:

Audio works end to end on the board: the operator heard the tone, and the unit's own counters agree. `firmware/apps/audio_test` is TinyNES's test as TinyExult carries it, retargeted to this project's register names; `firmware/include/tinyvcmi.h` gained the register block it needs. Measured in `build/runs/up-20261206T220313/audio-tone.log`, second run, over 10 seconds: `AUDIO RATE=48827.965 WANT=48828.125`, three parts per million from the bus clock over 1536 and inside the test's one-frame quantisation; `FRAMES=488311 UNDER=0 DROPS=0 MIN=4159`, so the A25 kept the 8192-pair FIFO between 4,159 pairs and nearly full for the whole tone with nothing dropped and nothing starved. The tone is 1 kHz on the left and 2 kHz on the right at about -12 dBFS, and the operator heard it on the HDMI output. That settles the one risk entry 21 carried forward: seed 9 has a single hold violation on `pix_clk`, which TOOL-083 records as the shape that can cost HDMI audio while leaving the picture clean, and on this image it costs nothing — both the picture and the audio are correct. The risk is retired for this seed and not for the design: a different placement has its own hold profile, so the gate stays. One documentation defect was found and corrected rather than copied: `i2s_out.sv`'s own header comment gives its base as `0xe8050000`, but the decode has always been `exts_addr[17] && exts_addr[16]`, which is `0xe8030000`, and that is what TinyExult's board runs use and what this tree's `ae350_sys.sv` decodes; the comment is stale in both repositories and the header block records the discrepancy instead of repeating it. The block also documents that the perf registers at `0xe8020000` are narrowed to `exts_addr[17]` alone because of this unit. What this proves is the fabric and the register bus: the transmitter's data islands, the FIFO's level and underrun counting, and the unit's frame clock. It does not prove SDL, SDL_mixer or VCMI's sound, which come next and needed this first, because a silent unit and a silent driver are indistinguishable from outside. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the `.ai/` changes are this entry, and the active log holds 22 of 100 entries.

#### Next Steps:

Port the SDL audio driver, which is the next stage of the reviewed plan and the first thing that can use this path: `SDL_tinyvcmciaudio.c` and `sdl2-tinyvcmi-audio-bootstrap.patch` from TinyExult, the driver added to `tools/build_sdl2.sh`, `SDL_AUDIO_DISABLED` dropped from `SDL_config_tinyvcmi.h`, and the VCMI app linking the thread layer, as TinyExult's AUDIO-003 requires. Have the driver advertise 44,100 Hz and convert to the unit's 48,828.125 Hz itself with fixed-point linear interpolation rather than letting SDL resample, since entry 19 measured SDL's windowed-sinc resampler at 95.6 ms of the 125.5 ms a second of music costs, and `i2s_out` then stays byte-identical to the unit that just played on this board. Keep `TV_AUDIO_DEPTH` in the firmware equal to the bitstream's 8192 (TinyExult AUDIO-004), and turn VCMI's music off for that stage so only sound effects are being judged. Expect the FIFO to run dry on loads and screen changes rather than assuming it will not: nothing preempts the A25 (AE350-005) and a card read does not yield, so a main-thread stall longer than 168 ms drains it, which is a scheduling limit and not a driver fault. Also still open: the dead marking machinery the private-screen change left behind, the present copying the window even when nothing changed, MiSTer-VCMI's `0004` and `0005`, the `sched_yield` remaining in `blit_rect` and `engine_rect`, the scripted route's re-derivation at 800x600, and music.

#### Files Modified:

- firmware/include/tinyvcmi.h
- firmware/apps/audio_test/main.c
- firmware/apps/audio_test/Makefile

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 23 COMMIT Unreleased 2026-12-06T22:20:47-07:00

#### Coming From:

Unreleased 4372b63

#### Purpose:

Put SDL between VCMI and the audio FIFO, so the engine's sound effects reach the HDMI output.

#### Outcome:

Sound effects work in VCMI and the operator reports them "perfect", at the cost of a large slowdown of about one second per tile while a hero moves, which is located but not fixed. The SDL audio driver was ported from TinyExult as-is rather than with the conversion change the reviewed plan proposed: `firmware/sdl/SDL_tinyvcmciaudio.c` runs SDL's callback on a runtime pthread with `ProvidesOwnCallbackThread`, polls the FIFO level and yields, and advertises the unit's own 48,828.125 Hz; `firmware/sdl/sdl2-tinyvcmi-audio-bootstrap.patch` registers it in `SDL_audio.c`'s bootstrap table, `tools/build_sdl2.sh` compiles it and applies that patch, and `SDL_config_tinyvcmi.h` lost `SDL_AUDIO_DISABLED` for `SDL_AUDIO_DRIVER_TINYVCMI`. Moving the 44,100-to-48,828 resampling into the driver was deliberately not done: for this stage music is off and SDL_mixer converts a sound effect once at load rather than continuously, so the 95.6 ms a second that entry 19 measured for SDL's windowed-sinc resampler does not apply here, and replacing board-proven code to save nothing measurable would have been the wrong trade; it belongs to the music stage, measured. Verified in two steps. `firmware/apps/sdl_audio_test`, TinyExult's test ported here, proves SDL's own path in `build/runs/up-20261206T221044/sdl-audio-test.log`: `SDL AUDIO tinyvcmi 48828 Hz 2 ch, 1024 samples`, 484 callbacks, `UNDER=0 DROPS=0`. Then VCMI in `build/runs/up-20261206T221044/vcmi-audio.log`: `Mix_OpenAudio error` is gone where every previous run printed "SDL not built with audio support", the thread count went from six to seven, and `riscv-none-elf-addr2line` on the created thread's function resolves to `tinyvcmi_audio_thread`, still alive at the end of the log. `/ram/config/settings.json` is seeded with `general.music` 0 and `general.sound` 88 so only sound effects are judged; the key is `general` and not a top-level `audio`, which is what the schema requires and what a first attempt got wrong. The slowdown is located in VCMI's own code and is a first-play cost, not a steady one: `CSoundHandler::getSoundChunkCached` checks `soundChunks` and calls `getSoundChunk` on a miss, which does `CResourceHandler::get()->load(sound.addPrefix("SOUNDS/"))->readAll()` and then `Mix_LoadWAV_RW`; so the first play of every distinct sound is a whole-file read from the card plus a decode and a conversion to the device format, and only then is it cached. A hero crossing varied terrain plays many distinct footstep sounds, so moving drains that cache entry by entry and every new sound costs a card round trip. That is a hypothesis with the mechanism read from the source, not a measurement: this build is `PROFILE_HZ=0`, so the log carries no card counters to confirm it with. What is established is that the cost is in the engine's sound handler and not in the driver, because the driver's own test ran 484 callbacks with no underrun and no drop. The core-syntax audit was run: `.ai/core.md` is unchanged at 5559 bytes, the `.ai/` changes are this entry, and the active log holds 23 of 100 entries.

#### Next Steps:

Measure the slowdown before changing anything, because the mechanism above is a hypothesis: build one `PROFILE_HZ=1 PROFILE_HOTSPOTS=0` run, move a hero across several tiles, and read the card counters (`read=` count and bytes) and `retries` against frames, then confirm that reads climb one whole sound per new tile sound. If they do, the fix is to load the sound set ahead of the movement rather than on first play: either warm `soundChunks` for the sounds a map will use as it loads, or read sounds from a preloaded block instead of a card round trip per file. Note the arithmetic that makes this worth fixing rather than tolerating: at 22,050 Hz mono IMA ADPCM each sound is small on the card but a 17.7 times larger chunk in RAM once converted to 16-bit stereo at 48,828 Hz, so warming the whole set has a memory cost that must be counted against the DDR3 the game already shares (the review's 770 MB figure for the entire archive). Then the music stage, which needs `-DMUSIC_MP3_MINIMP3` and `music_minimp3.c` in `tools/build_sdl2_addons.sh` (the hook exists and is off), `general.music` raised, and the driver's own 44,100 conversion once it can be measured against a continuous stream. Expect music to stall on loads and screen changes rather than assuming it will not: a card read does not yield and nothing preempts the A25, so a main-thread stall longer than the FIFO's 168 ms drains it. Also still open: the dead marking machinery the private-screen change left behind, the present copying the window even when nothing changed, MiSTer-VCMI's `0004` and `0005`, the `sched_yield` remaining in `blit_rect` and `engine_rect`, the scripted route's re-derivation at 800x600, and the intermittent game-start freeze.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmciaudio.c
- firmware/sdl/sdl2-tinyvcmi-audio-bootstrap.patch
- firmware/sdl/SDL_config_tinyvcmi.h
- firmware/apps/sdl_audio_test/main.c
- firmware/apps/sdl_audio_test/Makefile
- firmware/apps/vcmi/main.cpp
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 24 COMMIT Unreleased 2026-12-07T06:18:49-07:00

#### Coming From:

Unreleased e31b80c

#### Purpose:

Turn on VCMI's music so it plays beside the sound effects entry 23 proved, and retire the documentation that still described this port as silent.

#### Outcome:

Music plays in VCMI: the operator reports it working everywhere at perfect quality with no dropouts, stuttering only while the CPU is busy, during a hero's movement on the adventure map and a unit's movement in battle. Three changes made it audible and one of them was the real switch. `firmware/apps/vcmi/main.cpp` seeds `general.music` at 88 instead of 0, because a zero music volume is silent even with the decoder linked, which is what entry 23 left behind when it set music off to judge the effects alone. `firmware/apps/vcmi/Makefile` links `build/sdl-fpu` in place of `build/sdl`, fixed in the Makefile rather than passed on the command line so a plain `make` cannot silently produce a silent build: that archive is the SDL and SDL2_mixer built with `SDL_MARCH=rv32imfdc_zicsr_zifencei` and `MUSIC_MP3=1`, so `music_minimp3.o` with the bundled minimp3 decoder is in the mixer, and entry 20 had already measured the same archive drawing identically to the soft-float one, which is why the swap is only the decoder. `tools/build_sdl2_addons.sh` no longer claims audio is deferred. Everything else on the path was already there from entries 19 to 23: the `tinyvcmi` audio driver over the I2S FIFO, SDL's windowed-sinc resampler converting 44,100 to 48,828.125 Hz, and VCMI's `Mix_OpenAudio(44100, ...)`. Build passed and linked: `vcmi.elf` is 17,513,894 bytes of text, 335,936 of data and 469,000 of bss, and `riscv-none-elf-nm` finds `mp3dec_ex_open_cb`, `MINIMP3_GetAudio`, `Mix_MusicInterface_MINIMP3`, `tinyvcmi_audio_thread` and `SDL_ResampleAudio` in it. Deployment passed as `/root/tinyvcmi/vcmi-music.elf` on the card, 22,974,124 bytes after `--strip-debug`, SHA-256 `ecc93622...`, run in `build/runs/up-20261207T060749/vcmi-music.log` on the image `tinyvcmi.bin` trained at error 0 with lanes locked 1111 over 422 trials; the engine initialised in 95.3 s, the log carries no `Mix_OpenAudio error` where every run before entry 23 printed one, and thread 3 is created at `40c940bc`, which is `tinyvcmi_audio_thread`. The stutter is named but not measured. Its arithmetic fits the driver as written: the audio thread writes a 1,024-frame buffer only when the FIFO has room for another, so in steady state it holds the 8,192-pair FIFO between about 7,168 pairs and full, a reserve of 146.8 ms at 48,828 Hz, and nothing preempts the A25, so any main-thread stall longer than that reserve drains the FIFO and the unit counts an underrun. A single uncached 64 KiB card block is longer than that reserve on its own -- 64 KiB at the roughly 187 KB/s the 2 Mbaud link moves is about 350 ms, and `firmware/rt/card.c` neither yields nor is preempted during a request -- and entry 23 read `CSoundHandler::getSoundChunkCached` as doing a whole-file card read on the first play of every distinct sound, which is exactly the shape of a first movement across new terrain and of a battle's first unit movement, and is why the other screens do not stutter. That mechanism is read from the source and the arithmetic, not measured: this build is `PROFILE_HZ=0` and nothing prints the FIFO's underrun count, so the stutter is attributed and not proved, and the page copy's 23.5 ms and the hero-movement slowdown entry 23 located remain separate open faults. README and `docs/vcmi-port-plan.md` were corrected where they still said this port had no sound, and the plan's deferred-audio item is marked settled. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 24 of the 100 entries the ring buffer allows.

#### Next Steps:

Measure the stutter instead of reasoning about it: build one `PROFILE_HZ=1 PROFILE_MS=10000 PROFILE_HOTSPOTS=0` run, move a hero onto new terrain and through one battle, and print the unit's underrun count from `TV_AUDIO_STATUS` bits 31:16 once a second beside `TV_VID_FRAMES`, so the drain is correlated with the card counters' `read=` and `retries` rather than assumed; if the underruns and the card reads rise together, the fix is to stop the main thread holding the FIFO hostage, either by warming `soundChunks` for the sounds a map will use as it loads, as entry 23 proposed, or by making the card request loop yield to the scheduler between 8 KiB blocks, which is not free because `firmware/rt/card.c`'s single `reply_buf` is only safe while nothing else can enter it, so a yield there needs that buffer made per-request first. Do not raise the FIFO depth for this: 8,192 pairs is already four times TinyPhosphor's and the stall is 350 ms against a 147 ms reserve, so the depth would have to double to hide one block and still lose two. In parallel, the driver's `hidden->underruns` field is dead -- its comment promises a diagnostic line that was never written -- so either wire it to `TV_AUDIO_STATUS` or delete it when the counter above lands. Also still open from entry 23: the hero-movement slowdown itself, and the map tiles drawn outside the viewport, the `sched_yield` in `blit_rect` and `engine_rect`, MiSTer-VCMI's `0004` and `0005`, and the intermittent start-up freeze.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/apps/vcmi/main.cpp
- tools/build_sdl2_addons.sh
- README.md
- docs/vcmi-port-plan.md

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 25 COMMIT Unreleased 2026-12-07T06:42:07-07:00

#### Coming From:

Unreleased d8d8275

#### Purpose:

Measure the music stutter the operator reported during hero movement and battle, which entry 24 could only attribute to the audio FIFO running dry and which entry 24's own next step proposed to test against the card counters.

#### Outcome:

The stutter is real, it is measured, and the card-read explanation entry 23 and 24 carried is falsified. The instrumentation is in the profiler rather than in a thread of its own: `firmware/rt/profile.c` samples the audio FIFO's level in the machine-timer interrupt, reads the unit's own underrun, frame and drop counters inside the window dump, and writes one new line per window, `TVAUF min=<level> now=<level> under=<underruns of this window> frames=<frames sent> drops=<refused writes>`; `firmware/rt/include/tv_profile.h` documents it. That path was chosen because it already owns the UART gate (`tv_rt_quiet`), the line pacing and the once-a-window cadence, so the counters cannot corrupt a card reply and cost no second observer. The run is one interactive session in `build/runs/up-20261207T062323/vcmi-music-prof.log`, built `PROFILE_HZ=1000 PROFILE_MS=10000 PROFILE_HOTSPOTS=0`, on an image that trained at error 0 with lanes locked 1111 over 422 trials, after the board was power-cycled with the operator's two-wire relay script because the previous run still held the core. The operator started a scenario, walked a hero across new terrain and fought a battle. Of the 90 windows that had music playing, 69 report `under=0` and 21 report a drain, 16.2 s of starvation in 903 s, 1.8 per cent, which is a lower bound because the unit's underrun field is 16 bits and a window can wrap it more than once. The static main menu is clean for 540 s across windows 10 to 63, holding the FIFO between 5,288 and 6,788 of its 8,192 pairs and never draining, which is the operator's "perfect quality when the CPU is not super busy" seen from the unit's side. Starvation appears exactly in the interaction windows: windows 82 to 88 cover the hero's movement and a battle's opening and starve 0.37 to 1.27 s each, and windows 65 to 75 cover entering the map. The card-read hypothesis is what this cycle disproves: window 86 spends 9.03 s of its 10.09 s inside 50 card reads, 89 per cent of the window, and starves only 0.37 s, while window 83 performs no card read at all and starves 0.93 s, and window 82 performs 2 reads for 0.38 s and starves 1.22 s. So the drain is not proportional to card I/O, and a whole-file sound read is a contributor at most rather than the cause; what the starved windows share instead is heavy main-thread work with few presents, between 0.1 and 15 frames a second against the menu's 30, which is the drawing path holding the A25 while nothing preempts it. What is established is therefore narrower than what was assumed: the unit genuinely goes dry, the driver never overruns it (`drops=0` in every window) and never mis-feeds it, the audio thread keeps the average rate at 48,828 frames a second, and the gap is scheduling on a cooperative core rather than data starvation. Unmeasured and needed: which code holds the CPU across those gaps, since this build has the hotspot table off and the width of one drain cannot be told from the 16-bit counter. Note that `TVPH`'s `max=` is a session-wide figure and not a window's, so the 5,566 ms present interval in these windows is the load stall of entry 24's session, not a per-window reading. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 25 of the 100 entries the ring buffer allows.

#### Next Steps:

Name the code that holds the CPU, because the fix depends on which it is: measure the audio thread's own scheduling gap directly by having the driver record the longest interval between two `PlayDevice` calls and export it as a weak symbol the profiler prints beside `TVAUF`, which turns the wrapped 16-bit drain count into one honest worst-case figure per window, and pair it with one `PROFILE_HOTSPOTS=1` run at a reduced `PROFILE_HZ` such as 250, since entry 19 warned that the kilohertz table walk evicts the D-cache and perturbs the very drawing being measured. If the gaps land in the page copy, the hero animation's tile blits or the battle's drawing, the fix belongs to the cooperative scheduler and not to audio: a yield inside the long drawing loops, which entry 96 added to `blit_rect` and `engine_rect` and left unproven, is the shape to test, and it must be tested against the present rate and the map's animation rate so the yield is not paid for in picture. Do not enlarge the audio FIFO as the first move: it buys 168 ms more per depth doubling in block RAM and in a re-place under TOOL-083's pixel-clock hold rule, and a drain of more than a second per window would need a depth that doubles the fabric's audio storage. The music's own conversion stays as it is, 44,100 to 48,828 through SDL's resampler, since entry 19 measured it at 95.6 ms a second but entry 24 measured no starvation at all on a static screen. Also still open: entry 23's hero-movement slowdown, the map tiles drawn outside the viewport, the `sched_yield` in `blit_rect` and `engine_rect`, MiSTer-VCMI's `0004` and `0005`, and the intermittent start-up freeze.

#### Files Modified:

- firmware/rt/profile.c
- firmware/rt/include/tv_profile.h

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 26 COMMIT Unreleased 2026-12-07T09:37:41-07:00

#### Coming From:

Unreleased a20ab34

#### Purpose:

Apply MiSTer-VCMI's two map-view patches to attack the hero-movement slowdown entry 25 left open, and fix what that rebuild exposed.

#### Outcome:

The patches did not speed movement up, but the cycle fixed the cursor, a battle crash and a movement regression, and made the port patch reproducible for the first time. Two build defects were found before any patch ran. `tools/build_vcmi.sh` still configured against `build/sdl` while entry 24 had moved the app to `build/sdl-fpu`, so CMake failed on a missing `SDL2_image` include directory; the script now names `build/sdl-fpu`, the same archive the app links. And `firmware/vcmi/vcmi-1.7.5-ae350.patch` was malformed: its `presentScreenTexture` hunk read `@@ -678,10 +713,39 @@` while the body carried 42 added lines, so both `git apply` and GNU `patch` refused it and `build_vcmi.sh` could never have re-applied it from a clean tree, which means entry 24's own build depended on a tree state the patch could not reproduce. The count was corrected to 42 and the result verified: from pristine, `git apply` the patch, and the tree's diff equals the patch byte for byte. MiSTer-VCMI's `0004-mapview-batch-tile-blits.patch` and `0005-mapview-fast-pan.patch` were then applied, saved into the port patch and built. The rebuild lost the mouse cursor at the main menu. The bisect was empirical: `vcmi-music.elf`, the entry-24 binary the operator last saw working, showed its cursor, the patched build did not, and a patched build with `PROFILE_HZ=0` also did not, which ruled out the profiler; a symbol-size comparison showed `MapViewCache::render` the only changed function in the client while `client/mainmenu/` never references `MapViewCache`, so the patches could not be the cause by code; and disassembling `ScreenHandler::presentScreenTexture` in both binaries showed they queue the draws in opposite order. The patch file had drifted from the tree that built the working binary: entry 16 had moved `ENGINE->cursor().render()` ahead of `SDL_RenderCopy(mainRenderer, screenTexture, ...)`, reasoning that a private screen would not carry an arrow drawn later, but the screen copy is a queued renderer command, so an arrow queued first is painted over by the full-screen copy. The order that works was restored: copy, flush, save the underlay, draw the cursor, present, restore the underlay. The battle screen then froze, and the log carried the fault: `BAD TRAP C=00000005` (load access fault) at `BattleHero::render`, `BattleHero.cpp:66`, immediately after `LoadFrame error: SPRITES/CMFLAGL, Group: 0, Frame: 8`. `BattleHero::tick` wraps the flag frame with a single `if(flagCurrentFrame >= flagAnimation->size(0))`, and this port's entry 6 raised the frame-time clamp from 100 ms to 1000 ms, so at `currentSpeed` 10 fps one tick advances ten frames, more than the flag's eight-frame cycle; one subtraction cannot wrap it, `CAnimation::getImage` is asked for a frame that does not exist and returns null, and `render` dereferences it. Upstream already wraps with `while` in `CreatureAnimation` and `CursorHandler`, the latter commented "just in case of extremely low fps", so `BattleHero` is the outlier; its wrap is now a `while` loop. Finally the patches made movement slower, and the log showed why: `0005` copies the whole viewport twice per fast-pan frame, once to shift the previous frame in (`MapViewCache.cpp:166`) and once to re-snapshot it (`:243`), and movement windows went from exactly one engine blit per present in entry 25's baseline to two, 134 presents against 267 calls. `0005` was reverted and `0004` kept. `0004` does reduce the A25's small-blit pixels in movement windows from about 6.66 M to about 1.1 M but leaves the frame rate and the starvation unchanged, so it neither fixes the slowdown nor costs anything measurable. The final build is 17,517,246 bytes of text, 335,936 of data and 469,064 of bss, deployed as `/root/tinyvcmi/vcmi-batchonly.elf`, 22,978,252 bytes, SHA-256 `5c7b57f2...`, in `build/runs/up-20261207T093017/batchonly.log` on an image that trained at error 0 with lanes locked 1111 over 422 trials, reaching the menu in 96.6 s with no trap; the operator reports the cursor visible, no freeze in a battle with a hero, and the movement speed the same as before. One correction belongs here: entry 25's committed counts were read from its log while the run was still going, and the completed log has 140 windows with music, 25 starved and 17.3 s of 1405 s, 1.2 per cent, which strengthens that entry's conclusion instead of changing it. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 26 of the 100 entries the ring buffer allows.

#### Next Steps:

Measure where a hero step's CPU time goes, since this cycle established that it is not the blitting: `0004` cut the A25's blit pixels sixfold with no change in frame rate, and `0005` only added work. Run the profiler with `PROFILE_HOTSPOTS=1` at `PROFILE_HZ=250` while a hero crosses several tiles, as the consultant review proposed, and expect the answer among `PathfinderCache::getPathsInfo`'s `buildPaths` after each `invalidatePaths`, the server's move handling, the fog-of-war and minimap updates, and `MapAudioPlayer::updateAmbientSounds`; that run is what decides whether the fix is deferring path rebuilds until the hero stops or yielding inside the per-step work, and neither should be attempted before it names the code. Do not re-apply `0005` on this hardware: two full-viewport copies per frame cost more than the tile blits they save, and the measurement that says so is above. Keep `0004` unless a later run shows it costing something, since its only measured effect so far is fewer A25 pixels. The stutter entry 25 measured is unchanged: the FIFO still drains during hero movement and battles, and the same hotspot run should be read against `TVAUF` to see whether the draining windows are the same ones. Also still open: the map tiles drawn outside the viewport, the `sched_yield` in `blit_rect` and `engine_rect`, the intermittent start-up freeze, and the driver's dead cursor-overlay code (`cursor_clean`, `page_arrow` and `copy_back` are written but never read), which is what made the draw order load-bearing in the first place.

#### Files Modified:

- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/build_vcmi.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 27 COMMIT Unreleased 2026-12-07T10:07:21-07:00

#### Coming From:

Unreleased c4db8c6

#### Purpose:

Test the consultant addendum's hypothesis that the adventure map's slowdown comes from the minimap repainting the whole adventure screen on every frame the view moves, since entry 26 had ruled out tile blitting.

#### Outcome:

The hypothesis is confirmed on the board: the operator reports hero movement "much better" and everything working perfectly, and the cost was the minimap's parent redraw, not the tile blits. The mechanism was verified in the source before the change was built. `CMinimap::onMapViewMoved` (`client/adventureMap/CMinimap.cpp:253`) called `setRedrawParent(true); redraw();` on every view move, and `CIntObject::redraw()` (`client/gui/CIntObject.cpp:234`) then redraws the parent rather than itself; the minimap's parent is the root `AdventureMapWidget`, so each frame of movement repainted the whole 800x600 adventure screen -- background panels, hero and town lists, info and resource bars, buttons and the scaled minimap -- on top of that frame's normal drawing. `AdventureMapInterface::onMapViewMoved` (`client/adventureMap/AdventureMapInterface.cpp:84`) reaches it on every move, and upstream's own comment on that line says the parent redraw exists only to clear the black background around a map that is not square. The change keeps that intent instead of deleting it: the parent redraw is now requested only when `getMapSize().x != getMapSize().y`, so square maps repaint just the minimap and non-square maps behave exactly as before. The evidence that fits is entry 26's: `0004` cut the A25's counted blit pixels sixfold with no change in frame rate, because the counted copies live in `engine_rect` and never see blended panel draws, text or the scaled minimap, which is where the frame actually went. The build is 17,517,292 bytes of text, 335,936 of data and 469,064 of bss, deployed as `/root/tinyvcmi/vcmi-minimap.elf`, 22,978,292 bytes, SHA-256 `7f65b33a...`, in `build/runs/up-20261207T095820/minimap.log` on an image that trained at error 0 with lanes locked 1111 over 422 trials, reaching the menu in 96.3 s with no trap. The log's map windows now reach 28.1 and 30.0 presents a second (windows 27 and 28), where entry 26's build never exceeded 16.6 in a map window; the walk's hitching windows are still slower than idle, between 5.0 and 17.8 presents a second, and `TVAUF` still reports drains of up to 1.18 s in them, so the audio FIFO can still empty during movement even though the operator no longer calls it a problem. No controlled A/B on one route was made, so the size of the gain is the operator's judgement and not a measured ratio; what is measured is that this build reaches the 30 fps present cap in map windows and the previous one did not. The patch was verified to apply from pristine before deployment (`git apply --check` from a clean tree, then the tree's diff compared byte for byte against the patch), because entry 26 found the patch could not be re-applied at all; the non-square branch was kept deliberately rather than tested on the board, since no non-square map was played. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 27 of the 100 entries the ring buffer allows.

#### Next Steps:

Close the loop on the one case the change deliberately preserves and nothing has exercised: play a map whose width and height differ and confirm the black border around the minimap's view rectangle still repaints as the view moves, since that is exactly what the `getMapSize().x != getMapSize().y` branch exists for and a wrong answer there would be the only way this change made something worse. Then re-measure the stutter entry 25 opened, because the fix moved the frame cost without removing it: the walking windows still show `TVAUF` drains of up to 1.18 s, and a `PROFILE_HZ=1 PROFILE_HOTSPOTS=0` run through a walk would say whether those drains fell with the frame cost or are the separate per-step hand-off the review describes. Only if the drains remain should the review's fallback be tried, a `PROFILE_HOTSPOTS=1` run at `PROFILE_HZ=250`, whose next suspects are `PathfinderCache::getPathsInfo`'s `buildPaths` after each `invalidatePaths`, the server's move handling and `MapAudioPlayer::updateAmbientSounds`. Two candidates remain for a cheap win in the same function: `redraw()` still falls through to `showAll` on the minimap's own area and its `SDL_BlitScaled`, which is the whole minimap scaled every moving frame where a shifted copy would do, and the review noted the minimap redraw is the one part of the old parent path worth keeping. Also still open: the map tiles drawn outside the viewport, the `sched_yield` in `blit_rect` and `engine_rect`, the intermittent start-up freeze, the driver's dead cursor-overlay code, and the `TVPH` histogram being session-cumulative rather than per-window, which is why this entry compares whole windows instead of the interval distribution the review asked for.

#### Files Modified:

- firmware/vcmi/vcmi-1.7.5-ae350.patch

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 28 COMMIT Unreleased 2026-12-07T10:40:30-07:00

#### Coming From:

Unreleased 01e7637

#### Purpose:

Find out what hero movement on the adventure map actually costs, after entries 26 and 27 showed the tile blits and the minimap parent redraw were not it.

#### Outcome:

Movement is throughput-bound on the A25 and its cost is diffuse, with no single dominant function; the one pacing experiment this cycle ran was rejected and reverted, and nothing was optimised. Two results. First, the pacing. `MapViewController::tick` advances the walk with `progress += timeDelta / heroMoveTime`, so a tile takes `heroMoveTime` of wall clock whatever the frame rate is; the schema default is 150 ms (`config/schemas/settings.json:425`). Seeding 60 ms through `firmware/apps/vcmi/main.cpp` made the walk faster and the operator reported it "feels like we are skipping frames", which is the arithmetic: at the measured 83 ms a moving frame takes, 60 ms per tile is about 1.4 tiles per presented frame, so a tile completes without being drawn. 150 ms was restored and the finding is recorded in the seed's comment, because it makes the trade explicit: `heroMoveTime` buys speed with smoothness, and both improve only when a frame costs less. Second, the profile. `PROFILE_HZ=250 PROFILE_HOTSPOTS=1` in `build/runs/up-20261207T103113/hotspots.log` (41 windows, 67746 samples, none dropped), read with `tools/profile_report.py` and by aggregating the `TVP` pairs against the ELF's symbols: the walking windows 23 to 25 are 7500 samples over 30 s, which is a saturated core, so 1 per cent of samples is about 0.3 s of CPU a window. Present itself is 18 ms of the 94 ms a moving frame takes and only about 8 per cent of samples are in scheduler waits, so the frame is limited by work and not by latency, and savings convert roughly proportionally into frame rate. Grouped by subsystem, a walking window is about 15 per cent per-pixel alpha blending, 12 per cent audio, 11 per cent `memcpy` and `memset`, 8 per cent cooperative-scheduler polling, 7 per cent map object rendering, 6 per cent keyed 8bpp-to-32bpp blits and 2 per cent card I/O, with the rest spread thin enough that the top thirty functions reach only about 65 per cent between them. The largest single item is `CSDL_Ext::blit8bppAlphaTo24bpp` at 9.6 per cent on its own, a per-pixel palette lookup and blend reached from `SDLImageShared::draw` for images in `EImageBlitMode::WITH_SHADOW`, which is the map objects' shadows; AE350-006 measures an alpha blend at 152.4 cycles per pixel here, so it is DDR3-bound and the only lever is drawing fewer of those pixels. The audio item is the music running continuously: `SDL_ResampleAudio` is 6.0 per cent alone, with `mp3d_synth_granule`, `SDL_MixAudioFormat` and `mp3dec_decode_frame` behind it, which is entry 19's 125 ms per second of music measured on a screen that is doing something else. The page copy shows up as `memcpy` under `SDL_BlitCopy`, 62 per cent of all `memcpy`, which is entry 96's whole-page present at 1.9 MB a frame. Two negative results matter as much as the positive ones: the tile cache is not the problem, since `MapViewCache::updateTile` is 1.2 per cent and its checksum walk is what shows up as object rendering, and the previously suspected per-step game logic is small, with `request` at 1.9 per cent and no pathfinder or `updateAmbientSounds` frame in the walking windows at all. What was not done: no optimisation was written, at the operator's direction to record the findings first, so the movement cost on the board is unchanged from entry 27. The build deployed for this was `build/firmware/apps/vcmi-hotspots/vcmi.elf` with `heroMoveTime` 150, run in the log above on an image trained at error 0, reaching the menu and playing without a trap. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 28 of the 100 entries the ring buffer allows.

#### Next Steps:

If movement is to be made faster, take the three items this profile names, in this order and with the operator's approval each time, since none was implemented. Skip the map objects' shadows behind a build switch: it is about 15 per cent of a walking window, it is the largest single item, it is reversible, and it changes only appearance. Then cache `ScalableImageInstance::dimensions()`, which is about 4 per cent for three virtual calls per image made some ninety thousand times a frame, and is safe because the value only changes when the image is scaled. Then consider the music's conversion, about 6 per cent: entry 23 deferred moving the 44,100 to 48,828 Hz conversion from SDL's windowed-sinc resampler into the driver "once it could be measured against a continuous stream", and this is that measurement, so the choice is now a real one between a cheaper linear resampler and a once-at-load conversion with its memory cost. Together they are about 25 per cent, which takes a moving frame from 94 to about 70 ms, some 14 frames a second, and that is what would make a lower `heroMoveTime` affordable without the skipping the operator saw at 60: at 14 frames a second, 120 ms a tile is two drawn frames. Do not look for a tile-cache or checksum fix, since both were measured small, and do not expect an architectural change to remove the remaining cost, which is spread across a long tail. Also still open from earlier entries: the map tiles drawn outside the viewport, the `sched_yield` in `blit_rect` and `engine_rect`, the intermittent start-up freeze, the driver's dead cursor-overlay code, and the audio FIFO still draining during walks and battles.

#### Files Modified:

- firmware/apps/vcmi/main.cpp

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 29 COMMIT Unreleased 2026-12-07T11:26:41-07:00

#### Coming From:

Unreleased 69c759b

#### Purpose:

Test the consultant addendum's claim that every second present redraws all animated adventure-map content, and, if it held, cut that cost.

#### Outcome:

The claim is confirmed by measurement and the fixes derived from it were rejected on the board, so no source change survives this cycle. The experiment: `adventure.objectAnimation` and `adventure.terrainAnimation` seeded false through `firmware/apps/vcmi/main.cpp`, `PROFILE_HZ=250 PROFILE_HOTSPOTS=0`, run in `build/runs/up-20261207T104833/noanim.log` with the operator confirming no animation was visible. With animations off the idle adventure map held `28.0` presents a second over six windows and `0` per cent of its frames were expensive; with them on, the same map and pointer held `12.3` a second with `49` per cent expensive (`build/runs/up-20261207T103113/hotspots.log`, windows 23 to 34). A previous entry's reading of those windows as "walking" was wrong and is corrected here: the same log's `ptr=` field is fixed at `457,276` for twelve consecutive windows, so the hero was standing still and that profile measures the map, not movement. The mechanism was confirmed in the source: `MapRendererAdventureContext::objectImageIndex` and `terrainImageIndex` both divide the same `animationTime` by the same 180 and the object ID is added to the frame index and not the time, so every animated tile in view changes frame on one tick, and `MapViewCache::updateTile` then re-renders each of those tiles whole, terrain, objects and shadows together. Three fixes were then written and all three were rejected: object shadows off by mapping `WITH_SHADOW` to `ONLY_BODY_IGNORE_OVERLAY` and its overlay twin to `ONLY_FLAG_COLOR` in `MapRendererObjects::getAnimation`, `ScalableImageInstance::dimensions()` memoized, and entry 6's fixed 90 ms animation step reverted to `timeDelta` on the grounds that it only tracked real time because the map happened to run at about 81 ms a present. The build passed after one compile error of my own (`ScalableImage.h` used `Point` with only a forward declaration) and deployed as `/root/tinyvcmi/vcmi-animfix.elf` in `build/runs/up-20261207T111610/animfix.log`, and the operator reported two faults: the map was not perceptibly faster, and sprites were missing from the adventure map. The log shows the frame rate did move, `12.3` to `16.5` presents a second, about 34 per cent, which is a real gain too small to see and not worth a rendering fault. The likely cause of the missing sprites is the `dimensions()` cache: it was invalidated only in `scaleTo`, but `ScalableImageInstance::dimensions()` can be asked before the image has resolved, so a wrong or zero size is cached for the object's life. The shadow change also rested on an assumption that does not hold: `ONLY_BODY_IGNORE_OVERLAY` is absent from the `setOverlayColor` switch in `ScalableImage.cpp`, so it is not simply `WITH_SHADOW` with the shadow made transparent and it changes more than the shadow. The whole patch was reverted to `69c759b` and the tree rebuilt, so the board state is the one the operator accepted at entry 27. Separately, and not yet measured, the operator reported that one AI turn takes over a minute per computer player, which no one would play; the settings were read and found to be the largest lever. `adventureEnemyAI` defaults to Nullkiller2, and its `maxPass` is chosen by map difficulty from `config/ai/nk2ai/nk2ai-settings.json`: pawn 5, knight 10, and rook, queen and king 40, so Normal and above do eight times the work of Easy; `openMap`, `allowObjectGraph` and `useFuzzy` are already false in every profile, and the pathfinder bucket size grows 8, 16, 32 across the same range. Whether those minutes are computation or waiting is not known and was not measured. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 29 of the 100 entries the ring buffer allows.

#### Next Steps:

For an agent picking this up, the AI turn time is the more valuable problem and the animation redraw should be left alone for now. On AI, run one `VCMI_ARGS="--testmap <map> --onlyAI"` build under `PROFILE_HZ=250 PROFILE_HOTSPOTS=1` and read a whole AI turn, because nothing yet says whether the minute is computation in Nullkiller2's pathfinder and behaviour passes or waiting on the card service, the network thread or a lock; that answer decides whether the fix is an AI setting, a scheduler change or I/O. The two settings levers are already identified and need no code: game difficulty selects the `maxPass` profile, and `adventureEnemyAI` can be set to Nullkiller or EmptyAI instead of Nullkiller2, but both change how the AI plays and neither was measured. On the animation redraw, the measurement stands (12.3 against 28.0 presents a second, 49 per cent of frames expensive) and the mechanism is confirmed above, so a later agent should attack it from the inside of `MapViewCache::updateTile` rather than by changing image blit modes: three attempts that changed how images are loaded or cached were rejected on the board, and the two specific traps are recorded here, that `dimensions()` can be asked before an image resolves so a lazy cache must not be keyed on it, and that `ONLY_BODY_IGNORE_OVERLAY` is not a shadow-only variant of `WITH_SHADOW`. The one change never tried is making the per-tile redraw cheaper while leaving image setup alone, for instance caching each animated tile's composed output for the frames of its cycle, which trades DDR3 for CPU and needs its own measurement. Also still open: the map tiles drawn outside the viewport, the `sched_yield` in `blit_rect` and `engine_rect`, the intermittent start-up freeze, the driver's dead cursor-overlay code, and the audio FIFO draining during walks and battles.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---

## 30 COMMIT Unreleased 2026-12-07T13:40:33-07:00

#### Coming From:

Unreleased 7ad2411

#### Purpose:

Give the FPGA audio unit a selectable sample rate so 44.1 kHz is supported on average as well as the unit's own 48,828.125 Hz, and let the SDL driver advertise it so SDL stops resampling every audio sample.

#### Outcome:

44.1 kHz now runs in the fabric and the operator reports graphics and audio "all perfect" on the adventure map, with the hero moving about as well as before. The rate is a new register in `fpga/ae350_ddr3/i2s_out.sv` at offset `0x018`: bit 0 clear (the reset value) keeps the unit's own 48,828.125 Hz, an exact 1536 bus clocks a frame, and bit 0 set selects 44,100 Hz. No integer divisor of the bus clock reaches 44.1 kHz (75 MHz / 44,100 = 1700.68 bus clocks), so that rate comes from a 32-bit phase accumulator adding 2,525,441 per bus clock and taking its carry as the frame strobe; the rounding leaves 44,100.004 Hz, 4 mHz out, and each frame boundary lands within one bus clock of ideal. The accumulator and its select register restart when RATE is written, so the first frame at the new rate is whole. `audio_rate_48k` is now an output of the unit driven by that register instead of the constant `1'b1` `hdmi_silent.sv` passed, which needed a port on the wrapper, a port on `ae350_sys.sv`, and a two-flop synchroniser into the pixel domain in `tools/ddr3_write.py` beside the existing audio data path, because the register lives in the bus domain and the transmitter reads it in `pix_clk`; `top.v` is generated, so the generator was the file to edit (entry 21's lesson). On the firmware side `TV_AUDIO_RATE` joins the register block in `firmware/include/tinyvcmi.h` and `firmware/sdl/SDL_tinyvcmciaudio.c` honours the program's request: a program asking for exactly 44,100 Hz gets it and SDL does no conversion, anything else falls back to the unit's own rate and SDL converts as before, so behaviour for existing programs is unchanged. Simulation first, as required: `tools/sim_i2s_rate.sh` with `fpga/ae350_ddr3/tb_i2s_rate.sv` checks the reset rate is exactly 1536 bus clocks a frame, that `audio_rate_48k` follows the register, and that 200 frames at 44.1 kHz span 340,136 bus clocks against 340,136.05 expected, and it reports `RESULT: PASS`. The bitstream went through `tools/ae350_ddr3_sweep.sh` with the `nextpnr-tinyvcmi-arcs` build, since the reuse build cannot load `libpython3.11.so.1.0` after the move to the GIT disk (entry 21); ten seeds were placed in parallel and only three closed every clock, seed 2 at `bus_clk` 75.69 and `pclk` 103.26, seed 5 at 76.01 and 105.20, seed 10 at 76.19 and 102.41, all with `pix_clk` and `core.rx.clk` passing too. No seed had zero hold violations, which matches entry 21's finding that the pixel clock on general routing cannot reach it. Seed 10 was chosen because its five holds land on `vpix` and the TMDS serializer and none on an audio register, where seed 5's three include one on `aud_l` and seed 2's eleven include one in `audio_sample_word_buffer`, the shape TOOL-083 records as able to cost audio with a clean picture. `tools/ae350_clock_check.py` passes seed 10 with GB10 at all four bus-clock taps and no unmeasured pixel bridges, and `tools/ddr3_write.py --check` reports the generated sources current after regenerating them. Deployed as `/root/cores/console138k/tinyvcmi-rate.bin`, 4,786,250 bytes, `.bin` SHA-256 `d3aa6837...`, and the board trained it at error 0 with lanes locked 1111 over 421 trials; `vcmi-rate.elf` went on the card at 22,978,732 bytes and reached the menu in 96.8 s with no trap. Two independent measurements agree on the board. `TVAUF frames=` divided by each window's length gives 44,101 Hz median across 24 windows from window 2 onward, against 48,832 in window 1 before the driver wrote the register, which is the transition itself; `drops=0` in every window, so the unit never refused a write. And `SDL_ResampleAudio` falls from 6.0 to 6.4 per cent of all samples in entry 28's idle-map windows to 0.30 per cent, so SDL has stopped converting. The remaining limits are recorded rather than fixed: the I2S serializer's own clocks stay at 48,828.125 Hz whatever RATE says, because MCLK is made by the integer `MCLK_DIV` counter, so the pins keep their scaffolding role and would need a fractional MCLK divider before a DAC is wired; the accumulator's bus-clock granularity is fine for HDMI data islands, which buffer, and would not be fine for a DAC's MCLK; and the saving this buys on the CPU is about 6 per cent of the idle map's samples, not a change in the map's frame rate, which is why movement is unchanged. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 30 of the 100 entries the ring buffer allows.

#### Next Steps:

The natural next fabric step is the one the consultant ranked first and this cycle did not touch: the map and battle blitting operations the A25 still does itself, 8-bit indexed sprites through a palette (`Blit1to4Key` and `CSDL_Ext::blit8bppAlphaTo24bpp`, about 15 per cent of the idle map between them) and the copies `engine_rect` refuses, about 6 per cent. Phase A of that proposal keeps today's synchronous semantics and only widens `engine_rect`, which is the safe half; Phase B's descriptor ring is what reaches the 32x32 map tiles and needs a fence rule plus a per-program audit of direct pixel writes. Before either, the small item entry 28 listed is worth taking because it is in the shared runtime and costs nothing to accept: `now_ns()` in `firmware/rt/pthread.c` does two 64-bit divisions on every timed-wait poll, about 1 per cent of the A25 with `__udivdi3` and its kin at 5 per cent in this cycle's profile, and a deadline converted to cycles once at the start of the wait removes them. When the I2S path is wanted for a real DAC rather than HDMI, the accumulator here is the wrong tool: it needs a fractional `MCLK_DIV` so the serializer's word clock tracks the selected rate, and the granularity question above has to be answered for the DAC in use. The AI turn time remains the largest open problem and is untouched: see entry 29's plan, one `--onlyAI` run with hotspots to find out whether the minute per player is computation in Nullkiller2 or waiting. Also still open: the adventure map's animated-content redraw, whose measurement stands but whose three fixes were rejected in entry 29; the map tiles drawn outside the viewport; the `sched_yield` in `blit_rect` and `engine_rect`; the intermittent start-up freeze; and the driver's dead cursor-overlay code.

#### Files Modified:

- fpga/ae350_ddr3/i2s_out.sv
- fpga/ae350_ddr3/hdmi/hdmi_silent.sv
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/top.v
- fpga/ae350_ddr3/tb_i2s_rate.sv
- tools/ddr3_write.py
- tools/sim_i2s_rate.sh
- firmware/include/tinyvcmi.h
- firmware/sdl/SDL_tinyvcmciaudio.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 31 COMMIT Unreleased 2026-12-07T13:55:40-07:00

#### Coming From:

Unreleased 7edd7f2

#### Purpose:

Find the cause of the audio dropouts the operator heard every five to ten seconds after entry 30, which entry 30 recorded as pre-existing underruns rather than explaining.

#### Outcome:

The dropouts were caused by the profiled build used to measure them, not by the audio unit, and they do not occur in the shipping configuration. Entry 30's deployed test binary was built `PROFILE_HZ=250 PROFILE_HOTSPOTS=1`, and its own log contains the evidence: across `build/runs/up-20261207T133336/vcmi-rate.log` the FIFO starves about 240 ms in each 10 s window once the map is drawing, which at 13 presents a second is one gap every five to ten seconds, and window 24's `TVPH` shows `inmax=262`, a single present taking 262 ms against the FIFO's 186 ms reserve at 44,100 Hz. Entry 20 had already measured that build's own diagnostic cost, 344 ms of UART transmit every window with the hotspot table on, and entry 19 recorded that the kilohertz table walk evicts the D-cache the present copy depends on, so the dump both occupies the main thread and perturbs the work being timed. The confirmation is the shipping build: `vcmi-rate-noprof.elf`, built `PROFILE_HZ=0`, the same source and the same bitstream, deployed in `build/runs/up-20261207T134532/noprof.log`, reaching the menu in 95.8 s with no trap and no profiler output at all, and the operator reports hearing no underruns. Nothing in the fabric or the driver changed between the two runs, so the fix is the build configuration and not code: the dropouts were an artefact of the measurement. What this corrects is the weight of entry 30's caveat, which presented the underruns as a property of the system that happened to be inaudible; they were partly the instrument, and entry 25's starvation figures from `vcmi-profile` builds carry the same contamination to a lesser degree. What it does not establish is that the FIFO never runs dry in the shipping build: with the profiler off the counters are not printed, so there is no measurement either way, and the honest statement is that the operator hears no dropouts during normal play and that no profiled build can be trusted to say whether the unit starves. The mechanism remains worth knowing for the future: the audio thread refills only when the FIFO has room for a whole 1024-frame buffer, so it runs at roughly half of the 8,192-pair depth, which is 186 ms at 44,100 Hz, and any main-thread stall longer than that drains it. Two remedies are available and neither was applied: the driver could refill on a quarter buffer, which keeps the FIFO nearer full and roughly doubles the effective reserve with no fabric change, and the FIFO could be deepened, where `DEPTH_BITS` 14 gives 16,384 pairs and 372 ms for 64 KiB against BSRAM use of only 75 of 340 blocks. The core-syntax audit was run: `.ai/core.md` is unchanged at 7cbc45e0, the `.ai/` change is this entry, and the active log holds 31 of the 100 entries the ring buffer allows.

#### Next Steps:

Treat any audio-stutter measurement taken from a profiled build as suspect, and if the FIFO's behaviour under load has to be known, measure it from a build that prints counters without the hotspot table, since the table's UART dump and its cache eviction are what produced the dropouts here. If dropouts are ever heard during normal play, the first attempt should be the driver change rather than fabric: refilling when the FIFO has room for a quarter of a buffer instead of a whole one keeps it nearer full, costs a few more polls, and needs no re-place or seed sweep. Deepening `DEPTH_BITS` to 14 is the second step and is cheap in block RAM, but it costs a placement and has to clear TOOL-083 again, so it is not worth doing pre-emptively. The rest of the queue is unchanged from entry 30: the AI turn time, untouched and the largest open problem, with one `--onlyAI` run under the profiler as the way to find out whether the minute per computer player is computation in Nullkiller2 or waiting; then the blitter operations the A25 still performs itself, with the runtime's `now_ns()` divisions as the cheap item worth taking alongside. Also still open: the adventure map's animated-content redraw, measured but with three rejected fixes; the map tiles drawn outside the viewport; the `sched_yield` in `blit_rect` and `engine_rect`; the intermittent start-up freeze; and the driver's dead cursor-overlay code.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 32 COMMIT Unreleased 2026-12-07T15:04:00-07:00

#### Coming From:

Unreleased 83b43bc

#### Purpose:

Give the rectangle blitter operations for a one-byte-per-pixel source, so that SDL's palette blits, which the A25 performs a byte at a time, can be handed to the fabric.

#### Outcome:

`blit_stream` gained op 3 (opaque) and op 4 (keyed), which expand each group of eight source bytes into one 256-bit destination word through a 256-entry palette, with the expansion placed on the write side so the destination cursor, the edge masks and the key logic stayed the ones the 32-bit ops already used. A 256-bit write covers exactly eight destination pixels, so one group is one write. The read side anchors each row's source at `base = src - (dst & 7)` so that destination word j lines up with source bytes 8j onwards, and reads to the row's last needed byte rather than to the last group's start, because the bytes that spill past a word are still needed. The pop side must match that count exactly: a group slides the window when it ends in a new word, and on a row's last write it pops only when the spilled bytes fall inside the row, since otherwise the lanes they would reach are masked off and waiting for a word that was never read stalls the row while popping it would shift every later row by a word. Six defects were found and fixed by a new focused bench, `fpga/ae350_ddr3/tb_blit8.v`, which runs twenty-odd small rectangles in seconds against the full bench's minutes: the read span ignored the destination offset; the last group's spill was not popped; the spill decision needed the group's true offset from the row's word base, which a slide moves by -32 while the real offset only grows; that offset's word index was declared as an undeclared wire, which is one bit, so `b8_abs[16:5]` silently kept only `b8_abs[5]` and every long row hung one write short; and the full bench had been reporting that hang as wrong pixel data because its verdict block reused the wait loop's counter. `tb_blit_stream` reported 343 rectangles exact with 45,156 key pixels kept and `tb_blit8` 22 rectangles, both from simulation; nothing was built or deployed.

#### Next Steps:

Deploy nothing yet. Take the reviewed items in order: read the palette from the DDR3 by address instead of through a register, since a block RAM read wants eight ports and a register port costs 256 bus writes per palette change; take transparency from the palette entry's alpha rather than from the looked-up colour, because SDL's 1-to-4 key blit compares the source index and Heroes 3 palettes repeat colours; then pipeline the expansion, which simulation cannot show is needed but the pclk margin will.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/tb_blit_stream.v
- fpga/ae350_ddr3/tb_blit8.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 33 COMMIT Unreleased 2026-12-07T15:10:23-07:00

#### Coming From:

Unreleased fe3fac8

#### Purpose:

Move the palette out of a register the bus clock writes and key an 8-bit source on its palette entry's alpha, as the review of the expansion asked.

#### Outcome:

The palette no longer arrives through a register port: the descriptor names its first 256-bit word in the DDR3 and the engine reads the 1 KiB table itself before the first row, so no bus-domain value crosses into `pclk` and a palette change costs no register writes, with a reload bit for a changed table at the same address. Entries are 32-bit ARGB and a keyed 8-bit run leaves a lane alone when its entry's alpha is zero, replacing a comparison of the looked-up colour against the key, which was wrong because SDL's 1-to-4 key blit compares the source index and Heroes 3 palettes repeat colours, so a colour compare also drops entries that merely share the key's colour. The table is held in eight copies, one per destination lane, because one block RAM has one read port and a 256-bit write wants eight lookups; a load writes one entry a clock into all of them, 256 clocks, which is what keeps the copies identical. The benches build the table in their own memory and key on alpha, and their palette holds the key entry beside an opaque entry of the same colour so that a colour compare fails: reverting `alphamask` to a colour compare failed the new case. `tb_blit_stream` reported 343 rectangles exact with 44,224 key pixels kept and `tb_blit8` 23 rectangles; the key-pixel count fell from entry 32's 45,156 only because the reference stopped keying on colour. Nothing was built or deployed.

#### Next Steps:

Pipeline the expansion before building on it. In one clock the write data now passes a 32:1 byte selector, eight palette lookups and eight alpha compares into the request register, which entry 87's precedent says will not close at `pclk`, and the lookup was still combinational. Also wire the descriptor's palette address and ops 3 and 4 through `exts_video`, which still refuse any blit whose destination and source sit at different pixels within their 32-byte words and which carry the source stride in pixels rather than bytes.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/tb_blit_stream.v
- fpga/ae350_ddr3/tb_blit8.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 34 COMMIT Unreleased 2026-12-07T15:13:27-07:00

#### Coming From:

Unreleased 2d63e00

#### Purpose:

Split the palette expansion into pipelined stages so that `pclk` has a chance of closing, and measure whether it does by placing and routing ten seeds.

#### Outcome:

The palette's read was registered, which is also what makes it a block RAM rather than distributed logic, and the expansion was split in two: stage 1 holds a group's eight indices and the row's bookkeeping for it, the palette's output registers are stage 2, and the offer builds the word and mask from stage 2, with one group in flight at a time so the window behind it cannot move until its write has been taken. The 32-bit and fill paths still go straight from the head, and page copy and page fill kept 1.20 and 2.00 pixels a clock. Both benches passed: `tb_blit_stream` 343 rectangles exact with 44,224 key pixels kept and `tb_blit8` 23 rectangles. The ten-seed place and route then refused the premise: all ten seeds failed `pclk` between 74 and 85 MHz against a 100 MHz requirement, where the committed image before this work measured 102.41 MHz on seed 10, so the pipeline had not bought timing and had cost 3,630 LUT4, 1,121 DFF and 8 BSRAM by comparison with `build/ae350/rate/s10`. The critical-path report named the cause on seed 9, where the block RAM's output reached the arbiter's write-mask flop through the alpha compares and the row masks in 12.62 ns, 5.60 ns of it routing from the scattered palette blocks. Nothing was deployed.

#### Next Steps:

Register the looked-up colour and its mask in their own stage beside the palette, which ends that path one LUT past the block RAM, and re-sweep. The eight-copy palette is intact and correctly inferred as block RAM; the question this cycle opened is whether eight copies are affordable at all, since the DDR3 port already takes four to seven clocks a word and a single copy read eight times over eight clocks would cost 8-bit throughput the port never delivered.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 35 COMMIT Unreleased 2026-12-07T16:22:26-07:00

#### Coming From:

Unreleased f7f4365

#### Purpose:

Take the two measured walls out of the blitter's `pclk` path, after ten seeds showed it failing at 74 to 85 MHz.

#### Outcome:

The looked-up colour and its mask were registered in their own stage beside the palette, so the path from block RAM to the arbiter's flops ends one LUT past the RAM instead of running through the alpha compares and the row masks. The next critical path, at 12.84 ns, was a 17-bit incrementer that walked the group's byte offset along each row to answer whether the row's last group spilled usefully past its source word; that answer depends only on the row's geometry, so it is now worked out once when the row starts and held in a flop, which removed the carry chain and the register the bench had already caught being one bit wide. The eight-byte group selection also stopped shifting the whole 512-bit window by six bits: a group lies in one of four 16-byte pairs chosen by two bits and the rest is a three-bit rotate, taking the module from 70,659 to 69,363 MUX cells. Both benches passed, `tb_blit_stream` 343 rectangles exact with 44,224 key pixels kept and `tb_blit8` 23 rectangles. Ten seeds then measured `pclk` at 83.28, 89.60, 83.82, 90.25, 84.14, 83.75, 84.81, 82.07, 83.06 and 81.01 MHz, a real gain on entry 34's 74 to 85 but still short of 100, and the critical path had moved again to the palette's block RAM output feeding the arbiter's write-mask flop because the 32-bit word `w_data` still named the palette although an 8-bit write takes the registered word. Nothing was deployed.

#### Next Steps:

Remove the palette from `w_data`, which is the fill and head word and which `keymask` reads, so the block RAM stops driving the key compares combinationally into the arbiter; then simplify the row-start spill test, which no longer needs a shift, an add and a 17-bit compare because the row's last group always holds its last needed byte, leaving a comparison of two word indexes. Re-sweep after both.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 36 COMMIT Unreleased 2026-12-07T17:36:47-07:00

#### Coming From:

Unreleased f20bf2f

#### Purpose:

Remove the last two known contributors to the blitter's `pclk` path and find out whether ten seeds then meet 100 MHz.

#### Outcome:

`w_data` became only the fill and head word, so the palette's block RAM no longer drove the key compares into the arbiter's write mask combinationally, and the row-start spill test became a comparison of the last needed byte's word index against the last group's, since the row's last group always holds its last needed byte. Both benches passed, `tb_blit_stream` 343 rectangles exact with 44,224 key pixels kept and `tb_blit8` 23 rectangles. The ten-seed sweep was stopped after seven seeds finished, which reported `pclk` 85.38, 96.48, 94.21, 94.83, 93.93, 92.03 and 97.25 MHz, the best still 2.75 MHz short of 100, so the simplification did not move `pclk` the way the two previous ones did. The critical path has left the blitter: on the best seed it is `vfetch.v_valid` to the video fetch and, on `bus_clk`, `soc.sound.rate_acc`'s phase accumulator, both pre-existing. The remaining delta to the baseline is occupancy rather than depth, 50,328 LUT4 and 83 BSRAM against `rate/s10`'s 48,162 and 75, so a 2.4 MHz-short `pclk` and a 0.7 MHz-short `bus_clk` are now placement effects on a design that had little margin before this work. No seed passed both clocks together: the seeds with the highest `pclk` had the lowest `bus_clk`. The operator chose to accept the shortfall and test on the board rather than shrink the palette, knowing that a missed clock is an intermittent-failure risk and not a margin problem.

#### Next Steps:

Deploy one seed and find out whether the shortfall shows. `pipe5/s6` is the candidate, `pclk` 94.83 and `bus_clk` 73.92 against requirements of 100 and 75.01, because the seeds with higher `pclk` gave up more of `bus_clk`, which is the clock the AE350 and the DDR3 controller run on. Record that ops 3 and 4 remain unreachable from a program until `exts_video` carries the palette address and stops refusing 8-bit blits, so a board run exercises the 32-bit path only.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 37 COMMIT Unreleased 2026-12-07T18:22:54-07:00

#### Coming From:

Unreleased 8403a7e

#### Purpose:

Find out on the board whether the blitter's `pclk` shortfall produces a visible or functional failure, the operator having accepted the risk instead of shrinking the palette.

#### Outcome:

Seed 6 of the `pipe5` sweep was deployed, `pclk` 94.83 MHz and `bus_clk` 73.92 against requirements of 100 and 75.01, built from `8403a7e` as `build/ae350/pipe5/s6/ctrl.bin`, 4,897,354 bytes, SHA-256 `23e7aff7c53d953bd92d019f0a738f00a876d5f813ee46fc06580facb4cf2340`, placed on the card as `/root/cores/console138k/tinyvcmi-blit.bin` beside the untouched `tinyvcmi.bin` and `tinyvcmi-rate.bin`. The DDR3 trained with error 0, lanes locked 1111 over 422 trials and no lane errors, hand-over succeeded, and UART1 moved to 5 Mbaud; `vcmi-rate-noprof.elf` then reached the main menu and the operator reported that it works. That is the first hardware evidence for the entries 32 to 36 chain and it says the shortfall did not break boot, training, hand-over or the menu, which are the stages a badly placed design usually fails first. It does not say the new datapath works: ops 3 and 4 are still unreachable from a program because `exts_video` does not carry the palette address and still refuses any blit whose destination and source sit at different pixels within their 32-byte words, so the run exercised the 32-bit path on a slower fabric and the 8-bit expansion has only simulation behind it. Nor does a short clean run settle timing: a path that misses its clock fails intermittently, and the honest reading is that the operator saw no failure during a menu-and-brief-play test of a design that does not meet its constraint. The image is 111,104 bytes larger than `tinyvcmi-rate.bin`, and `tools/tang_console.py` needed `--port /dev/ttyACM1` because the board enumerated there while another CDC device held ACM0.

#### Next Steps:

Wire the 8-bit ops into `exts_video` before the next board run, since without it the palette path cannot be exercised at all: latch the full 30-bit source address rather than `hwdata[29:2]`, carry the source stride in bytes for those ops, and skip the equal-lane and equal-stride-low-bits refusals for them. Then measure the 8-bit ops on the Fort screen and time the crossover against the A25 rather than assuming `SBLIT_MIN_PX` 4096, which was set for 32-bit copies. The `pclk` and `bus_clk` shortfalls remain open and are the reason to shrink the palette to one copy, which costs 8-bit throughput the DDR3 port never delivered; that is the cheapest route to closing both clocks and should be done before Phase B batching.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 38 COMMIT Unreleased 2026-12-07T19:03:53-07:00

#### Coming From:

Unreleased 5e47778

#### Purpose:

Shorten the four paths the consultant's endpoint list named, in one pass, instead of the one-reported-path-per-sweep cycle of entries 34 to 36.

#### Outcome:

The useful change was the instrument: `tools/ddr3_sta.py` lists every failing endpoint rather than nextpnr's single worst path per clock, and on seed 6 it found 89 failures where the per-clock report had shown one. It also disproved the premise that the palette's eight copies were the problem, since no failing path ran through them. Four changes went in. `bus_clk`: the audio frame strobe came forward out of the 44.1 kHz accumulator's carry into `frame_start`, `pop`, the level add and the `LEVEL` read-back multiplexer, about 13.5 ns against 13.33 and the worst `bus_clk` path in nine of ten seeds, so the strobe is now a register fed by that carry and every boundary moves one bus clock later, leaving the rate unchanged; `tb_i2s_rate` measures 340,137 bus clocks for 200 frames where it expects 340,136, which is exactly that clock and inside the bench's per-frame bound. `pclk`, video fetch: the Gray-to-binary conversion and the subtraction sat between the pointer's synchroniser and `v_valid`, so the binary pointer is registered beside it, which only makes the FIFO look fuller and so asks for no more reads, and `take` stopped entering two carry chains by computing both outcomes from registers and selecting at the end. `pclk`, blitter: `b8_off + 8 >= 32` became `b8_off >= 24`, two bits ANDed, because that adder's carry reached the clock enable of all 256 `hd` flops; and the key compares read the head register rather than the fill multiplexer's output, the same function since a fill is never keyed, which took a 256-bit mux off the front of them. Benches: `tb_blit8` 23 rectangles, `tb_blit_stream` 343 exact with 44,224 key pixels, `tb_i2s_rate` PASS, `tb_video` PASS on every pixel of every frame in 32-bit and 8-bit modes. Two seeds then measured `pclk` 98.13 and `bus_clk` 78.92 with seed 7 clearing `bus_clk` for the first time, which was too mixed to call. The STA list also exposed a family the per-clock reports never printed, 15 endpoints in `arb.b_addr` failing by 1.0 to 1.9 ns, which is the blitter's `d_addr` flop feeding the arbiter's own capture flop, a register-to-register hop whose 68 percent routing makes it a placement problem rather than a logic one.

#### Next Steps:

Run a full fourteen-seed sweep, since two seeds with six megahertz of spread between them cannot settle the result, and report the outcome.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/i2s_out.sv
- fpga/ae350_ddr3/video_ddr3.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 39 COMMIT Unreleased 2026-12-07T19:51:49-07:00

#### Coming From:

Unreleased 4576041

#### Purpose:

Measure entry 38's four changes over fourteen seeds and decide whether `pclk` is worth more effort before wiring the 8-bit operations into `exts_video`.

#### Outcome:

`bus_clk` is fixed: eleven of fourteen seeds pass at 76.15 to 80.64 megahertz, where before entry 38 it failed in nine of ten, so the audio accumulator's carry was the cause and registering it settled the clock. `pclk` fails on all fourteen, from 81.00 to 99.43, with the best seed 0.57 megahertz short. The endpoint list explains the shape and it is not the palette: nine of fourteen seeds fail in `glue`, the pre-existing DDR3 controller and BIST, on a seven-level chain from `b_state` through `drdy`-style enable logic into the BIST address register's clock enable, 10.06 ns against 10.00 on the best seed with 5.06 of logic and 4.99 of routing; two fail in `arb.v_slot` and three in the blitter's own `w_at_last`, `wtake_q` and `b8_off`. Only three of fourteen failing paths are the blitter's. The consultant's placement step was then attempted and found blocked by a constraint the logs could not show: BSRAM sites exist only on rows 9, 27, 45 and 63, and row 63's all sit at x145 to x163 inside the pixel region, so every block RAM the blitter's palette needs is inside the y0 to y50 band that holds the pclk datapath already at 2.4 to 2.6 cells a site, and there is no free region below to move the blitter into. The STA list had already shown no failing path through the palette, so the eight copies are not the lever for these paths either. The operator therefore chose to stop at the constraint miss rather than pipeline the BIST's request port, and to spend the next cycle wiring ops 3 and 4 into `exts_video`, which is what makes the 8-bit path reachable from a program for the first time. No board run was made this cycle. The deployed image remains seed 6 of `build/ae350/pipe5` from entry 37 and is unaffected, since this cycle changed `i2s_out` and `video_ddr3` as well as the blitter and no image carrying them has been built or deployed.

#### Next Steps:

Wire ops 3 and 4 into `exts_video`: latch the full 30-bit source address rather than `hwdata[29:2]`, carry the source stride in bytes for those ops, add the palette address register, and skip the equal-lane and equal-stride-low-bits refusals for them. Then build and deploy one seed and measure the 8-bit path on the Fort screen. `pclk` at 99.43 against 100 stays open and is a known constraint miss; the cheapest untried levers are pipelining the BIST request port, which owns nine of the fourteen failing paths, or accepting placer luck over more seeds, and neither should be attempted until the 8-bit operations have been exercised, since they are the reason the blitter was built.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 40 COMMIT Unreleased 2026-12-07T20:31:33-07:00

#### Coming From:

Unreleased b93361e

#### Purpose:

Wire ops 3 and 4 into `exts_video` so the blitter's palette path becomes reachable from a program for the first time.

#### Outcome:

The descriptor now carries what an 8-bit blit needs and stops refusing it. `exts_video`'s source address is 30 bits and the register takes `hwdata[29:0]` for ops 3 and 4, pixel addresses of `hwdata[29:2]` for the rest, because an 8-bit source is a byte address that can sit anywhere in the 1 GiB while a destination stays a pixel address capped by the DDR3's own size. The source stride is 16 bits and carries a byte count for the 8-bit ops, pixels for the others, since an 8-bit pitch is not a multiple of four and dropping its low two bits would move every row. `sz_bad` no longer applies the equal-lane or equal-stride-low-bits rules to ops 3 and 4, which would otherwise refuse every one of them, and `BLIT_PAL` at 0x40 names the palette's first 256-bit word with a reload bit. `blit_stream` widened the same way: its address registers are 30 bits, the 32-bit ops still index words at bit 3 as before, and the 8-bit ops at bit 5 over the full byte address. `tb_blit8` gained the test that proves the width, three rectangles with the source above 256 MiB, at 512 MiB and near the top of the DDR3, and a check that the last source word the engine actually read is the one the row needs; reverting the word address to 28 bits fails all three, reading word 13 where 8,388,621 was due. That test also needed the bench's model memory enlarged to 2^16 words, because with 2^14 a high destination and a high source alias to the same word and the blit's own writes destroyed what it was reading. `top.v` is generated by `tools/ddr3_write.py`, so the wiring went into the template and the regenerated file matches it. Benches: `tb_blit8` 26 rectangles, `tb_blit_stream` 343 exact with 44,224 key pixels, `tb_i2s_rate` PASS, `tb_video` PASS on every pixel of every frame. One seed of the new design placed and routed and measured `pclk` 99.47 and `bus_clk` 78.33, so the wiring cost nothing measurable against entry 39's 99.43. `tb_blit_arb` does not compile, at `HEAD` as well as now, on an `AW` parameter it cannot bind; it is a pre-existing broken bench and no part of this cycle. Nothing was deployed.

#### Next Steps:

Build and deploy the wired design, then exercise ops 3 and 4 from a program: the Fort screen's creature sprites are the first target, and the driver still needs `blit8bppAlphaTo24bpp` routed to the engine, which is the VCMI-side patch and a palette-alpha blend op rather than this cycle's work. `pclk` remains a known constraint miss at 99.47 against 100.

#### Files Modified:

- firmware/include/tinyvcmi.h
- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/tb_blit8.v
- fpga/ae350_ddr3/tb_blit_stream.v
- fpga/ae350_ddr3/tb_blit_arb.v
- fpga/ae350_ddr3/top.v
- tools/ddr3_write.py

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 41 COMMIT Unreleased 2026-12-07T21:30:12-07:00

#### Coming From:

Unreleased 011dfb1

#### Purpose:

Find why entry 40's image had no sound while its picture was perfect, and make the acceptance gate able to refuse such an image.

#### Outcome:

A bisect over images that already existed put the silence in entry 40 and nowhere earlier: `rate/s10`, the entry 31 image, was audible; `f14/s13`, entries 38 and 39, was audible; `w30/s13`, entry 40, was silent, and all three at seed 13 so the seed was held constant. The cause is not entry 40's logic. nextpnr reports a -0.34 ns hold on `aud_clk`'s flop with `pix_clk` reaching that flop 1.18 ns after `aud_toggle_seen`'s in the same tile, and `aud_clk`'s data input is a LUT compare of `aud_toggle_sync[1]` against `aud_toggle_seen`, which flips at that same edge, so `aud_clk` captured the flipped compare on every frame and never rose. With no `clk_audio` pulse the transmitter sent no audio sample packet and its clock regeneration counter never wrapped, while every pixel still decoded; the FIFO in the bus domain kept draining at the right rate, which is why `FRAMES`, `UNDER=0`, `DROPS=0`, the level and the SDL callbacks all looked perfect and misled this cycle for a long time. TOOL-083's rule that a hold count predicts nothing is true, and entry 30 named the shape that does matter: holds on the flops that generate `clk_audio` or on the 4B/10B coding used only during the data islands. Sorted by register rather than counted, `f14/s13` has no audio-chain hold and `w30/s13` has the fatal one on `aud_clk` plus four on `tmds_gen[1].terc4_coding`. `tools/ae350_clock_check.py` now fails a seed whose hold endpoint is on the audio chain or the data islands, and also fails one whose blitter ports were silently resized by Yosys; both were validated against the three images, catching `w30/s13` and passing the two audible ones. The second check would have caught entry 40's own leak: `ae350_sys.sv` still declared `blit_src` as 28 bits and `blit_sstride` as 14, so the 30-bit source address was truncated back to a 256 MiB window one module after entry 40 widened it, the palette pair did not pass through at all, and Yosys warned four times while the build continued; `tb_blit8` and `tb_blit_stream` instantiate `blit_stream` alone and could not see it. `ae350_sys` and the `top.v` generator now carry 30 and 16 bits and the palette pair, and `tb_i2s_rate` stopped watching only the frame strobe: it fills the FIFO at 44.1 kHz, enables, and checks the level falls and `frame` is non-zero, because a unit playing pure silence passed the old test and does pass the new one. Then two seeds of the RTL were built and their hold reports read before any board run, as the review suggested: seed 3 reached `pclk` 100.54 with `bus_clk` 73.67 and a hold on `aud_r`'s reset, and seed 7 passed every clock, `pclk` 104.17, `bus_clk` 75.49, `pix_clk` 85.44 and `core.rx.clk` 62.12, with its audio holds on data bits rather than the pulse generators. Seed 7 was deployed as `/root/cores/console138k/tv-s7.bin`, 4,865,610 bytes, SHA-256 `f1d0635c...`, trained at error 0 with lanes locked 1111 over 422 trials, and the operator heard the tones, which confirms both that the acceptance gate belongs before any load and that a data-bit hold degrades a sample where a pulse-generator hold removes the audio entirely. That image is a test artifact and not shippable, because it predates the `ae350_sys` port fix.

#### Next Steps:

Build one image carrying the `ae350_sys` port fix and deploy it as the release candidate, reusing seed 7's placement if the placed design still closes every clock, since that is the first placement in this work to pass `pclk`. Then wire the SDL driver to the 8-bit ops and measure the crossover, which is what the blitter was built for. Beyond that the audio handoff stays fragile: the review's DFFN proposal needs care, because a falling-edge `aud_toggle_seen` would leave the compare equal by the next rising edge and never pulse either, so the durable answers are this gate and getting `pix_clk` onto a global clock, which TOOL-075 says needs `PLL_L[0]` or `PLL_R[0]` and is a separate investigation.

#### Files Modified:

- firmware/apps/audio_test/Makefile
- firmware/apps/audio_test/main.c
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/tb_i2s_rate.sv
- fpga/ae350_ddr3/top.v
- tools/ae350_clock_check.py
- tools/ddr3_write.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 42 COMMIT Unreleased 2026-12-07T22:23:07-07:00

#### Coming From:

Unreleased c4d95c0

#### Purpose:

Build twelve seeds of the RTL carrying the `ae350_sys` port fix and the entry 41 gate, and accept the first image that closes every clock and passes the gate.

#### Outcome:

Twelve seeds were placed from scratch in `build/ae350/rc12`, not reusing an earlier placement, because the question was whether the RTL is healthy or whether the earlier seed was one lucky draw. Exactly one seed was acceptable. Seed 1 closed every clock: `pclk` 100.89 against 100, `bus_clk` 78.73 against 75.01, `pix_clk` 98.08 against 74.25 and `core.rx.clk` 63.25 against 50. Of the other eleven, seven failed `pclk` at 86.53 to 97.30 and four failed on audio-chain holds, which makes the earlier 104.17 a lucky placement rather than a property of the RTL. All twelve reported no blitter port resizes, which confirms the `ae350_sys` fix of entry 41 reached a real build. The gate itself was found to be half-implemented before this sweep was judged: it read only the routed shape and passed seeds whose `pclk` was 95.14 against 100, where TOOL-083's acceptance is every clock closing and then a board gate, so it now reads each clock's post-route maximum and fails one below its period, and it also counts `packet_assembler` holds because that block builds the data islands themselves. Re-checked against the three images whose behaviour is known: `rate/s10` still passes, `w30/s13` still fails on `aud_clk`, and `f14/s13` now fails on `pclk` 99.43, which is correct since it was audible but never met the standard. Seed 1 itself carries two -0.01 ns holds on `hdmi.transmitter.true_hdmi_output.packet_assembler.counter`, so the gate refuses it as written; the operator's evidence is what accepted it. It was deployed as `/root/cores/console138k/tinyvcmi-rc1.bin`, 4,817,994 bytes, SHA-256 `ab73a921...`, trained at error 0 with lanes locked 1111 over 422 trials and handed over, and `vcmi-rate-noprof.elf` then played with the operator reporting that it looks and sounds good. That is the first image in this work to meet every clock and play correctly, and the first carrying the corrected 30-bit blit source addresses. What it does not establish is that the `packet_assembler` holds are harmless: one short play through music and battle is evidence, not proof, and the gate's rule remains the right default.

#### Next Steps:

Wire the blitter's 8-bit ops to the program, which is the Proposal A in `response.md` and the thing the blitter was built for: hook SDL's `Blit1to4` and `Blit1to4Key` to ops 3 and 4, add the palette-alpha blend op with a destination read, patch `blit8bppAlphaTo24bpp` to reach the driver, and replace `SBLIT_MIN_PX` 4096 with per-op thresholds measured on the board. Until that lands no program issues ops 3 or 4 and the drawing stays on the A25. Proposal B, getting `pix_clk` onto a global clock, stays open and is the durable answer to the hold class; both globally-capable PLL sites are occupied by the DDR3 PHY and the AE350, so its first step is answering TOOL-075's open chipdb question rather than moving a PLL.

#### Files Modified:

- tools/ae350_clock_check.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 43 COMMIT Unreleased 2026-12-07T23:36:51-07:00

#### Coming From:

Unreleased 8221741

#### Purpose:

Give the blitter's 8-bit ops their first caller, so SDL's palette blits stop running per pixel on the A25, and find out whether that moves the frame rate.

#### Outcome:

SDL's `Blit1to4` and `Blit1to4Key` now hand their rectangles to the engine's ops 3 and 4, which had never been issued by any program: entry 32 built them, entry 40 made them reachable, and this is the first caller. The driver copies SDL's 256-entry destination-format table into an aligned DDR3 buffer and names it with `BLIT_PAL`, forcing every alpha to 255 and clearing the key entry's, because the engine keys on alpha 0 and SDL's 1-to-4 key blit compares the source index rather than the looked-up colour. Verified before the board: the patch applies cleanly, is idempotent under a rebuild, builds in both the soft-float and FPU SDL trees, and the linked `vcmi.elf` contains `SDL_TinyVCMIEnginePal8` with exactly two call sites, disassembled and confirmed inside `<Blit1to4>` and `<Blit1to4Key>`. Two defects then showed on the board and were fixed. The menu's buttons drew as rainbow garbage on green rectangles because the driver pre-shifted the table address by five while `exts_video` takes the byte address and extracts `hwdata[29:5]` itself, so the register shifted twice and the engine read a palette from unrelated memory. Corrected, the buttons drew with the right artwork but uniformly faded brown, five different images all in one set of colours, because `blit_pal_reload` was cleared on the `SIZE` write that starts a blit while the engine samples it at `go` a couple of pclk later when the request toggle crosses; with one fixed table address and `pl_have` already set, the engine reused the first palette it ever loaded. The bit is now cleared on the ack, when the descriptor stops being held. On the board the operator reported the adventure map a little faster at best, audio unchanged, which is consistent with `SBLIT_MIN_PX` still being 4096: a 64x64 blit sits exactly at that threshold and anything smaller is refused before the engine sees it. The reload-bit fix then cost a full twelve-seed sweep, since `nextpnr-reuse` fails to load `libpython3.11.so.1.0` (entry 30's fault, unchanged) and no placement could be reused, and **all twelve seeds failed the gate**: eight on audio-chain holds of -0.01 ns, two on `bus_clk` below 75.01 and two on `pclk` below 100, with `pclk` ranging 90.78 to 99.83 against entry 42's accepted 100.89. So the palette fix is correct and committed but unreachable: no image carries it that may be deployed, and the four-line change moved placement enough to lose the one seed of twelve that had passed.

#### Next Steps:

Read `response.md` first; it carries Proposal A and Proposal B in full plus the measurements below. The immediate blocker is placement, not logic: twelve of twelve seeds fail, so any further RTL change is unshippable until either a seed passes or the clock itself is fixed. The two measured facts for that: `pix_clk` reaches no global clock at all (2,520 routing pips, 0 spine, 0 global taps, against `bus_clk`'s 66 spine and 563 global taps), and both globally-capable PLL sites are occupied by `ddr_pll` at PLL_L[0] (X1Y27) and `cpu_pll` at PLL_R[0] (X177Y27), so moving the HDMI PLL is not available. Proposal B's first step is therefore the chipdb inspection of which PLL sites have a global CLKOUT0 path, which needs no build. If a seed passes first, deploy it and measure whether the palette path actually improves battle drawing before any further work; the counters `tv_video_pal8_calls` and `tv_video_sblit_small_px` distinguish "the engine drew it" from "the threshold refused it". Proposal A's remaining items are unchanged: the palette-alpha blend op for `blit8bppAlphaTo24bpp`, the VCMI-side patch routing it, and measured per-op thresholds in place of `SBLIT_MIN_PX`.

#### Files Modified:

- fpga/ae350_ddr3/exts_video.sv
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-enginepal8.patch
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 44 COMMIT Unreleased 2026-12-13T09:16:23-07:00

#### Coming From:

Unreleased 49c99d2

#### Purpose:

Record and verify the unlogged review of 2026-12-08 and the newly public open-flow GW2A DDR3 design, so the reference library is current before any further RTL work.

#### Outcome:

A review session on 2026-12-08 left its findings in an uncommitted report outside the repository and found entry 43's `response.md`, with Proposals A and B, emptied; its proposals survive only as that report's summary and as entry 43's Next Steps. Two of its findings were re-measured here before being recorded. The reuse fault of entries 30 to 43 was a RUNPATH in the `nextpnr-reuse` binary still naming the pre-move `/home/vash/oss-cad-suite/lib`, which the review repaired with `patchelf` to `$ORIGIN/../oss-cad-suite/lib`; `ldd` resolves it now, and recomputing the review's reuse of `rc12` seed 1 onto entry 43's netlist gave 0.7975 coverage, while its seed 21 in `build/ae350/reuse_smoke2` reached `pclk` 66.06 and `bus_clk` 68.44 MHz with two `terc4_coding` holds, so reuse remains for unchanged netlists only (TOOL-082). The review proposed exporting `LD_LIBRARY_PATH` from `tools/openflow_env.sh`, which was not done because the suite's `lib/` carries its own `libc.so.6`, `libssl` and `libstdc++` and would load them into every program the shell runs; the script now refuses a nextpnr with an unresolved library and prints the `patchelf` repair, checked both ways on the repaired binary and on a copy with the stale runpath, and `tools/nextpnr_reuse.patch`'s preamble names the step. The review's second finding, that `PLL_R[3]` carries the same plane pip as `PLL_R[0]` and that row 27 against row 81 decides the global route, was tested with the new `tools/pll_global_probe.sh`, one PLL per site clocking 600 registers through the sweep's own Yosys, nextpnr and chipdb: only `PLL_L[0]` and `PLL_R[0]` route globally of all twelve sites, rows 45 and 63 fail as row 81 does, and a second PLL at `PLL_R[0]` changes nothing, so neither the row nor contention is the cause. The Apicula fork's node table joins `TLPLL0CLK0` and `TRPLL0CLK0` to the centre mux only from `(27,1)` and `(27,177)`, because `_gw5a_pll_clk_wires` in `apycula/chipdb.py` holds only vendor-measured links, and the centre mux carries `BLPLL0CLK0` and `BRPLL0CLK0` with spine pips and no driver; TOOL-075 is rewritten with that cause and TOOL-083's reason follows it. Separately, Juste-Leo2's SpinalHDL DDR3 controller for the GW2A Tang Primer 20K, which DDR3-005 listed as needing the Gowin IDE, has run in the open flow since 2026-12-06 at 607.5 MT/s on an x16 device; DDR3-005 now records it as the second known open-flow Gowin DDR3 on the hard primitives, after this project's DDR3-800 of 2026-11-24, and as a reference for ideas only, since its source is SpinalHDL and its Apicula work is GW2A. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, found `.ai/core.md` unchanged, checked this entry's header, numbering, six sections, single-sentence Purpose, prose and Status values, and parsed every YAML block of `.ai/core-reference.md` with 128 unique record IDs. Nothing was built for the board and nothing was deployed; the board still holds entry 42's `tinyvcmi-rc1.bin`.

#### Next Steps:

The approved order continues with a measurement of the DDR3 controller's native-port throughput from a fabric master, in simulation first, to find whether entry 96's 23.5 ms page copy, about 314 MB/s against 3.2 GB/s raw, is bounded by the controller, the arbiter or the blitter. After that comes the `glue` and BIST enable-chain pipeline that entry 39 named for nine of fourteen `pclk` failures, since all twelve seeds of entry 43 miss `pclk`, verified in simulation and then swept over 16 fresh seeds through the gate; if a seed passes, deploy it and read `tv_video_pal8_calls` and `tv_video_sblit_small_px` against `SBLIT_MIN_PX`. The pixel clock's global route is now a cheap, board-free question: one Gowin IDE compile with a PLL at `PLL_R[3]` driving a global clock names the centre-mux wire, an entry in `_gw5a_pll_clk_wires` and a chipdb rebuild add it, and `tools/pll_global_probe.sh PLL_R[3]` shows whether the open router takes it; it addresses the hold class, not `pclk`.

#### Files Modified:

- tools/nextpnr_reuse.patch
- tools/openflow_env.sh
- tools/pll_global_probe.sh

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 45 COMMIT Unreleased 2026-12-13T10:18:03-07:00

#### Coming From:

Unreleased 841a517

#### Purpose:

Measure in simulation where the blitter's page copy loses its time against the DDR3, before any further RTL work.

#### Outcome:

The page copy is bound by a bank conflict between the two video pages. `tools/sim_ddr3_ctrl.sh` gained a `TB_BLIT` run in `fpga/ddr3_ctrl/tb_ctrl.v`: `blit_stream` at the board's DEPTH 8 on `ddr3_arb`'s blitter port, through the real `ctrl_glue`, `ddr3_ctl` and `dfi_phy` into the bench's DDR3-800 model, whose array `MODEL_ROWS_LOG2` widens to 256 rows a bank (the default stays at four, so every other run is unchanged); the model now counts ACTIVATEs and PRECHARGEs, and each copy checks every destination word. With the pages 4 MiB apart as `SDL_tinyvcmivideo.c` places them, which is exactly 128 rows on in the same bank under `ddr3_ctl`'s `{row, bank, column}` map, a 1280x720 copy took 23.55 ms at 10.22 PCLK and 0.96 ACTIVATEs a request, reproducing entry 96's 23.5 ms on the board, and the 800x600 window VCMI uses now took 12.10 ms; with page 1 one bank further on, 4 MiB + 4 KiB, the page took 12.73 ms at 5.53 PCLK and 0.07 ACTIVATEs a request and the window 6.83 ms, because `blit_stream` alternates one read and one write and `ddr3_ctl` keeps one row open a bank, so shared banks cost a row per request and the remainder is the bus turning at every request, `T_WTR` and `T_RTW` of 4 PCLK each. VIDEO-006 records it. On the way, `blit_stream.v` and `tb_blit8.v` would not compile under the toolchain's Icarus 14, which refuses a signal used before its declaration; entry 36 had put the 8-bit row geometry above the write side's registers it reads, and the bench's address capture below the task that uses it. Both declarations were moved, with no logic change: the two versions' netlists after `proc`, `opt` and `wreduce` are line for line identical once source locations are stripped, and only ABC's mapping differs by three cells. A full formal equivalence run did not finish within 15 minutes on the palette RAM and is not claimed. `tools/sim_ddr3_ctrl.sh` passes whole with every mutant failing, and `tools/sim_ae350_ddr3.sh`'s benches all pass with every mutant failing, the last seven run in parallel, including `tb_blit_stream` at 343 rectangles, `tb_blit_arb`, and `tb_blit8`'s 26 rectangles, which the script does not run. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections, single-sentence Purpose, prose and Status values conforming, and every YAML block of `.ai/core-reference.md` parsing with 129 unique record IDs. Nothing was built for the board and nothing was deployed.

#### Next Steps:

Move page 1 to `TV_VIDEO_BASE + 4 MiB + 4 KiB` in `SDL_tinyvcmivideo.c`, rebuild VCMI, and run it on the current `tinyvcmi-rc1.bin`, which needs no FPGA build, then read the copy's time on the board against the simulated 6.83 ms for the window, with the video and the CPU's traffic beside it. Beyond that, `blit_stream` issuing reads and writes in runs of DEPTH rather than alternating would turn the bus once a run and approach `ddr3_arb`'s 2 PCLK a request; it is an RTL change and waits for the `glue` and BIST `pclk` pipeline of entry 39, which all twelve seeds of entry 43 need, and then a 16-seed sweep through the gate.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/tb_blit8.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/sim_ddr3_ctrl.sh

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 46 COMMIT Unreleased 2026-12-13T11:18:25-07:00

#### Coming From:

Unreleased 8ec79b4

#### Purpose:

Move page 1 one bank further on, measure the page copy on the board, and run VCMI with it on `tinyvcmi-rc1.bin`.

#### Outcome:

Page 1 now sits at `TV_VIDEO_BASE + 4 MiB + 4 KiB` in `SDL_tinyvcmivideo.c`, and on the board it halves a page-to-page copy, but VCMI's frames do not take that path. `firmware/apps/blit_test` gained a layout case that copies into both placements, best of five with the raster on and every pixel compared: the 1280x720 page took 26.66 ms at 4 MiB and 15.42 ms at 4 MiB + 4 KiB, and the 800x600 window 13.62 and 7.95 ms, with no wrong pixel and all 540 random rectangles and refusals passing; with the raster off the page took 23,549 us, the simulated 23.55 ms of entry 45. VCMI's present has made no page-to-page copy since entry 16: it flips, and the frame reaches the page through `SDL_TinyVCMIEngineCopy` from VCMI's private screen, whose 3,200-byte pitch drifts through the banks against the page's 5,120. The profiler's `blit=0/0/0` in this run and in both runs of 2026-12-07 shows it, and the present's own time on the adventure map, `in=` 15 to 16 ms, sits between those runs' 18 and 13, so no in-game gain is claimed and VIDEO-006 now says so. Linking VCMI first needed its inputs back: `build/toolchain`, `build/deps` and `build/vcmi` had been links into a deleted home-directory worktree, so the six such links were removed and the threaded GCC, VCMI's libraries and VCMI 1.7.5 were rebuilt into the repository's own `build/` on the project disk in about ten minutes. `tools/build_toolchain_threads.sh` read `tang_tools` without setting it and stopped unless `TANG_TOOLS` was exported, so it now finds `../Tang-Build/toolchain` itself as `tools/build_vcmi_deps.sh` does. The rebuilt VCMI carried entry 43's palette path, whose ops 3 and 4 need the palette-reload fix that `tinyvcmi-rc1.bin` lacks; on the board the first 575x585 palette blit returned a wrong word count at frame 807, and the driver's response to any fault, turning the engine off, left every later copy to the A25, which the operator saw as a slow adventure map. A `PAL8_BLIT` option in `firmware/apps/vcmi/Makefile`, carried through `main.cpp` to a new `tv_video_pal8_off` in the driver, now keeps only the palette blits on the A25, and VCMI built with `PAL8_BLIT=0` ran without a fault, its surface copies on the blitter. The operator reported the adventure map faster than the faulted run and a battle drawn correctly. The board's power cycle now goes through the operator's new relay script, whose `rnsh` call needs a terminal and so runs under `script`, and the operator's Logi M750 mouse and K950 keyboard were paired and bonded through the BL616's `blemouse` and `blekbd`. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections, single-sentence Purpose, prose and Status values conforming, VIDEO-006's revision added without rewriting its history, and every YAML block of `.ai/core-reference.md` parsing with 129 unique record IDs.

#### Next Steps:

Continue moving the drawing onto the fabric, starting with the `glue` and BIST `pclk` pipeline of entry 39, which every seed of entry 43 needs, then a 16-seed sweep through the gate; a passing seed carries the palette-reload fix and lets VCMI be built with `PAL8_BLIT=1`, after which the palette counters show whether battle drawing moves. Separately, giving VCMI's private screen the page's 5,120-byte pitch and placing it one bank away from both pages would apply VIDEO-006 to the copy the present does make; it is firmware only and can be measured with the same profiler line.

#### Files Modified:

- firmware/apps/blit_test/main.c
- firmware/apps/vcmi/Makefile
- firmware/apps/vcmi/main.cpp
- firmware/sdl/SDL_tinyvcmivideo.c
- tools/build_toolchain_threads.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 47 COMMIT Unreleased 2026-12-13T13:22:18-07:00

#### Coming From:

Unreleased a6d13ae

#### Purpose:

Find an image that closes timing with entry 43's palette fix, put VCMI's palette blits on it, and measure where panning the adventure map spends the A25.

#### Outcome:

A twelve-seed sweep of the current RTL with every seed's routed graph dumped (`TINYVCMI_SWEEP_STA=1`, `build/ae350/sta12`, 45 minutes) gave one seed that closes every clock, seed 8 at `pclk` 101.52, `bus_clk` 76.93, `pix_clk` 93.72 and `core.rx.clk` 63.49 megahertz, and the gate refused all twelve: seed 8 and seven others on a -0.01 ns hold in `packet_picker.audio_sample_word`, the rest on `pclk` or `bus_clk`, so that hold is systematic and not a placement accident. Across the twelve dumps `tools/ddr3_sta.py` placed the failing `pclk` endpoints in the blitter (784), the DDR3 checker `core.check` (679), the BIST (629) and the arbiter (627), with `blit.pl_px`, `blit.p1_rad`, `blit.pl_wait` and `arb.b_addr` failing in every seed, so entry 39's BIST pipeline alone is no longer the lever; the tool runs about one nanosecond pessimistic against nextpnr on seed 8 and flags `soc.fb_char` on `bus_clk` in seeds nextpnr passes, which is taken as its artefact. The operator approved deploying seed 8 despite the hold, as with `tinyvcmi-rc1.bin`, and it is on the card as `tinyvcmi-pal8-s8.bin`, 4,900,116 bytes, SHA-256 `07ea7a51...`, beside rc1, and trained at error 0 with lanes locked 1111 on every load. VCMI with the palette blits on the engine faulted on a 575x585 blit on both images, and the fault line, extended to print the count and geometry, showed the engine right: it wrote 42,558 words where the driver expected 42,120, because the driver multiplied the first row's word count by the height, which holds only for a pitch that is a multiple of 32 bytes, and this surface's 2,300-byte pitch puts 73 words in six rows of every eight. `rect_words` now counts every row, reproduces 42,558 exactly, matches the old figure on aligned pitches, and replaces the check in both the palette path and `engine_rect`, which had the same flaw. With it the engine stayed on through the menus, the adventure map and a battle, which the operator reported a bit faster and drawn correctly. `ae350run` keeps 320 characters of a line, which had been truncating the profiler's summary, so the blitter's counters now go on their own `TVBLT` line, with the 32-bit refusals split into lane, stride and other and the palette blits' small and refused pixels counted. While the operator panned, about 150,000 pixels a frame were 32-bit copies refused for lane or stride and about 50,000 were palette tiles under the 4,096-pixel floor; lowering that floor to 1,024 sent the tiles to the engine and left panning no faster, so it was reverted. The 1,000 Hz sampler first reported no samples because the app's makefile rebuilt only `main.cpp` when the profiler's options changed and linked a `profile.c` compiled with sampling off, which the options stamp now covers; the working profile put 29.7 per cent of the A25 in `memcpy` from `SDL_BlitCopy`, 8.3 per cent in the runtime's `check_guard` and 2.8 per cent in 64-bit divisions in its wait loops. `check_guard` now reads only the guard's top word on every yield and the whole guard when a thread finishes, and `past` and `nanosleep` compare A25 cycles, converted with 32-bit divisions and checked against exact arithmetic on the host; panning rose from 105 to 110 frames a 10-second window to 119 to 130, with no fault. VIDEO-007 records the profile. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections, single-sentence Purpose, prose and Status values conforming, VIDEO-007 added with its routing row and index line, and every YAML block of `.ai/core-reference.md` parsing with 130 unique record IDs.

#### Next Steps:

Design source realignment for the 32-bit operations in `blit_stream`, as the 8-bit path already anchors its source per row, so that copies whose source and destination differ in lane or stride go to the engine; it is the largest saving left in panning at 29 per cent of the A25. Carry with it the timing work the sweep points to, pipelining the palette loader (`pl_px`, `pl_wait`, `pl_left`, `p1_rad`) and the arbiter's `b_addr`, and the `packet_picker` hold, then verify in simulation and sweep twelve seeds. A lower palette floor needs per-blit cache maintenance and no wait first, and VCMI's own `blit8bppAlphaTo24bpp`, at 7 per cent, needs a blend operation and a VCMI patch.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/rt/profile.c
- firmware/rt/pthread.c
- firmware/sdl/SDL_tinyvcmivideo.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 48 COMMIT Unreleased 2026-12-13T17:38:59-07:00

#### Coming From:

Unreleased ef24ee9

#### Purpose:

Move the 32-bit copies that the engine refused for lane or stride onto the fabric by realigning their source in `blit_stream` (R32), with the timing pipelines entry 47's sweep pointed to, verified in simulation before any sweep.

#### Outcome:

R32 is implemented and correct in simulation but no image closes timing, so nothing was deployed. A COPY or COLORKEY whose source and destination differ in lane, or over more than one row in their strides' lanes, now sets `al_q` at go; the read side anchors each source row at the destination's lane as the 8-bit path does, which for an aligned blit reads exactly the same words, so the read side now uses the anchored formulas for every 32-bit blit, and the write side takes each destination word as eight pixels shifted by the row's lane `al_r` out of a two-word window (`al_cur` and the queue head) with its own write stage (`al_data`, `al_mask`). The colour key is compared once as each word leaves the queue (`hd_k`) and both paths build their masks from those registered bits. `exts_video` no longer refuses the two lane cases and reports R32 in BLIT_CTRL bit 8, which the driver reads once and only then sends misaligned blits to the engine, so the new VCMI stays safe on rc1 and seed 8; `blit_test` covers every lane pair and random misaligned rectangles when the bit is set. The palette loader's cursor moves a clock after the take, the 8-bit byte select is split over `p0`/`p1`, the offer tests its own pending request instead of the arbiter's grant, a row's read setup takes a prep clock with the next row's start precomputed, the payload registers load on `free_now` alone, and the stall report's character function moved into the three-stage `report_char_pipe` with a five-bus-clock character, since it had become the worst `bus_clk` path on eleven seeds of twelve. In simulation `tb_blit_stream` passed 712 rectangles exact including 240 random R32 rectangles and all 64 lane pairs copied and keyed, a misaligned 800x600 copy ran at 1.17 pixels a clock against 1.20 aligned, the page copy and the arbiter bench took the same clocks as before, the new `MUT_NOALIGN` failed as did the key and edge mutants, `tb_blit8` passed 26 of 26, `tb_report_char` passed with the pipeline checked against the function for all 222 characters, `tools/sim_ddr3_ctrl.sh` passed, and `tools/sim_ae350_ddr3.sh` passed 27 of 27 on the fourth revision, with the fifth revision's run at 12 passes and no failure when this entry was written. Five twelve-seed sweeps with STA dumps (`build/ae350/r32` to `r32e`) reached a best `pclk` of 97.41, 96.70, 98.73, 97.25 and 98.55 megahertz, every seed failing `pclk` and most also the systematic -0.01 ns audio hold; `bus_clk` passed on all twelve seeds of the fourth sweep after the report pipeline. Each revision fixed the paths it aimed at and the failure moved: on the fifth sweep the best seed misses by about 0.7 ns, while the worst seeds miss by 3 to 5 ns on short blitter paths from `hd_v` through the window slide into `pipe_q` and `al_cur`'s enables, made long by 2.5 to 2.8 ns routes, because the blitter now holds about eight 256-bit registers and its placement scatters from seed to seed. `vcmi-r32.elf` was built with the driver change and not run. The Tang still holds `tinyvcmi-pal8-s8.bin` from entry 47. The operator ended the session before the next revision was approved. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections in order, single-sentence Purpose, prose and Status values conforming, and 48 entries in the active log.

#### Next Steps:

The proposal awaiting approval is one more targeted revision, `pipe_q` releasing its credit a clock later and the window's row-start slide taken from a register rather than from `hd_v`, swept over sixteen seeds; if no seed closes, add a build parameter that removes R32 entirely while keeping the other timing fixes and sweep that, to learn whether those fixes alone close more often than entry 47's one seed in twelve and can ship, with R32 returning in a smaller form such as a two-clock shift. A passing image is then deployed with `blit_test` and VCMI's `vcmi-r32.elf` for the operator to pan against entry 47's 119 to 130 frames a 10-second window, and the `packet_picker` hold remains open.

#### Files Modified:

- firmware/apps/blit_test/main.c
- firmware/include/tinyvcmi.h
- firmware/sdl/SDL_tinyvcmivideo.c
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/report_char.sv
- fpga/ae350_ddr3/tb_blit_stream.v
- fpga/ae350_ddr3/tb_report_char.v
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 49 COMMIT Unreleased 2026-12-14T22:38:44-07:00

#### Coming From:

Unreleased b8a31c6

#### Purpose:

Put the adventure map's panning copies on the blitter from firmware, on the existing seed 8 image, instead of realigning them in the fabric.

#### Outcome:

Every lane and stride refusal is gone and panning is faster, with no FPGA change. The operator approved this in place of entry 48's next R32 revision, after a review of its sweeps put the median `pclk` at 95.2 MHz before R32 and 92.0 on the fifth revision. `MapViewCache::render` copies runs of tiles that each start on a 32-byte word of the cache, so a frame's runs share one destination lane; `MapViewModel` now draws the view at the nearest column that makes that lane zero, with the centre itself left unrounded so scrolling does not drift, and `MAP_SNAP` in `firmware/apps/vcmi/Makefile` sets the step, 8 by default and 1 for the old behaviour. The planned padding of every SDL surface's pitch was not built, because VCMI's outline, transform, fill, blur and xBRZ code index pixels as `y * width + x` and would have corrupted their images; the driver instead records each refusal by cause and pitch pair and `firmware/rt/profile.c` prints them as `TVREF` lines. The first build, `vcmi-snap8.elf`, removed the lane refusals but the operator reported no improvement, and the new lines showed why: the one surface involved, the map's tile cache, is 1,106 pixels wide, not the 640 the agent had assumed from the visible tiles, so the same copies were then refused for stride. With the cache's width rounded up to 1,112, `vcmi-snap8w.elf` (`build/runs/vcmi-snap8w.log`) counted no lane or stride refusal, and its three panning windows ran at 14.9 to 18.4 presents a second, 160 to 192 frames a window, against 119 to 130 in entry 47; the route was panned by hand and not repeated exactly, so the ratio is approximate. The operator reported panning better but not perfect, and did not comment on the 8-pixel steps, misplaced tiles or clicks. The same log shows what remains: on a still map the presents alternate exactly between under 40 ms and 80 to 119 ms, 66 of each in a window, because `animationTime` advances 90 ms a present against a 180 ms frame and so every animated tile is redrawn on every second present. The profiled build's audio FIFO ran dry in every map window, which entry 31 attributes to the profiler and which was not measured without it. All runs were on `tinyvcmi-pal8-s8.bin`, trained at error 0 with lanes locked 1111, with no blitter fault; the unprofiled build, `vcmi-pan8.elf`, 22,974,440 bytes, SHA-256 `31d04248...`, was then deployed and reached the menu in 95.4 s but has not been played. The VCMI patch matches the tree and applies to the pristine release. One correction to entry 48: its fifth revision's `tools/sim_ae350_ddr3.sh` run never finished, `build/sim/r32e-ae350.log` ending at 12 passes of 27, so the `blit_stream.v` in the tree has no complete regression behind it. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections in order, single-sentence Purpose, prose and Status values conforming, VIDEO-007 revised with its index line, and every YAML block of `.ai/core-reference.md` parsing with 130 unique record IDs.

#### Next Steps:

Even out the map's presents by staggering the animation, so that about half the animated objects and the terrain change frame on each present instead of all of them on every second one, which should turn alternating 33 and 80 to 119 ms presents into a steady interval between them; it is a change to `objectImageIndex` and `terrainImageIndex` in `MapRendererContext.cpp`, needs the operator's approval, and should be judged against this entry's `TVPH` buckets, since a tile holding objects of both halves would be redrawn twice as often. Then make the RTL in the tree shippable: put R32 behind a build parameter that is off by default, keep entry 48's other timing fixes, run the whole simulation and sweep twelve seeds. R32 has no measured work left in panning, so it should return only if another screen's `TVREF` lines show a surface that cannot be aligned. The systematic -0.01 ns audio hold stays open.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/apps/vcmi/main.cpp
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/vcmi-1.7.5-ae350.patch

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 50 COMMIT Unreleased 2026-12-14T22:42:23-07:00

#### Coming From:

Unreleased 85f693b

#### Purpose:

Record the operator's test of entry 49's unprofiled build and hand the project off to the next agent.

#### Outcome:

The operator played `vcmi-pan8.elf`, the unprofiled build entry 49 left at the menu unplayed, on `tinyvcmi-pal8-s8.bin` and reported that it works and is a bit faster; they were asked about visible 8-pixel steps, misplaced tiles and clicks landing on the wrong tile and did not answer those separately, so they are unconfirmed rather than passed. `build/runs/vcmi-pan8.log` shows the game entering a scenario with no blitter fault or trap, and it carries no frame rate or audio counters because the profiler was off, so the gain without the profiler and whether the audio FIFO still runs dry are both unmeasured. Nothing was rebuilt and no source changed in this cycle. The state handed over is this: the deployed program is `build/rebuild-20261214/vcmi-pan8.elf`, SHA-256 `31d04248...`, built from 85f693b with the Makefile's defaults; the profiled equivalent is `vcmi-snap8w.elf` beside it, built with `PROFILE_HZ=1000 PROFILE_MS=10000`; and `win.py` and `fn.py` in the same directory turn a profiled log into per-frame window figures and full demangled function names, which `tools/profile_hotspots.py` cuts to their last word. That directory is under the ignored `build/` tree and is not in git. The Tang was left powered with the game loaded and the host's console reader stopped, so the next run needs a power cycle and `tools/tang_vcmi_up.sh tinyvcmi-pal8-s8.bin` first; both fail under `tools/openflow_env.sh`, whose Python has no `pyserial`, so deploy from a clean shell. The RTL in the tree includes R32, for which no seed closes timing and no complete regression exists, so the working image is the seed 8 one on the card and not one built from the tree. The core-syntax audit found `.ai/core.md` unchanged and this entry's header, sections, prose and Status values conforming.

#### Next Steps:

Ask the operator to approve staggering the map animation, which was proposed at the end of entry 49's cycle and neither approved nor started: in `objectImageIndex` and `terrainImageIndex` of `MapRendererContext.cpp`, let about half the animated objects and the terrain change frame on each present instead of all of them on every second one, then compare `TVPH` buckets and frames per window with `build/runs/vcmi-snap8w.log`, watching for tiles that hold objects of both halves being redrawn twice as often. During that test also ask directly about the 8-pixel steps, misplaced tiles and clicks, which `MAP_SNAP=1` can rule in or out. After it, with approval, make the RTL shippable by putting R32 behind a build parameter that is off by default while keeping entry 48's other timing fixes, running the whole simulation and sweeping twelve seeds. The systematic -0.01 ns audio hold stays open.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: PASS
- User Test: PASS

---

## 51 COMMIT Unreleased 2026-12-16T20:10:49-07:00

#### Coming From:

Unreleased 9fe610c

#### Purpose:

Find where a still adventure map's frame time goes, and whether the time the profiler showed in thread switching is lost or spare, before changing how the map is drawn.

#### Outcome:

The frame rate is bound by redrawing animated map tiles, not by waiting and not by the fabric. The operator asked for frame rate ahead of entry 50's proposed animation stagger and approved this diagnostic run. The profiler now bins every tick by the render thread's phase, by whether the running thread is working or polling a wait, and by light and heavy frames, and prints them as `TVFR` lines that `tools/profile_frames.py` reduces to milliseconds a frame; VCMI and the video driver name their phases through `tv_prof_phase`, `PROFILE_PHASE` limits the hotspot table to one phase, and sleeps and joins now count as waits. VCMI was built against a separate `build/sdl-prof` SDL with `TV_INPUT_SCRIPT=1`, so both runs reached the same still map unattended on `tinyvcmi-pal8-s8.bin`, which trained at error 0 with lanes locked 1111 each time. With the hotspot table off the map ran at 17.1 frames a second over nine windows (`build/runs/vcmi-prof1.log`), alternating 33.3 ms frames, held by the present's 30 frames-a-second floor, with 83.6 ms frames, of which 42.0 ms draws about 39 changed tiles at 1.08 ms each. Nothing useful ran for 27 per cent of the time, but 16.2 ms of each light frame's idle time is the cap's, leaving 14.8 ms in a heavy frame on the blitter and the page flip. Sampling the tile drawing alone (`build/runs/vcmi-prof3.log`) put 41 per cent of it in pixel loops and their colour tables and the rest in lookups, dimension queries, palette swaps and reference counts. The run also found a fault: `TINYVCMI_ANIM_STEP_MS` adds a fixed 90 ms of animation a present, chosen when the map ran at 10.4 presents a second, so at 17.1 the map animates 1.54 times too fast and redraws its tiles that much too often. Entry 50's stagger is superseded: it would have evened the frames without making them cheaper, and the tile checksum reads only the first animated object on a tile, so two objects in different halves would have shown a seam. No fault or trap appeared in either run. One power cycle left USB disconnected because the relay's last step did not complete, and a second cleared it; the operator's `vcmi-pan8.elf` was then put back and was running when the console reader stopped. The normal `build/sdl-fpu` library was not rebuilt with the changed driver. VIDEO-008 records the measurement. The VCMI patch matches the tree and applies to the pristine release, and `blit_test` builds with the changed runtime. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections in order, single-sentence Purpose, prose and Status values conforming, and every YAML block of `.ai/core-reference.md` parsing with unique record IDs.

#### Next Steps:

With the operator's approval, advance the map's animation by elapsed time instead of 90 ms a present, which by arithmetic on this view gives one heavy frame in about four and near 22 frames a second, and keep finished tiles for each animation frame in the DDR3 so that a repeated frame is a copy instead of a redraw, under a key that covers every animated object on the tile and is dropped when the tile's contents change. Measure both against this entry's `TVFR` figures on the same scripted route, watching for stale or wrong tiles, then have the operator play it and answer entry 50's open questions on 8-pixel steps, misplaced tiles and clicks. The present's 30 frames-a-second floor stays the ceiling. Making the RTL shippable with R32 off by default, and the systematic -0.01 ns audio hold, stay open.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/rt/include/tv_profile.h
- firmware/rt/profile.c
- firmware/rt/pthread.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/tinyvcmi_phase.h
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/profile_frames.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 52 COMMIT Unreleased 2026-12-16T21:28:53-07:00

#### Coming From:

Unreleased 0aeb12f

#### Purpose:

Raise the adventure map's frame rate by running its animation on the clock and keeping the finished pixels of its animated tiles.

#### Outcome:

A still adventure map now runs at 27.1 frames a second against 17.1 in entry 51, with about 39 animated tiles in view both times, and the operator played the build and passed it. Two firmware changes did it, both approved beforehand. `MapViewController` adds the elapsed time to the animation instead of 90 ms a present, which alone gave 21.6 frames a second, and `MapViewCache` keeps up to 8,192 finished animated tiles in the DDR3 and copies a frame it has drawn before. A kept tile is found by a key built in `MapRenderer` from everything each layer's drawing reads, and by a revision that VCMI's own invalidation of an object raises; boats, monsters under attack, moving or fading objects, grey or scaled views and the debug overlays are always redrawn. `MAP_CACHE` in the VCMI Makefile is 1 by default, 0 to redraw always and 2 to redraw and compare every kept tile used, and `MAP_ANIM_STEP` is 0 for the clock or a fixed step. The first checked run reported 20,830 wrong tiles, because SDL cuts a blit's row to 16 bits and the store was 262,144 rows tall, so tiles shared memory (TOOL-084); laid out within 65,536 rows, two checked runs compared about 41,000 kept tiles, with the hero walking, new ground uncovered and the map panned to both edges, and found none different, and HDMI captures from the operator's `/dev/video0` showed a clean picture. The scripted route was extended for this with the walk, the pans and longer still maps. In the window that holds the walk, the kept-tile run gave 20.8 frames a second against 16.2 with the clock alone; the scenario draws its starting town at random, so runs are comparable only by their animated tile count, and the run with both changes off drew 60 and gave 14.0 on a still map. The audio FIFO ran dry once in the walk's part of the kept-tile run, 10,150 underruns in one window, and 10,906 in one window with both changes off, so it is not new. No run had a fault or trap, all on `tinyvcmi-pal8-s8.bin` trained at error 0 with lanes locked 1111. The deployed program is `build/rebuild-20261216/vcmi-tiles.elf`, 22,984,864 bytes, SHA-256 `3bbce6fe...`, built with the Makefile's defaults and no profiler. The operator reported panning smooth and passed the build; they were also asked about the animation's speed, wrong tiles after pickups, battles, captures or a turn's end, and clicks on the wrong tile, and did not answer those separately, so they are unconfirmed. VIDEO-008 is revised and TOOL-084 added. The VCMI patch matches the tree and applies to the pristine release. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections in order, single-sentence Purpose, prose and Status values conforming, and every YAML block of `.ai/core-reference.md` parsing with unique record IDs.

#### Next Steps:

Ask the operator which to take next. For the player, find what stops the audio when a hero starts to walk, starting from the window of `build/runs/vcmi-kept.log` that holds the 10,150 underruns, and measure battles with the `TVFR` lines, which have only been read on the adventure map. For the FPGA, make the RTL in the tree shippable by putting R32 behind a build parameter that is off by default while keeping entry 48's other timing fixes, run the whole simulation and sweep twelve seeds; the working image remains seed 8 on the card and not one built from the tree. The systematic -0.01 ns audio hold stays open. If a wrong tile is ever reported on the map, build with `MAP_CACHE=2` and repeat what led to it.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/apps/vcmi/main.cpp
- firmware/rt/include/tv_profile.h
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/tinyvcmi_phase.h
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/profile_frames.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 53 COMMIT Unreleased 2026-12-16T23:40:54-07:00

#### Coming From:

Unreleased f8df069

#### Purpose:

Remove the lag and stutter of a hero's steps on the adventure map that come from work other than drawing the map.

#### Outcome:

A hero's step on known ground now takes about 250 ms on average against about 510 on the same scripted route, with frames of about 100 ms against 200, and the operator reported the map much better and passed the build. The profiler gained a timeline for this, `PROFILE_TIMELINE=1`, which prints every frame over 60 ms by phase and named spans of work placed in VCMI and the card layer, and `PROFILE_PHASE=-2`, which tags each sample with its phase, its thread and whether a hero is walking; the route now walks the hero six times. It showed about 180 ms of each step spent twice remaking a hero panel that had not changed while the map could not be drawn, whole sprite frame lists copied for every icon made, and every sound read and converted again at each play although VCMI has a cache for it, with the server's part about 10 ms (VIDEO-009). The three firmware changes, approved beforehand, keep the panel while nothing it shows has changed, share the frame lists until one is changed, and load a cached sound once. The kept panel also compares the address of each army stack, because its slots hold them, and it is remade whenever a slot on it is chosen, as upstream does. With them the work outside drawing fell to 17 ms a step, and the first walk to 274 ms a step from 587. In the checking build, `MAP_CACHE=2`, 47 kept panels were remade and compared and no pixel differed, and no kept map tile was wrong. The audio still ran dry on the first two walks, by 7,333 and 14,040 frames or 0.2 to 0.3 s, when the hoofbeats and ambient sounds load for the first time, and not on the later ones. Two test runs first failed to start because an ESP32 logger of the operator's held `/dev/ttyACM0`, which the Tang had taken; it was stopped with their approval. An earlier run lost its VCMI timers because `tools/build_vcmi.sh` was run before `save-patch` and reset the tree, and was repeated. No completed run had a fault or trap, all on `tinyvcmi-pal8-s8.bin`. The deployed program is `build/rebuild-20261216/vcmi-walk.elf`, 22,994,568 bytes, SHA-256 `3197f879...`, built with the Makefile's defaults and no profiler. The operator was also asked whether the hero panel updates after a battle, recruiting, splitting stacks, a spell or an artifact, whether its slots still work and whether sounds are normal, and did not answer those separately, so they are unconfirmed; the route changed none of them. The VCMI patch matches the tree and applies to the pristine release. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections in order, single-sentence Purpose, prose and Status values conforming, and every YAML block of `.ai/core-reference.md` parsing with unique record IDs.

#### Next Steps:

Propose to the operator the rest of the walking frame: checking all 380 tiles, 15 to 45 ms, and drawing the ones that changed, 15 to 48 ms, starting from the spans and `PROFILE_PHASE=-2` samples of a walk to find which tiles are redrawn and why the check costs more than the 8 ms of a still map. With it, load the hoofbeats and the map's ambient sounds before the map is shown, to end the dropouts of the first two walks. If a hero panel is ever reported out of date, look for what it shows that `CInfoBar::describeHero` leaves out. Battles have still not been profiled. The shippable RTL with R32 off by default and the systematic -0.01 ns audio hold stay open from entry 52.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/rt/card.c
- firmware/rt/include/tv_profile.h
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/tinyvcmi_phase.h
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/profile_steps.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 54 COMMIT Unreleased 2026-12-17T01:08:16-07:00

#### Coming From:

Unreleased 4726aee

#### Purpose:

Find what makes the computer players' turns take so long, remove the freezes found to cause most of it, and hand the project off.

#### Outcome:

A computer player's turn now averages 9.8 s against 32.2 over the same first 14 turns of the default scenario, and the operator played the build and reported it better. About 70 per cent of a turn had been the whole game stopped for 4 s at a time: TinyTang recognises a file request only at the start of a line, VCMI's log sends its colour reset after the newline, and the mouse poll that followed was printed as text and never answered until it timed out (PROT-008). `firmware/rt/card.c` now ends an open line before a request, using a flag kept in `firmware/common/uart.c`; the boot ROM's image is unchanged. The run before the fix lost 101 requests and the run after it none in 33 turns over 11 days, with no fault, and its first turn began 48 s sooner because loading lost requests too. What remains of a turn is about 80 per cent AI computation and it grows, from 9.4 s a turn in days 1 to 5 to 13.9 in days 6 to 11 (VCMI-006); this corrects the agent's first reading, from days 1 to 4 alone, that the AI's thinking was only 1.6 s of a turn. The screen still shows about 2 frames a second during these turns. The profiler gained `PROFILE_TIMELINE=2`, which adds named spans up by name, VCMI gained spans for each stage of the AI's turn, its requests, battle decisions and the autosave, the driver's input script gained a second route that stops once the game has started, and `tools/profile_turns.py` reads a run. The measuring program was built with `TV_INPUT_SCRIPT=2 SDL_MARCH=rv32imfdc_zicsr_zifencei tools/build_sdl2.sh "$PWD/build/sdl-ai"`, the three companion libraries linked into that folder from `build/sdl-fpu`, then `make -C firmware/apps/vcmi SDL_DIR=$PWD/build/sdl-ai VCMI_ARGS="--nointro --autoSkip" PROFILE_HZ=1000 PROFILE_MS=10000 PROFILE_HOTSPOTS=0 PROFILE_TIMELINE=2 BUILD=$PWD/build/firmware/apps/vcmi-prof`, where `--autoSkip` ends the human's turns. A planned hotspot run was not made, since the freezes explained most of the time. The deployed program is `build/rebuild-20261216/vcmi-line.elf`, 22,996,220 bytes, SHA-256 `2bdcff38...`, built with the Makefile's defaults and no profiler, on `tinyvcmi-pal8-s8.bin`. The operator was asked whether battles are smoother and whether turns get worse late in a game and did not answer those separately, so both are unconfirmed. The VCMI patch matches the tree and applies to the pristine release. The core-syntax audit found `.ai/core.md` unchanged, this entry's header, six sections in order, single-sentence Purpose, prose and Status values conforming, and every YAML block of `.ai/core-reference.md` parsing with unique record IDs.

#### Next Steps:

For an agent picking this up, the Tang holds the accepted build and nothing is pending on the board. The operator's main worry is whether the AE350 is fast enough for the computer players, so look inside the two largest costs first, after proposing it: rebuild the measuring program above with `PROFILE_HOTSPOTS=1 PROFILE_PHASE=-2 PROFILE_TIMELINE=0 PROFILE_MS=30000`, whose samples carry 32 in the tag while an AI's turn runs, and read which functions `ObjectClusterizer::clusterize` and BattleAI's decisions spend their time in; allocation, copied containers and repeated bonus lookups are what walking turned out to be. Letting the AI yield now and then would bring the screen back during its turns and is separate. The operator also asked about https://github.com/sushi-shi/homm3-decomp, a reconstruction of the original game in C++: it would replace VCMI and not speed it up, its README says it does not yet produce a playable game, and its CC0 mark probably does not cover the game's own code, so it must stay out of this repository unless the operator decides otherwise; the agent suggested compiling its AI for the AE350 as a first test only if VCMI stays too slow, and the operator has not decided. Still open from entry 53: checking and drawing map tiles while a hero walks, 15 to 45 and 15 to 48 ms a frame, loading the hoofbeats and ambient sounds before the map is shown, and the hero panel's updates after battles and recruiting, unconfirmed. Still open from entry 52: a shippable RTL with R32 off by default and the systematic -0.01 ns audio hold. Two traps: `tools/build_vcmi.sh` resets the VCMI tree to the patch, so run it with `save-patch` first after any edit, and a test program is about 880 MB, so keep them on this drive and not in `/tmp`, which has a quota.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/common/uart.c
- firmware/common/uart.h
- firmware/rt/card.c
- firmware/rt/include/tv_profile.h
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/tinyvcmi_phase.h
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/profile_turns.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
