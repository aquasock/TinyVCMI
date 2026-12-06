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
