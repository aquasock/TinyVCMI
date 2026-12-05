## 1 COMMIT Unreleased 2026-10-30T18:49:10-07:00

#### Coming From:

Unreleased af0d7a7

#### Purpose:

Open the active log after the project's first rollover, at the user's direction, with the live state of the open DDR3 milestone in one place.

#### Outcome:

Entries 1 to 92 were archived as `archived_logs/core-log-2026-10-30T18-49-00-07-00.tar.gz` (93,954 bytes, 92 entries) and the active log was cleared, which puts the rollover at the user's request rather than at the 100-entry limit; the archive holds the whole history of the project from its first reference library to entry 92, and therefore its detail is behind a file that policy gates behind user approval. At commit `af0d7a7` TinyVCMI is an open-flow port of VCMI to the Tang Console 138K, target GW5AST-LV138PG484AC1/I0 revision C, intending to run the engine on the hard AE350, and the first milestone is a DDR3 interface built only by Yosys, nextpnr-himbaechel and Apicula, with vendor output used as a measurement oracle and never shipped. What is qualified today is the pad set and the primitive model on paper and on silicon: the open-flow DDR3 image equals the vendor build on all 306 DDR3 tables, the PHY initializes the device and reads its MPR pattern on all 32 DQ, and the controller image trains itself at start-up, hands the bus to `ddr3_ctl` and tests the whole 1 GiB, with the qualified I/O boundary registering only the outbound side on PCLK's falling edge (TOOL-052) and the design built as 469 `DFFN` and 18 `DFFNS` on the CLKDIV with no LUT on a clock. What blocks the milestone is the write path: the doubled-write image's test failures belong to the doubled write (TOOL-059) and not to the mask or the address fold, the controller's write alignment is trained rather than leveled, `tools/ddr3_fill_attrib.py` shows the fill is exact at the trained `d 1 b 2` at every pace (TOOL-057), and the gap added to separate the doubling from the mask byte has never been measured because the netlist carrying it fails its own write-alignment search, `error 3` at 390 trials with no alignment, on two independent placements, while the netlist before the gap trains `d 1 b 2` in 422 trials on the same board in the same session (TOOL-060). Also open are the residual of about 1.1 per cent with one write per word, a 106.19 MHz placement that reads nothing at any read offset, the read path's 8 PCLK marginality, the state-4 hang in `S_RDW`, the write image's untimed boundary, the mid-calibration stall, the `D108` unused-pin contradiction and the `is_mipi` bug outside the DDR context, with the whole-top simulation on hold and a capped legaliser budget and a PHY-only fuse reference deferred by the user. The board is powered from the host's 5 V over USB-C OTG (BRD-002), its cooldown is a live variable that must be stated as recalled or not on every result, the console is the TinyTang CDC device on `/dev/ttyACM0` with the FPGA UART on `/dev/ttyUSB1`, and the desktop it must be returned to is `tinytang-lora.bin`, 4,447,414 bytes, not `tinytang.bin`, because both answer core ID `0x54` and only the `-lora` build keeps the operator's LoRa working (PROT-002); `tinytang-abi16-open.bin` remains unidentified. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this handoff's six sections, ordering, prose, Status values, numbering and the active-log capacity after the rollover.

#### Next Steps:

Make the gap netlist's write-alignment search pass before anything is measured with the gap: read `R_FILL`'s `S_WG` path beside `wpass_now` and the burst recorder and state which cycle a word's second write occupies at a gap of zero, make zero structurally the old path by holding the second write off inside the existing state rather than through a new state and counter, then gate it on `tools/sim_ddr3_ctrl.sh` with its six mutants, the 469/18 boundary check, the 306-table image check and a seed sweep that refuses anything under 100 MHz. Confirm on the board that the rebuilt image trains `d 1 b 2` in about 422 trials and hands over, and only then run the mode-0 exponent at gaps of 4, 8, 16, 32 and 64 against the no-gap reading of about 31 and 37 per cent on two lanes, with a mode-2 reading beside it for the residual. The first place to look for the mechanism is the seed-5 instrumented image of the mask cycle, which reported the same `error 3`, 390 trials and 3 CALIB pulses and was never explained. Every board result records the supply as the USB-C OTG rail from the host and states the cooldown as recalled or not, and every cycle ends by restoring `tinytang-lora.bin`.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 2 COMMIT Unreleased 2026-10-30T19:36:30-07:00

#### Coming From:

Unreleased 2f215ec

#### Purpose:

Settle whether the gap netlist's failure to train belongs to the gap or to the placement, and correct the attribution the previous cycle committed.

#### Outcome:

The attribution was wrong and the gap is exonerated, on source and on the board. Reading the sources first: `wr_core.v`, which holds `R_FILL` and the write-alignment search, is byte for byte the same file in the passing image and in both failing ones, and everything the gap added -- `S_WG`, `gap_cnt`, `tm_gap` and the two command decodes -- sits inside `ddr3_bist` and `ctrl_glue`, where `ddr3_bist` is held in reset by `ld_rst = !ctrl_own` until hand-over, its outputs are muxed away unless `ctrl_own`, `dm` is forced to zero meanwhile, and `S_WG` is entered only at a non-zero `tm_gap` whose reset value is zero, so that logic is inert during training and an image that fails to train cannot be evidence about it. The board then settled it without a rebuild: seed 18 of the gap netlist failed as seeds 13 and 16 had, `error 3` at 390 trials with no write alignment and 3 CALIB pulses a lane, and the pre-gap images already on hand split -- `a8f043bb` (seed 4) trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane and handed over, while `f5dbcd51` (seed 6) failed the same way the gap images do, `error 3`, lanes locked `0111`, 2,304 trials and no write alignment, with 3 CALIB pulses on the three lanes that locked. The netlist before the gap therefore fails to train on some of its own placements, so the gap is not needed to explain the post-gap failures: three gap placements failed and two of three pre-gap placements trained, a sample too small to say either netlist trains less often, and 3 CALIB pulses a lane after training marks a failing image while 7 marks a passing one in both netlists. TOOL-060 was revised in place twice, once to withdraw the claim that placement was excluded and once more with this A/B, `docs/ddr3-open-flow.md` carries the corrected section and the result, and entry 92's Outcome stands as settled history with this entry naming what it superseded. At the operator's direction the card was also cleared of its DDR3 experiment images: 47 `ddr3_*` files were deleted, taking it from 77 files to 30, with every desktop and every unrelated core kept, which removed the three images entry 92 had put there. Two behaviours of the board were learned in doing it -- its `tdsh` rejects a glob with `parse error (-28)`, and its working directory is `/root`, so a bare filename under `rm -f` silently deletes nothing and the first two batches did exactly that before the paths were made absolute -- and the CDC link dropped once during the work, the board re-enumerating from USB device 054 to 059 and its console port returning. The board was restored to `tinytang-lora.bin` and answered core ID `0x54`; every load in this cycle was powered from the host's 5 V over USB-C OTG and the cooldown was not recalled. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Stop treating training failure as a gap defect and treat it as a placement lottery in both netlists, with 3 CALIB pulses a lane as the fast board-side marker of a bad placement: an image that trains reports 7 and hands over, one that does not reports 3. Getting back to the gap measurement therefore needs a gap image that trains, which means building further seeds rather than changing the gap's logic, and the question of why one placement trains and another does not is worth its own cycle because it has now cost three images of one netlist and one of the other. Once a gap image trains and hands over, run the mode-0 exponent at gaps of 4, 8, 16, 32 and 64 against the no-gap reading of about 31 and 37 per cent on two lanes, with a mode-2 reading beside it for the residual. The residual with one write per word, the 106.19 MHz placement that reads nothing at any offset, the read path's 8 PCLK marginality, the read stream's frame, the state-4 hang in `S_RDW`, the write image's untimed boundary, the mid-calibration stall, the `D108` unused-pin contradiction and the `is_mipi` bug outside the DDR context remain open, `tinytang-abi16-open.bin` is still unidentified, the whole-top simulation stays on hold, and the user has deferred a capped legaliser budget and a PHY-only fuse reference.

#### Files Modified:

- docs/ddr3-open-flow.md

#### Status:

- Build: N/A
- Deployment: PASS
- User Test: N/A

---

## 3 COMMIT Unreleased 2026-10-30T21:56:21-07:00

#### Coming From:

Unreleased 1829ef5

#### Purpose:

Find what a placement changes when it turns a training image into one that hands over, so the DDR3 controller stops depending on luck.

#### Outcome:

The question moved twice and neither answer was the one the cycle started from. A hedge sweep of seeds 25 to 30 was launched first: seed 25 closed at `pclk` 100.40 MHz with 469 `DFFN` and 18 `DFFNS`, no LUT on a clock and all 306 tables equal (`.bin` SHA-256 `ddeaaf176f13f4bff44ff7e9d595583074db0713630532b2407463699e4fcffa`), seed 30 was refused at its timing gate, and seeds 26 to 29 were still routing when the cycle closed; seed 25 was loaded on the board and failed to train exactly as the others had, `error 3` at 390 trials with no write alignment and 3 CALIB pulses a lane, so the gap netlist stands at none of four placements while the netlist before it trained on two of three with the same training RTL. The first hypothesis was the untimed I/O boundary (TOOL-050), and `tools/bnd_delay.py` was written to measure it, a `--post-route` hook reporting `getNetinfoRouteDelay` from each DDR3 cell to its fabric sink and back; on four placements whose `pclk` reproduced their images exactly, inbound capture over 512 crossings gave medians of 1.926 and 1.728 ns for the two passing placements, 2.454 for the failing one of the same netlist and 2.163 for the failing gap placement, so the failing placement of one netlist is worse than both passing ones by 27 to 42 per cent at the median while the other failing placement sits between them, and route delay does not separate training from not training (TOOL-061). Reading the trainer then corrected two things this project had misread (TOOL-063): `error 3` is the write-alignment search failing and not framing, since 1 and 2 are the framing errors and every failing image reports 3, and the per-lane CALIB count is `lane_cal`, the index of the search's RCLKSEL sweep where the lane locked, so 3 against 7 is lock latency and not framing effort; the framing header also claims a rule the code does not implement, pin 0 being the unconditional reference and `tgt_w` never read. What the failing placement does instead is readable in the search's own checker: on seed 13 frame 0x27 held its pattern on 11 READs of 6,261, with its first failure at bank 0, row bit 1, burst 44, expecting `0x13` and finding all four lanes holding `6b 94 6b 94 6b 94 6b 94`, pins agreeing and odd pins the inverse of the even, the word a rotation of fill pattern 26, `0x5B`. That makes the failure functional rather than a marginal eye, and the attempt to name the source address ended in the instrument: the fill chooses one of thirty aperiodic necklaces by a fold of the address, so 16,384 locations share 30 patterns, `0x5B` covers 512 of them, and inside bank 0 row 1 alone bursts 28, 37, 95 and 102 all produce it, which means a failing search cannot say where its data came from and a wrong burst matches by accident about one time in thirty (TOOL-062). TOOL-061, TOOL-062 and TOOL-063 were added and `docs/ddr3-open-flow.md` gained the section. The board was restored to `tinytang-lora.bin` and answered core ID `0x54`, the diagnostic and sweep images were removed from the card, and every load was powered from the host's 5 V over USB-C OTG with the cooldown not recalled. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Give the fill's per-burst data enough distinguishing bits to name a location, as the memory test's `gen()` was given in TOOL-054, because until then neither a failing search nor a passing one can be trusted: 512 locations produce the same word and a wrong burst matches about one time in thirty. Then re-read a failing search's frame 0x27 and say which address the data came from, which is the question this cycle could not answer. The gap netlist's none-of-four against the pre-gap netlist's two-of-three is also worth settling, since the RTL that trains is byte-identical and the difference would have to come from synthesis, but three and four placements are too few to claim a rate difference. The gap has still never been measured, the residual with one write per word, the 106.19 MHz placement that reads nothing at any offset, the read path's 8 PCLK marginality, the read stream's frame, the state-4 hang in `S_RDW`, the write image's untimed boundary, the mid-calibration stall, the `D108` unused-pin contradiction and the `is_mipi` bug outside the DDR context remain open, `tinytang-abi16-open.bin` is still unidentified, the whole-top simulation stays on hold, and the user has deferred a capped legaliser budget and a PHY-only fuse reference.

#### Files Modified:

- docs/ddr3-open-flow.md
- tools/bnd_delay.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 4 COMMIT Unreleased 2026-10-30T22:01:49-07:00

#### Coming From:

Unreleased 9454209

#### Purpose:

Test the placement reading entry 3 committed by loading the last training candidate the hedge sweep produced, and correct the record if it does not hold.

#### Outcome:

It does not hold for the gap netlist, and the correction is the cycle's result. Seed 28 closed at `pclk` 100.37 MHz with 469 `DFFN` and 18 `DFFNS`, no LUT on a clock and all 306 tables equal (`.bin` SHA-256 `d357be25503e1322a953dde3c51f51cc20f6fbed175a68747b7271883bd12630`), and on the board it failed exactly as seeds 13, 16, 18 and 25 had: `error 3` after 390 trials, lanes locked `1111`, 3 CALIB pulses a lane, windows of 53, 57, 46 and 50 taps centred at 28, 30, 25 and 27. Five independent placements giving the same trial count, the same lock state and the same windows to the tap is not a lottery, and the netlist before the gap fails in a different mode when it fails at all, seed 6 taking 2,304 trials and leaving lane 3 unlocked. The cause had to be synthesis, and counting cells in the two netlists shows it: with `wr_core`'s source byte-identical, Yosys moved about 1,400 descriptions between types inside its cone, LUT3 from 6,597 to 5,906, LUT4 from 11,137 to 11,561, MUX2_LUT5 from 2,915 to 2,349 and DFF from 14,388 to 14,390, while the whole design lost 796 cells and gained 1,424 LUT4s, and the netlist closes lower at 100.4 to 102.5 MHz against 106 to 108. The gap's logic is therefore still not the cause, since it is inert during training, but the gap's change is, through a mapping every placement of this netlist inherits. Entry 3's placement framing is right for the pre-gap netlist and wrong for this one, and it is named as superseded here rather than rewritten. TOOL-064 records the determinism and the divergence, TOOL-060 is revised a third time so its capture reading points at TOOL-062 and TOOL-064 instead, and `docs/ddr3-open-flow.md` gained the paragraph. The board was restored to `tinytang-lora.bin` and answered core ID `0x54`, the seed-28 image was removed from the card, and every load was powered from the host's 5 V over USB-C OTG with the cooldown not recalled. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Measure the capture path in full rather than its route half only, since `IDES8_MEM`'s outputs and everything after them are untimed and a flatter mapping costs margin with no warning anywhere in the flow: extend `tools/bnd_delay.py` to add cell delay to the route delay it already reports, then run it on the gap netlist and the pre-gap netlist at the same seeds and see whether the lost margin is on that path. That decides whether the answer is to keep the training logic out of synthesis's reach, for example by making the gap a synthesis-time choice so the fill's mapping does not move, or to accept the slower mapping and buy the margin back. The gap has still never been measured, the residual with one write per word, the 106.19 MHz placement that reads nothing at any offset, the read path's 8 PCLK marginality, the read stream's frame, the state-4 hang in `S_RDW`, the write image's untimed boundary, the mid-calibration stall, the `D108` unused-pin contradiction and the `is_mipi` bug outside the DDR context remain open, `tinytang-abi16-open.bin` is still unidentified, the whole-top simulation stays on hold, and the user has deferred a capped legaliser budget and a PHY-only fuse reference.

#### Files Modified:

- docs/ddr3-open-flow.md

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 5 COMMIT Unreleased 2026-10-30T22:35:57-07:00

#### Coming From:

Unreleased e7b1e7b

#### Purpose:

Settle whether the gap netlist's deterministic training failure comes from the netlist or from the seed, with a matched pair, and hand the live state to the next agent when the session ended.

#### Outcome:

The matched pair was attempted and not obtained, and the cycle was stopped at the operator's direction for the night. The plan was to build the pre-gap netlist at a seed where the gap netlist closes and fails to train, which first had to avoid seed 4, already refused at 99.50 MHz in the earlier sweep, so seed 13 was chosen where the gap netlist closes at 102.48 MHz. That build failed its own gate: `pclk` reached 97.98 MHz against the 100 MHz constraint, nextpnr refused the design and no image was written, so the seed is good only for the gap netlist and the pair has to be made at another. Seeds 18 and 28, where the gap netlist closes at 101.72 and 100.37 MHz, were launched in parallel and were stopped in placement at the operator's direction when the session ended; their directories hold only a `nextpnr.log` each and no routed design. The pre-gap netlist used for this is synthesised from commit `a01b18c` into `/tmp/pre/ctrl.json` by the same Yosys command `tools/build_ddr3_ctrl.sh` runs, and the driver that places, packs with `--ddr3-context`, checks the image and writes the raw file is `build/gap/pre_seed.sh`; both are outside the repository, and `/tmp` will not survive a reboot, so the next session should regenerate the netlist from `a01b18c` rather than rely on them. Nothing in the repository changed in this cycle beyond project control. The board was not left as it is required to be: its FPGA answers core ID `0x02` on `/dev/ttyUSB1` at 2 Mbaud and the TinyTang console is not enumerated, so the desktop is not loaded and `tangload` cannot reach it until the board is power-cycled, after which `tinytang-lora.bin` must be loaded and `0x54` confirmed (PROT-002, BRD-002). The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Power-cycle the Tang first, confirm the TinyTang console enumerates as `ffff:5454` on `/dev/ttyACM0`, load `tinytang-lora.bin` and check it answers `0x54` before anything else, because the board is currently on a core that answers `0x02` and the operator's LoRa is down. Then finish the matched pair: regenerate the pre-gap netlist from commit `a01b18c` with the Yosys command in `tools/build_ddr3_ctrl.sh`, place it at seeds 18 and 28 where the gap netlist closes, pack it with `--ddr3-context`, write the raw image and load it — if the pre-gap netlist trains at a seed where the gap netlist fails, the netlist is conclusively the cause and the fix is to keep the fill's mapping stable, by making the gap a synthesis-time constant instead of a live input; if it also fails, the record needs a third correction and the placement reading returns. The image it produces is not checked against a vendor reference, because the committed vendor `probe.fs` was built from post-gap sources, so say that plainly when it is loaded. The gap has still never been measured, the residual with one write per word, the 106.19 MHz placement that reads nothing at any offset, the read path's 8 PCLK marginality, the read stream's frame, the state-4 hang in `S_RDW`, the write image's untimed boundary, the mid-calibration stall, the `D108` unused-pin contradiction and the `is_mipi` bug outside the DDR context remain open, `tinytang-abi16-open.bin` is still unidentified, the whole-top simulation stays on hold, and the user has deferred a capped legaliser budget and a PHY-only fuse reference.

#### Files Modified:

None.

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: N/A

---

## 6 COMMIT Unreleased 2026-11-22T10:29:23-07:00

#### Coming From:

Unreleased 0a53ff0

#### Purpose:

Bring the README's current state up to the DDR3 milestone recorded in this log, at the operator's request during a documentation pass across the TinyTang ecosystem.

#### Outcome:

The README's current state listed only two offline checks that never touch the Tang, written before the controller ran on the board. It now says, from entry 1's summary of the milestone, that the open-flow DDR3 image matches the vendor build on all 306 DDR3 tables, that the PHY initialises the device and reads its MPR pattern on all 32 DQ, and that the controller image trains at start-up, hands the bus to `ddr3_ctl` and tests the whole 1 GiB, and that the write path blocks the milestone, with the gap netlist failing its own write-alignment search where the netlist before it trains, as entries 2 to 5 record; it points to this log for the live state. The two offline checks are kept below it. Nothing was built or deployed. The core-syntax audit was run: `.ai/core.md` and `.ai/core-syntax.md` were re-read, `.ai/core.md` was confirmed unchanged, the complete `.ai/` diff was inspected and holds only this entry, and this entry was validated as number 6 of 100 with six canonical sections in order, a one-sentence Purpose, prose in Outcome and Next Steps, only eligible paths in Files Modified and allowed Status values.

#### Next Steps:

Entry 5's next steps stand: finish the matched pair that settles whether the gap netlist or the seed causes the training failure.

#### Files Modified:

- README.md

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 7 COMMIT Unreleased 2026-11-22T23:33:28-07:00

#### Coming From:

Unreleased 2dab51e

#### Purpose:

Finish the matched pair entry 5 left unmade, to settle whether the gap netlist's identical training failure belongs to its synthesis or to placement, and hand the result to the next agent.

#### Outcome:

The pair split one seed each way, and the deterministic-synthesis reading of entry 4 is withdrawn. The pre-gap netlist was resynthesised from commit `a01b18c`, whose synthesised sources differ from HEAD only in `fpga/ddr3_ctrl/ctrl_glue.v` and `ddr3_bist.v`, with every other source at HEAD and the Yosys command of `tools/build_ddr3_ctrl.sh`; it reproduced TOOL-064's cell counts exactly and passed the 469 `DFFN` and 18 `DFFNS` boundary check, and was placed at seeds 16, 18, 25 and 28, where the gap netlist closes and fails. Seed 28 was refused at `pclk` 90.50 MHz, and seeds 16, 18 and 25 closed at 100.57, 103.39 and 102.07 MHz with all 306 DDR3 tables equal to the vendor reference. The images were loaded to SRAM in one-wire mode with `openFPGALoader -c ft2232` and read with `tools/ddr3_write_probe.py --port /dev/ttyUSB1 --baud 2000000 ctrl`: seed 25 (`.fs` SHA-256 `9a0f836343cffc99f4b72c585760b465a6845c838b3de322e908a0fe3bc66a44`) trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane and handed over, on two loads, where the gap netlist fails, while seed 18 (`1251b81c9ef08aa7540d049e5138959b29986d60a9f69ff992576ddc44ad72ee`) failed exactly as the gap netlist does, `error 3` after 390 trials, lanes locked `1111`, 3 CALIB pulses a lane, windows within a tap of the gap netlist's, and its checker holding the pattern on 58 of 6,260 READs with every lane returning `a4 5b` repeated. The identical numbers are therefore what any failed write-alignment search reports and not a fingerprint of one netlist, the remaining difference is a rate of none of five placements against two of four that these samples cannot establish, and the pair could never have isolated the netlist, since placement depends on the netlist and the two differ by 796 cells, so an equal seed is not an equal placement. On seed 25 the memory test after hand-over failed almost every word on every lane at read offset 7, like TOOL-059's 106.19 MHz placement, and was not pursued. TOOL-064 was revised in place, TOOL-060 gained a fourth revision note, and `docs/ddr3-open-flow.md` gained the section The matched pair. Separately, the card's desktop set changed: `/root/cores/console138k` now holds one desktop, `tinytang.bin` at 4,558,518 bytes, answering `0x54`, with `tinytang-lora.bin` and `tinytang-abi16-open.bin` gone, and the operator reports the LoRa split resolved, so PROT-002 was revised and the desktop to restore is `tinytang.bin`. Two driver faults were met and fixed outside the repository: entry 5's `build/gap/pre_seed.sh` passed `-d gw5a` to `gowin_pack`, which refuses a netlist built for `GW5AST-138C`, and it now passes `$gowin_family`, with `build/gap/pre_pack.sh` packing an already routed seed; the netlist and seeds are in `build/gap/pre`, which is not tracked. Every load was powered from the host's 5 V over USB-C OTG and the cooldown was not recalled. The board was not restored: it was left in one-wire mode with the seed-25 pre-gap image in SRAM, because returning to the desktop needs a cold power-up into two-wire mode that the operator had not yet made when the cycle was handed off. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Have the operator cold power-up the Tang into two-wire mode, confirm the TinyTang console enumerates as `ffff:5454` on `/dev/ttyACM0`, and check that the desktop answers `0x54`, loading `tinytang.bin` with `tangload` if it does not. Then give `wr_core`'s fill per-burst data with enough distinguishing bits to name a location, as the memory test's `gen()` was given in TOOL-054, because until a burst can name its address neither a failing search's wrong word nor a passing search can be trusted; re-read a failing search's frame 0x27 on a failing placement of either netlist, seed 18 of the pre-gap netlist being one, and say which address the data came from. Whether the gap netlist trains less often than the pre-gap netlist is a rate question needing many more placements of each, not a matched seed. The gap has still never been measured, seed 25's near-total test failure after hand-over joins the residual with one write per word, the 106.19 MHz placement that reads nothing at any offset, the read path's 8 PCLK marginality, the read stream's frame, the state-4 hang in `S_RDW`, the write image's untimed boundary, the mid-calibration stall, the `D108` unused-pin contradiction and the `is_mipi` bug outside the DDR context as open faults, the whole-top simulation stays on hold, and the user has deferred a capped legaliser budget and a PHY-only fuse reference.

#### Files Modified:

- docs/ddr3-open-flow.md

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 8 COMMIT Unreleased 2026-11-23T21:19:44-07:00

#### Coming From:

Unreleased aae4515

#### Purpose:

Return to the last controller image known to work, find why the open flow's controller images pass or fail by placement, and fix the cause rather than screen seeds.

#### Outcome:

Entry 7's plan was set aside for this one. The baseline, commit 59443aa, was checked out as a detached worktree in `build/baseline` and rebuilt byte for byte to eb59ee08 (`.fs` SHA-256 `38e6c2430260e66e8c273b0e7d51a26474510b38068b11051452643e535acaad`), which is nextpnr's default seed and not seed 1 as earlier read. It trained `d 1 b 2` in 422 trials and ran the memory test clean warm, and clean again from a cold start, the Tang unplugged at 09:25 and powered at about 10:01. Every baseline placement trains the same way, but after hand-over only 3 of 8 placements ran the test clean, the post-baseline mask path (B1) 0 of 5 and B1 with DM tied low 0 of 1, while boundary pinning, boundary route delays, a bitstream round-trip through Apicula's `gowin_unpack`, building without LUT RAM, a tighter `pclk` constraint and a slower memory clock neither explained nor cured it, as TOOL-067 records. Loading failing images repeatedly showed the failures are deterministic to the bit, and because 59443aa's test data is linear in the address each first error names the faulty DRAM address pins, A5 on baseline seed 2 and A7, A11 and A14 on B1 seed 1 (TOOL-066). The cause is TOOL-065: the nextpnr fork's chipdb has timing for LUT4 and none for LUT1, LUT2 or LUT3, so every path through one of this netlist's 12,404 such cells was never timed, including the D input of every falling-edge boundary register and half of `ddr3_ctl`'s address bits. `tools/lut4ify.py` rewrites each as a LUT4 of the same function, verified on all 16 inputs of every cell, and fully timed the baseline closes `pclk` at 52.70 to 59.76 MHz and `core.rx.clk` at 43.5 to 47.6 MHz instead of the 100 to 108 MHz reported before, with `ddr3_ctl`'s command decision 7.49 ns over, `ddr3_bist`'s checker and log 6.70 ns over, training's slow paths up to 4.43 ns over, and `dfi_phy` and the boundary clean. `tools/ddr3_pin_boundary.py` and `tools/ddr3_pin_seed.sh`, which produced the pinning and seed results, are committed with it. TOOL-065, TOOL-066, TOOL-067 and DDR3-004, the last for the e-karge/gowin-ddr3 open-flow controller the user was told of, were added to `.ai/core-reference.md`, and TOOL-050 and TOOL-061 gained revision notes. Every load was made in one-wire mode with `openFPGALoader -c ft2232` and read with the probe at 2 Mbaud on `/dev/ttyUSB1`, powered from the host's 5 V over USB-C OTG; the first load after a cold power-up came up silent once and stuck in training once, each cured by reloading. The board was left in one-wire mode with the baseline default image in SRAM and the desktop not restored. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

The fix is in progress in the `build/baseline` worktree and is not yet committed: `ddr3_ctl.v` decides each command into a registered plan and updates its banks, timers and request FIFO from that plan, one command per two PCLK; `ddr3_bist.v` checks each word over three registered stages and compares a re-read's difference instead of its data; and `tools/sim_ddr3_ctrl.sh` drops the tRP and WRITE-to-READ mutants, which the two-PCLK command spacing makes invisible. All simulations pass. Build it through `tools/lut4ify.py` at several seeds, fix training's remaining slow paths if the design still does not close `pclk` at 100 MHz and `core.rx.clk` at 50 MHz fully timed, load only images that close, and expect every placement to run the memory test clean; then add LUT1 to LUT3 arcs to the fork's `gowin_arch_gen.py` in a separate build so `lut4ify` is no longer needed, carry the fixes onto main's post-baseline sources, and restore the desktop with a cold power-up into two-wire mode.

#### Files Modified:

- tools/lut4ify.py
- tools/ddr3_pin_boundary.py
- tools/ddr3_pin_seed.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 9 COMMIT Unreleased 2026-11-24T00:04:35-07:00

#### Coming From:

Unreleased b538390

#### Purpose:

Fix the controller logic that entry 8 found untimed and too slow, so that its memory test runs clean on every placement rather than on some.

#### Outcome:

The controller now passes on every placement tried. Main's controller and training sources, their generator, the build and simulation scripts and the probe were set back to the tested 59443aa baseline, withdrawing the B-series changes from `c65f546` onward, which never ran clean on the board and stay in history to be re-applied one at a time, and three fixes were made on that base. `ddr3_ctl.v` decides each command into a registered plan and updates its banks, timers and request FIFO from the plan, keeps its open-row table in registers, streams a same-row READ or WRITE one PCLK behind the last by a same-row bit set as each request is queued, and never issues a READ or WRITE two PCLK after the last, because the PHY returns such a READ as the bus between two bursts (TOOL-068). `ddr3_bist.v` checks each word over three registered stages, compares a re-read's difference in four registered quarters and writes each log entry a PCLK after judging it. `tb_ctrl.v` now fails any controller that issues the two-PCLK spacing, which the simulation's PHY model reads correctly and so missed twice, and `tools/sim_ddr3_ctrl.sh` drops the tRP and WRITE-to-READ mutants, which the plan's spacing makes invisible; every simulation passes. Two intermediate designs failed on the board identically on every placement: one command per two PCLK failed every odd in-order word, and streaming without the spacing rule failed 1,627 words a lane in 45 s, all random READs hitting an open row in another bank. The images were built with `tools/build_ddr3_ctrl.sh`, then `tools/lut4ify.py` on its `ctrl.json`, then `tools/ddr3_pin_seed.sh` at seeds 1 to 5 with `TINYVCMI_CTRL_JSON` set to the rewritten netlist and `TINYVCMI_PNR_EXTRA=--timing-allow-fail`; fully timed they close `pclk` at 74.17, 82.37, 79.74, 78.96 and 73.56 MHz, short of 100 with their worst paths in the training's `wr_core`, `core.rx.clk` at 42.90 to 46.60 MHz and `mclk` short on four, and all 306 DDR3 tables equal the vendor reference (seed 1 `.fs` SHA-256 `56de00d3294dca6886ebb787ce002bcb65c6c16d9f5683bf9d74fc6052cc4399`). Loaded in one-wire mode with `openFPGALoader -c ft2232`, each load confirmed `DONE`, every seed trained `error 0` to `d 1 b 2` in 422 trials and ran 81 passes of the 1 GiB test in 60 s, about 2.82e9 words checked, with no error on any lane, and the user accepted the result. One earlier load had failed with `JTAG init failed` while the previous image kept running and answered the same core ID, so a load is now accepted only when `openFPGALoader` reports `DONE`; every other load whose loader output was kept, all but the repeated-load fingerprints of TOOL-066, did. TOOL-068 was added to `.ai/core-reference.md` and TOOL-065 gained a revision note. The Tang was power-cycled once by the user's relay script during the cycle, about a second off, powered from the host's 5 V over USB-C OTG, and was left in one-wire mode with seed 5 in SRAM and the desktop not restored. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Close timing fully: pipeline the training's slow paths in `fpga/ddr3_write/wr_core.v` and the `mclk` read-burst toggles in the generated top until every clock meets its target with every path timed, then wire `tools/lut4ify.py` into `tools/build_ddr3_ctrl.sh` and drop `--timing-allow-fail`, and add LUT1 to LUT3 arcs to the nextpnr fork's `gowin_arch_gen.py` in a separate build so the rewrite is no longer needed. Confirm the margin on the board with a long soak, a cold start and the frequency sweep the user offered with the SDG1032X, after checking a clock-capable header pin and a safe 3.3 V hook-up. Then re-apply the B-series one change at a time on this base, the write mask path first, building each through the full timing check and testing every image on several placements, and restore the desktop with a cold power-up into two-wire mode.

#### Files Modified:

- fpga/ddr3_ctrl/ctrl_glue.v
- fpga/ddr3_ctrl/ddr3_bist.v
- fpga/ddr3_ctrl/ddr3_ctl.v
- fpga/ddr3_ctrl/dfi_phy.v
- fpga/ddr3_ctrl/tb_ctrl.v
- fpga/ddr3_ctrl/top.v
- fpga/ddr3_write/tb_wr.v
- fpga/ddr3_write/wr_core.v
- tools/build_ddr3_ctrl.sh
- tools/ddr3_write.py
- tools/ddr3_write_probe.py
- tools/sim_ddr3_ctrl.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 10 COMMIT Unreleased 2026-11-24T10:50:00-07:00

#### Coming From:

Unreleased 0d3bce3

#### Purpose:

Close the controller image's timing with every path timed, starting from a full list of failing endpoints, and checkpoint the work at the user's direction before the first image that meets timing exists.

#### Outcome:

The cycle began with entry 9's seed 1 (`.fs` SHA-256 `56de00d3294dca6886ebb787ce002bcb65c6c16d9f5683bf9d74fc6052cc4399`) loaded in one-wire mode as the first configuration after the user's cold power-up at 08:40, powered from the host's 5 V over USB-C OTG with the unpowered time before it not recalled: it trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane, handed over and ran 741 passes of the 1 GiB test in about 10 minutes with no error on any lane. Each JTAG load now takes about 3 min 50 s at 6 MHz or 2 MHz alike, a USB-latency limit that appeared with the host's reboot at 07:10; three loads were aborted as hangs before that was understood, leaving the FPGA erased and unconfigured, and the fourth completed with `DONE`. Because nextpnr reports one path per clock pair, `tools/ddr3_sta.py` was written to list every failing endpoint from a post-route dump (TOOL-065's revision note), and it showed that entry 9 misplaced the worst `pclk` paths: they were in `ddr3_ctl`'s decision, `hit` and timers, `ddr3_bist`'s `cmd_valid`, `rd_check`, `rd_align` and `wr_core`'s command FSM, while `core.rx.clk` failed almost entirely in `wr_core`'s link decoder. The fixes so far register the link's and sequencer's commands before `exec_cmd`, which the write-image bench shows as 15,308 READs where HEAD issues 15,320 and which a run with only `wr_core.v` at HEAD restores; make `ddr3_seq`'s `pass_now` from its registered parts a clock later; give `ddr3_ctl` registered per-bank zero flags for every timer, a parallel row compare for `hit`, per-bank timer updates and lookup arithmetic in place of carry chains; give `ddr3_bist` registered `a_last` and `r_last` flags, a `rroom` without an adder and one-hot log selects; pipeline `rd_check`'s `pos_range` by a PCLK and look up `ck_older`'s earlier patterns a stage early; register the read-burst edge ahead of the `mclk` toggle in `tools/ddr3_write.py`; and drive ctrl_glue's bus mux from seven `ctrl_own` copies instantiated as `DFF` primitives, because Yosys merged seven behavioural copies into one flop (TOOL-069). A one-stage pipeline of `rd_align`'s measurement was tried, failed `tools/sim_rd_align.sh` because `stream` and `dq_d` are timed against `dq_q`, and was reverted. Every simulation gate passes, `ddr3_ctl` and `ddr3_bist` carry simulation-only invariants that fail on any flag that disagrees with its compare, and the new `tools/sim_ddr3_lockstep.sh` runs both against commit `0d3bce3` for 4 and 3 million PCLK of random stimulus with no output differing, having first been shown to catch a planted timer error and a planted flag error. Built through `tools/lut4ify.py` with `--timing-allow-fail`, the first round of these fixes closed `core.rx.clk` at 62 to 66 MHz and `mclk` at 761 to 798 MHz with no failing endpoint and raised `pclk` from 73.6 to 82.4 MHz to 85.9 to 92.5 MHz on seeds 1, 3 and 5; the second round, with the `DFF` copies, the `ddr3_bist` flags, the timer rewrite and the `pos_range` pipeline, was still in placement when the user asked for this checkpoint, the `ck_older` change is in neither build, and no image of these sources was written for loading. The board was left in one-wire mode with entry 9's seed 1 in SRAM and the desktop not restored. TOOL-069 was added and TOOL-065 gained a revision note. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Read the second round's seeds with `tools/ddr3_sta.py`, then keep fixing the `pclk` endpoints that remain until every clock meets its target fully timed: `wr_core`'s command FSM into the generated top's `addr`, `ba` and command registers, the FIFO advance in `ddr3_ctl` whose 283-bit loads put long routes on `fq_n` and `nxt_v`, `rd_align`'s measurement without added latency, and whatever the second round leaves; check every change with the simulation gates and `tools/sim_ddr3_lockstep.sh`. Then wire `tools/lut4ify.py` into `tools/build_ddr3_ctrl.sh` and drop `--timing-allow-fail`, load only images that close, confirm on several placements with a long soak and a cold start, and only then take the frequency sweep, the LUT1 to LUT3 arcs in the fork's `gowin_arch_gen.py` (whose `ALU` arcs also omit `I2`, not yet checked against this design) and the B-series re-application, and restore the desktop with a cold power-up into two-wire mode.

#### Files Modified:

- fpga/ddr3_ctrl/ctrl_glue.v
- fpga/ddr3_ctrl/ddr3_bist.v
- fpga/ddr3_ctrl/ddr3_ctl.v
- fpga/ddr3_ctrl/tb_ctrl.v
- fpga/ddr3_ctrl/tb_lock_bist.v
- fpga/ddr3_ctrl/tb_lock_ctl.v
- fpga/ddr3_ctrl/top.v
- fpga/ddr3_write/rd_check.v
- fpga/ddr3_write/top.v
- fpga/ddr3_write/wr_core.v
- tools/ddr3_sta.py
- tools/ddr3_write.py
- tools/sim_ddr3_lockstep.sh

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 11 COMMIT Unreleased 2026-11-24T21:37:00-07:00

#### Coming From:

Unreleased d7f9f4a

#### Purpose:

Finish closing the controller image's timing at 100 MHz with every path timed, and confirm the closed image on the board.

#### Outcome:

The controller image now closes every clock with every path timed: round fourteen's seed 1 (`.fs` SHA-256 `56981a03543437999b7a63a7f16034038949a052db74d1eed59fe24bed2a3a0c`) meets `pclk` at 100.25 MHz, `core.rx.clk` at 62.84 MHz and `mclk` at 798.08 MHz with all 306 DDR3 tables equal to the vendor reference, and on the board it trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane, handed over and ran 734 passes of the 1 GiB test in 600 s with no error on any lane, loaded in one-wire mode with `openFPGALoader -c ft2232` reporting `DONE`, powered from the host's 5 V over USB-C OTG and warm, the board having been on since 08:40. Getting there needed the toolchain corrected as well as the design: the fork's chipdb generator, from upstream commit ccdc2f6f1, writes the LUT RAM's data-input setup arc as `DI[n` with no closing bracket, so nextpnr timed no path into a LUT RAM's data inputs and every earlier figure, the 96 to 99 MHz ones included, left them out (TOOL-070); at the user's direction a chipdb with that bracket and the LUT1 to LUT3 arcs of TOOL-065 was built beside a copy of the binary in `/home/vash/tools/nextpnr-tinyvcmi-arcs` by `tools/nextpnr_arcs.sh` from `tools/nextpnr_arcs.patch`, after the unpatched generator was shown to reproduce the installed chipdb byte for byte, and the installed toolchain and the fork were left untouched. The design changes, each with its source comment, make the training's address and bank a function of its one-hot state and step, since a DDR3 device reads them only with a command, with a simulation shadow of what `issue()` was given checked on every command; give the training's pauses one-hot return states, pipeline the fill data's word select, register its own word tests from `dq_q` a PCLK early, and give `rd_align` early compares (`PRE`), pre-rotation byte flags and registered `uniform`, `moved` and lock-count flags; in `ddr3_ctl` keep the FIFO entries' row and bank in registers and make the next PCLK's row compares from registers with the plan and the advances selecting last; and in `ddr3_bist` put the owed-read FIFO in LUT RAM, narrow `rcnt`, compare `d_same` per byte, mark a re-read's issue a PCLK later in log bit 37 and keep `a_last` and `r_last` without adders. Every simulation gate passes with the write image's counts unchanged at 808 ACTIVATE, 44,699 WRITE, 15,308 READ and 535 REFRESH and the sequencer's at 487 trials in 293,745 cycles, `tools/sim_ddr3_lockstep.sh` shows `ddr3_ctl` and `ddr3_bist` equal to commit `0d3bce3` on every output for millions of PCLK but log bit 37, a PCLK later as intended, `tb_align.v` now checks `rd_align` with `PRE` against itself without, and each new invariant was shown to fail on a planted error. Two tries were withdrawn: registering the memory test's write word put `gen()` behind the address adders, 4.7 ns over, and per-entry head compares in `ddr3_ctl` lowered the median seed. Placement refused up to five seeds of seven at 24 per cent utilisation until `--placer-heap-beta 0.7` (TOOL-071), and a delay-driven mapping, `abc9 -W 3000 -D 9000`, gave the closing seed where the default mapping did not (TOOL-072), with one netlist's seeds spreading about 10 MHz; `tools/ddr3_ctrl_sweep.sh` builds that way and `tools/ddr3_sta.py` now times block RAM outputs. A 96.14 MHz image (`77d2bb48101da99e7931d3dc512e7719f1909ac05d6290215d576fb59bf7cdc2`) had already trained the same way and run 744 passes clean. Two things are open: `tools/ddr3_sta.py` still reports 32 `pclk` endpoints failing on the closed image, the worst `ddr3_ctl`'s `m_n_r` by 1.50 ns, where nextpnr times the same registers inside the period, and the committed sweep script was regenerating the closed image from these sources to confirm it byte for byte when this entry was written. The board was left in one-wire mode with the closed image in SRAM and the desktop not restored. TOOL-070, TOOL-071 and TOOL-072 were added and TOOL-065 gained a revision note. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Confirm that `tools/ddr3_ctrl_sweep.sh` regenerated the closed image byte for byte, and find whether `tools/ddr3_sta.py` or nextpnr is right about `m_n_r`'s 32 endpoints, fixing whichever is wrong. Then qualify the closed image on the board with a cold start, which needs the user to leave the Tang unpowered and bring it up in one-wire mode, and with the frequency sweep the user offered with the SDG1032X after a clock-capable header pin and a safe 3.3 V hook-up are confirmed; build more seeds to learn how often the image closes, and fold the delay-driven mapping, the density setting and the patched nextpnr into `tools/build_ddr3_ctrl.sh` so that it refuses any image that does not close, dropping `--timing-allow-fail`. With the user's approval, commit `tools/nextpnr_arcs.patch` to the aquasock fork and report both generator faults upstream. After that, re-apply the B-series one change at a time on this base, the write mask path first, and restore the desktop with a cold power-up into two-wire mode.

#### Files Modified:

- fpga/ddr3_ctrl/ddr3_bist.v
- fpga/ddr3_ctrl/ddr3_ctl.v
- fpga/ddr3_ctrl/tb_lock_bist.v
- fpga/ddr3_write/rd_align.v
- fpga/ddr3_write/rd_check.v
- fpga/ddr3_write/tb_align.v
- fpga/ddr3_write/wr_core.v
- tools/ddr3_ctrl_sweep.sh
- tools/ddr3_sta.py
- tools/nextpnr_arcs.patch
- tools/nextpnr_arcs.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 12 COMMIT Unreleased 2026-11-24T23:08:00-07:00

#### Coming From:

Unreleased b65d5f8

#### Purpose:

Confirm that the 100 MHz controller image reproduces from the repository, measure how often its netlist closes across seeds, and qualify it from a cold start.

#### Outcome:

The closed image reproduces and runs from cold. `tools/ddr3_ctrl_sweep.sh`, run as committed with the patched nextpnr, regenerated seed 1's netlist and its image byte for byte (`.fs` SHA-256 `56981a03543437999b7a63a7f16034038949a052db74d1eed59fe24bed2a3a0c`). Twelve further seeds of the same netlist and settings, 6 to 17, closed `pclk` at 87.89 to 97.14 MHz and none at 100, so over seventeen seeds the median is 93.11 MHz, the mean 93.60 MHz with a standard deviation of 3.30 MHz, and one seed in seventeen closes; `core.rx.clk` passed on all, and `mclk` on all at as little as 402.74 MHz. Their critical paths were `ddr3_ctl`'s `m_n_r` from the FIFO read pointer on five seeds, `wr_core`'s pause bookkeeping (`wcount`, `wnx`, `we_n`) on four, `rd_check` on two and `ddr3_bist`'s `rcnt` enable on one, and the user chose to leave the closure's robustness, and the frequency sweep, until there is another reason to build. For the cold start the user left the Tang unpowered for over 40 minutes and brought it up in one-wire mode at 22:50:33, powered from the host's 5 V over USB-C OTG; the closed image, the first configuration since power-up, was loaded with `openFPGALoader -c ft2232` reporting `DONE` at 22:54:55, trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane on the first attempt, handed over and ran 734 passes of the 1 GiB test in 600 s with no error on any lane. Cold, the DLL's STEP read `0x2c` against `0x2b` warm, and lane 0 trained to RCLKSEL 4 with 39 passing taps centred at tap 21 against RCLKSEL 5 with 54 centred at 29 warm, the narrowest window of the four. With this the first milestone's evidence is complete: an open-flow DDR3 controller that meets 100 MHz with every path timed, trains itself and tests the whole array cleanly warm and cold; no release was cut, the user not having asked for one and `.ai/core.md`'s Releasing section being empty. The board was left in one-wire mode with the closed image in SRAM and the desktop not restored. TOOL-072 gained a revision note. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

The next milestone is the AE350 running code from DDR3: re-apply the write mask path (B1) on this base first, one change at a time and checked with the simulation gates and `tools/sim_ddr3_lockstep.sh`, then bridge the AE350's 64-bit RAM AHB port to the controller's 256-bit port so the array is the CPU's main memory at `0x80000000`, and prove it from the CPU side by loading a program over the PROT-001 path and running a memory test and a miss-cost measurement against AE350-003. Images are built with `tools/ddr3_ctrl_sweep.sh` and loaded only if they close; whether `tools/ddr3_sta.py` or nextpnr is right about `m_n_r`, making closure robust across seeds, folding the build settings into `tools/build_ddr3_ctrl.sh`, the frequency sweep and committing `tools/nextpnr_arcs.patch` to the aquasock fork with an upstream report wait for the user, as does any release. Restore the desktop with a cold power-up into two-wire mode when the board is next needed for it.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 13 VERSION v0.1.0 2026-11-24T23:29:32-07:00

#### Coming From:

Unreleased 554aba8

#### Purpose:

Release TinyVCMI 0.1.0, the open-flow DDR3-800 milestone, at the user's direction and on terms the agent chose because `.ai/core.md`'s Releasing section is empty.

#### Outcome:

Version 0.1.0 marks the first milestone: the Tang Console 138K's 1 GiB of DDR3 at DDR3-800 with the DLL on, from a bitstream built only by Yosys, nextpnr-himbaechel and Apicula through the GW5AST-138's hard `DDRDLL`, `DQS`, `OSER8_MEM` and `IDES8_MEM`, with this project's own controller and training, every path timed at 100 MHz and the whole array tested clean warm and cold, as entries 11 and 12 record. The release is the annotated git tag `v0.1.0` on the commit carrying this entry, pushed to aquasock/TinyVCMI, and a GitHub release of the same name whose notes state what is proven and its limits and whose assets are the closed image as `tinyvcmi-ddr3-ctrl-v0.1.0.fs` (SHA-256 `56981a03543437999b7a63a7f16034038949a052db74d1eed59fe24bed2a3a0c`), the same image in TinyTang's packing as `tinyvcmi-ddr3-ctrl-v0.1.0.bin` (`88232771331c8759ab36ca40b6171d928112994dfb00c8e00e590b225603f8bd`) and their `SHA256SUMS`; no vendor output and no chipdb are shipped, the chipdb being reproduced by `tools/nextpnr_arcs.sh`. The README's current state now describes the milestone. Before the release the user asked whether anyone had done this before, and a web search, recorded in DDR3-005 with DDR3-004 revised, found open-flow DDR3 with an open controller on Lattice ECP5 for years and e-karge/gowin-ddr3's DLL-off 200 MT/s design on this board, but no public open-flow Gowin design through the hard DDR3 primitives or at DDR3-800, so the release claims the first known, not the first. `tools/ddr3_ctrl_sweep.sh` now recognises a `tools/nextpnr_arcs.sh` build by the chipdb beside its binary rather than by its path, and the patched toolchain directory was regenerated by that script, reproducing the same chipdb (`ec0b7e93f94bdd93...`). Nothing was rebuilt or loaded; the board stays in one-wire mode with the closed image in SRAM and the desktop not restored. `.ai/core.md` was not changed: the user will write its Releasing section from what was done here. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Entry 12's next steps stand for 0.2.0, the AE350 running code from DDR3: the write mask path first, then the AE350's RAM AHB port bridged to the controller and proven from the CPU side; the user's own work on VCMI proceeds alongside. The user is to fill `.ai/core.md`'s Releasing section.

#### Files Modified:

- README.md
- tools/ddr3_ctrl_sweep.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 14 COMMIT Unreleased 2026-11-25T00:58:51-07:00

#### Coming From:

v0.1.0 88f1e2d

#### Purpose:

Re-apply the write mask path on the 100 MHz controller and prove on the board that masked bytes keep what they held, as the first step toward the AE350 running code from DDR3.

#### Outcome:

The controller now writes under a byte mask, and on the board every masked byte kept its old value and every unmasked byte took the new one. `ddr3_ctl` takes a 32-bit `cmd_wmask` beside `cmd_wdata`, where bit 4b + l suppresses beat b of lane l, and carries it through its FIFO, `nxt`, `cur` and the write holds beside the data to `dfi_wrmask`; `dfi_phy` turns it into each lane's eight DM beats with the same delay line and write-alignment shift as the data, `ctrl_glue` drives the DM pads from it only while the controller owns the bus, the training writing every byte, and `tools/ddr3_write.py` generates `top.v`'s DM boundary from it, so the boundary check in `tools/build_ddr3_ctrl.sh` now expects 469 `DFFN` and 18 `DFFNS`. `ddr3_bist` gains a masked pass, on with its `MASKPASS` parameter: after the full write it rewrites every word with the generator's exact inverse, `gen(a, s ^ 0x5e6cfce7)`, which the generator's linearity makes `~gen(a, s)`, under a mask drawn from the generator at seed `s ^ 0x7f4a7c15`, and the reads expect the merge, so a byte the mask gets wrong fails in all eight bits; its states 7 and 8 are named in `tools/ddr3_write_probe.py`'s report. `tb_ctrl.v`'s memory model now honours DM with the same shift as the data, its write fault moved to after word 100's masked write, and `tools/sim_ddr3_ctrl.sh` passes with 131,072 bytes masked and fails, as it must, the three new mutants that ignore DM, apply it a beat late or apply it on the next lane, beside the three old ones. `tools/sim_ddr3_lockstep.sh` shows `ddr3_ctl` with its mask tied low and `ddr3_bist` with `MASKPASS` 0 equal to commit `0d3bce3` on every output, and a second `ddr3_ctl` given each request's mask as a slice of its own data kept that slice equal to its DFI data over 286,395 WRITEs, a check shown to fail when the hold took its mask from `nxt` instead of `cur`. The write image's sources and generated top level are unchanged, as `tools/ddr3_write.py --check` confirmed, so its gates were not rerun. Sixteen seeds built with `tools/ddr3_ctrl_sweep.sh` and the patched nextpnr, the user making 16 parallel builds the hard limit, and four closed every clock with every path timed against one in seventeen before, a difference within one netlist's seed spread: seed 3 at `pclk` 101.04, `mclk` 761.03 and `core.rx.clk` 59.79 MHz (`.fs` SHA-256 `9add97135331a6589bde503a551807bf36ff86df3bcb027847fa56bb73f7305f`), seed 4 (`b065ff3f17bdce8c84f1216645e8103a50785e07434bbd8be6f89be3a0c660ab`), seed 7 (`44d1b9f8945a710ce948c04cfb8a1183406391c1362fc2e7c43a8bacdac5224d`) and seed 15 (`506e791791bdcdd180f63bbb6bab796d6bbbab2c104a06f128a8886485cba983`), each with all 306 DDR3 tables equal to the vendor reference and the boundary on the CLKDIV. The user gave standing permission to deploy to the Tang and use the relay power cycle at will, warning that an ESP32 shares the tty ports, so the probe now addresses the Tang's UART by `/dev/serial/by-id/usb-SIPEED_USB_Debugger_2025041420-if01-port0`. Seed 3, loaded warm in one-wire mode with `openFPGALoader -c ft2232` reporting `DONE` at 00:45:31, trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane, handed over and ran 507 passes of the 1 GiB test with its masked pass in 600 s with no error on any lane and no failing word on any DQ; the first status showed 67,108,864 words written before the first read, the full write and the masked write, and the probe's samples found the masked write in 174 of 570, as often as the plain write. The fewer passes than entry 11's 734 are the masked pass's extra write, and the 32-bit written and checked counters saturate within the soak. The user chose not to cut 0.2.0 yet. The board was left in one-wire mode with seed 3's image in SRAM and the desktop not restored. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Bridge the AE350's 64-bit RAM AHB port to the controller's 256-bit port with byte masks, so that the array is the CPU's main memory at `0x80000000`, and prove it from the CPU side by loading a program over the PROT-001 path and running a memory test and a miss-cost measurement against AE350-003. Whether `tools/ddr3_sta.py` or nextpnr is right about `m_n_r`, robust closure, folding the build settings into `tools/build_ddr3_ctrl.sh`, the frequency sweep, committing `tools/nextpnr_arcs.patch` to the aquasock fork with an upstream report, and any release wait for the user. Restore the desktop with a cold power-up into two-wire mode when the board is next needed for it.

#### Files Modified:

- fpga/ddr3_ctrl/ctrl_glue.v
- fpga/ddr3_ctrl/ddr3_bist.v
- fpga/ddr3_ctrl/ddr3_ctl.v
- fpga/ddr3_ctrl/dfi_phy.v
- fpga/ddr3_ctrl/tb_ctrl.v
- fpga/ddr3_ctrl/tb_lock_bist.v
- fpga/ddr3_ctrl/tb_lock_ctl.v
- fpga/ddr3_ctrl/top.v
- tools/build_ddr3_ctrl.sh
- tools/ddr3_write.py
- tools/ddr3_write_probe.py
- tools/sim_ddr3_ctrl.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 15 COMMIT Unreleased 2026-11-25T02:16:48-07:00

#### Coming From:

v0.1.0 83a739a

#### Purpose:

Make the 1 GiB DDR3 the AE350's main memory by bringing TinyNES's AE350 system into this repository behind a new AHB-to-DDR3 bridge, with the UART handed from the DDR3 diagnostics to the AE350, stopping for an agent handoff at the user's direction once the first trial builds had run.

#### Outcome:

The AE350 image's sources are complete and pass simulation, and two trial builds have run, but no image has yet met timing and nothing has been loaded. Entries 12 to 14 put main memory at `0x80000000`, which is the A25's reset vector on the ROM port (AE350-001); main memory is at `0x40000000`, and because the RAM port is proven only from `0x40000000` to `0x7fffffff` (TinyNES DEV-011), the boot ROM's 64 KiB of block RAM sits at `0x7fff0000` and the DDR3 serves `0x40000000` to `0x7ffeffff`, 1 GiB less 64 KiB. New in `fpga/ae350_ddr3`: `ahb_ddr3.v`, the bridge, whose bus half takes `ahb_ram`'s one-at-a-time 64-bit transfers, answers a cache-line fill's other three doublewords from a one-line buffer, sends each write as one masked DDR3 write of its own lanes (mask bit k is the line's byte k) merged into the buffer on a hit, acknowledges writes at once, and crosses to its PCLK half by a toggle handshake, the PCLK half driving `ddr3_ctl`'s request port, which serves requests strictly in order; `ae350_sys.sv`, TinyNES f0f8501's `ae350_soc.sv` with the SDRAM, video, audio, pads and link removed, its NOBOOT report kept, ID `TV01`, held in reset until `run`; `ahb_ram.sv` with the DDR3 window; and TinyNES's `ahb_boot_rom.sv` and `exts_uart.sv` unchanged. `ctrl_glue` gains a `CPU` parameter and a second client port, `x_`, muxed onto `ddr3_ctl`; command `0x3C 0x50` hands the controller to it for good with the test held in reset, raises `cpu_run` 2^20 `sys_clk` later so `wr_core`'s reply leaves the pin first, and shows the hand-over in status bit 0; with `CPU` 0 the mux folds away, so the controller image only gains tied-off ports. `tools/ddr3_write.py` generates `fpga/ae350_ddr3/top.v`, `top.cst` and `open.sdc` as a third variant: the CPU PLL at `PLL_R[0]` (750 MHz core on CLKOUT1, 75 MHz `bus_clk` on CLKOUT0), the system as instance `soc`, the bridge's PCLK half as `xport` beside the controller, a UART mux on `cpu_run`, and `bus_clk` constrained to 13.333 ns. `firmware/` is TinyNES's boot ROM renamed to TinyVCMI (`tv_`, `tinyvcmi.h`): it tests the block RAM and the DDR3's lanes and address lines with the caches off and on, runs cached 64 KiB pattern tests at the bottom of the DDR3 and just below the block RAM, prints `TinyVCMI DDR3 OK 1024M-64K` and `TinyVCMI LOAD`, and keeps TinyNES's loader and magic; it builds with the xpack GCC under `-Werror`. `tools/ddr3_write_probe.py handover [--soak S] [--listen S]` sends the hand-over and prints the AE350's UART. The repository is now GPL-3.0-only (`LICENSE`, README), which the user chose after VCMI was confirmed GPL-2.0-or-later and its bundled FuzzyLite GPL-3.0. Gates: `tools/sim_ae350_ddr3.sh` drives `ahb_ram` and the bridge with a pipelined AHB master against a behavioural request port at 74.99 and 100.14 MHz and passes 33,730 reads and 29,939 writes, 8,063 WRAP4 bursts and 520 refusals, 19,090 of 31,474 DDR3 reads from the line buffer, while a mask on the wrong doubleword and an unmerged buffer each fail with thousands of errors; `tools/sim_ddr3_ctrl.sh` gains a run in which the hand-over gives the CPU port the real controller and PHY, and it wrote 1,280 words, masked and plain, and read 598 back with none wrong, every earlier run and mutant unchanged; `tools/sim_ddr3_lockstep.sh` still matches commit `0d3bce3`; `tools/ddr3_write.py --check` passes for all three images. The boundary check moved into `tools/ddr3_boundary_check.py`, and `tools/ddr3_pin_seed.sh` takes `TINYVCMI_CST`. `tools/ae350_ddr3_sweep.sh` builds the image as `tools/ddr3_ctrl_sweep.sh` builds the controller, with `NPNR_GOWIN_CLK_FIRST=bus_clk` checked in each log (DEV-016). The first trial, seed 1, used 26 per cent of the LUTs, 24 per cent of the flip-flops and 52 block RAMs, with the boundary intact and all 306 DDR3 tables equal to the vendor reference, but reached `bus_clk` 37.43 MHz and `pclk` 91.69 MHz: the placer had pulled `ahb_ram`, the UART registers and the bridge to the left beside `ddr3_ctl`, while the AE350 macro is fixed at X159 Y0, so the EXTS paths, which pass through the macro combinationally from `EXTS_HREADYIN` to `EXTS_HSEL`, spent 23 ns crossing the chip and back. The bridge was then split into its two clock halves, with only the handshake's registers between them, and `tools/ae350_place.py`, a `--pre-place` script, keeps every cell under `soc`, every cell clocked by `bus_clk` and the logic feeding only those within X105 to 181, Y0 to 50 (5,329 cells; block RAM rows at y 9, 27 and 45). The second trial, seed 1 (`.fs` SHA-256 `a84ea7d096f5ae95ecc7ec48e3c3372a054e9f00e439376ef1ffba5d552f11d6`), reached `bus_clk` 68.92 MHz, `pclk` 94.49 MHz, `core.rx.clk` 58.61 MHz and `mclk` 548.55 MHz, all tables again equal. Its `bus_clk` critical path starts at the system's reset register and runs through a register's asynchronous clear-to-Q arc (1.43 ns) before 9.2 ns of `ahb_ram` and bridge logic, now placed beside the macro; measured from that register's clock instead the path would be about 9.5 ns. Its `pclk` path runs from `ddr3_ctl`'s FIFO read pointer to `wr_core`'s status frame. The board still holds entry 14's seed 3 image in one-wire mode, the desktop not restored. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Close the AE350 image's timing, then load it. For `bus_clk`, find whether nextpnr's asynchronous clear-to-Q arc belongs in the path at all, the reset being released once while the bus is idle; if it does, register or synchronously release the resets that reach `ahb_ram` and the bridge, then shorten the remaining `ahb_ram` to bridge logic. For `pclk`, see whether the CPU port's mux in `ctrl_glue` or the new placement lengthened the controller's paths, or whether this is the usual seed spread, which a 16-seed `tools/ae350_ddr3_sweep.sh` run, the user's limit, will show. Load a closing image with `openFPGALoader -c ft2232`, address the UART as `/dev/serial/by-id/usb-SIPEED_USB_Debugger_2025041420-if01-port0` because an ESP32 shares the tty ports, check training and a soak with `tools/ddr3_write_probe.py ctrl`, then `handover --soak 60 --listen 15` and expect the boot ROM's `TinyVCMI DDR3 OK` and `LOAD` lines, or NOBOOT counts if the A25 does not start. The user has given standing permission to deploy and to use the relay power cycle. Then entry 16: load a full-array memory test and the miss-latency measurement over the loader, adapting TinyNES's `tools/load_ae350.py` to the DDR3 window, and compare with AE350-003's 570 cycles. The user is not cutting 0.2.0 yet. Robust closure, the STA disagreement on `m_n_r`, folding the settings into `tools/build_ddr3_ctrl.sh`, the frequency sweep and the nextpnr patch's upstream report still wait for the user.

#### Files Modified:

- LICENSE
- README.md
- firmware/boot/Makefile
- firmware/boot/crt0.S
- firmware/boot/link.ld
- firmware/boot/load.c
- firmware/boot/load.h
- firmware/boot/main.c
- firmware/common/memtest.c
- firmware/common/memtest.h
- firmware/common/uart.c
- firmware/common/uart.h
- firmware/include/tinyvcmi.h
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ahb_boot_rom.sv
- fpga/ae350_ddr3/ahb_ddr3.v
- fpga/ae350_ddr3/ahb_ram.sv
- fpga/ae350_ddr3/exts_uart.sv
- fpga/ae350_ddr3/open.sdc
- fpga/ae350_ddr3/tb_ahb_ddr3.v
- fpga/ae350_ddr3/top.cst
- fpga/ae350_ddr3/top.v
- fpga/ddr3_ctrl/ctrl_glue.v
- fpga/ddr3_ctrl/tb_ctrl.v
- fpga/ddr3_ctrl/top.v
- tools/ae350_ddr3_sweep.sh
- tools/ae350_place.py
- tools/build_ddr3_ctrl.sh
- tools/ddr3_boundary_check.py
- tools/ddr3_pin_seed.sh
- tools/ddr3_write.py
- tools/ddr3_write_probe.py
- tools/sim_ae350_ddr3.sh
- tools/sim_ddr3_ctrl.sh

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 16 COMMIT Unreleased 2026-11-25T11:13:34-07:00

#### Coming From:

v0.1.0 8a8f647

#### Purpose:

Close the AE350 image's timing on every clock and load it, so that the A25 boots and tests the DDR3 as its main memory on the board.

#### Outcome:

The AE350 image closes every clock with every path timed and the A25 runs from the DDR3, first configuration after a cold power-up. Entry 15's `bus_clk` critical path began at `ae350_sys`'s reset flop and ran through the asynchronous CLEAR of `ahb_ram`'s `sd_addr` and its 1.43 ns clear-to-Q arc before the bridge's line-buffer compare (TOOL-073), so every fabric register on `bus_clk` in `ae350_sys`, `ahb_ram`, the bridge's bus half, `ahb_boot_rom` and `exts_uart` now takes `resetn` synchronously, the reset generator keeping its asynchronous assert and synchronous release; under `soc` the netlist's 975 `DFFCE` and 13 `DFFPE` became `DFFRE` and `DFFSE`. Fifteen seeds of that netlist, built with `tools/ae350_ddr3_sweep.sh` and the patched nextpnr, closed `bus_clk` at 84.18 to 94.12 MHz against 75, but `pclk` at 84.90 to 97.68 MHz, median 92.22, with nine failing on `ddr3_ctl`'s `m_n_r` from the FIFO read pointer `fq_r` and three on `cmd_ready` decoded from `fq_n` into the requesters' enables, none on the bridge or the CPU port; seed 14 was stopped after about 70 minutes of routing once its netlist was superseded. At the user's choice the path was fixed rather than screened: `ddr3_ctl` now keeps the FIFO head's `{row, bank}` in a register, `head_br`, loaded at every edge with the entry `fq_r` will point to or the request written there at that edge, and registers `cmd_ready` from `fq_n`'s next value, each with a simulation invariant that failed on a planted mutant, the bypass removed and the ready made from the current count, the latter also as a lockstep mismatch on `ready`. Every gate passed: `tools/sim_ae350_ddr3.sh` with the counts and mutant failures of entry 15, `tools/sim_ddr3_ctrl.sh` with every mutant and the CPU port's 1,280 WRITEs and 598 READs with none wrong, `tools/sim_ddr3_lockstep.sh` equal to commit `0d3bce3` on every output, and `tools/ddr3_write.py --check`. Thirty-two seeds of the new netlist closed `pclk` at 87.56 to 100.28 MHz, median 96.41 (TOOL-072's revision note), with no single path dominating the failures, and `bus_clk` at 82.73 to 95.22 MHz; seed 25 closed every clock, `pclk` 100.28, `bus_clk` 84.72, `core.rx.clk` 62.54 and `mclk` 798.08 MHz, with all 306 DDR3 tables equal to the vendor reference, the boundary at 469 `DFFN` and 18 `DFFNS` on the CLKDIV and `bus_clk` routed first (`.fs` SHA-256 `eb66c7aa2cfc6be19621407dc991073747f46b5933b9c9f43207f4ff748bb861`). The Tang had been off overnight; the user powered it on in one-wire mode at about 11:02, from the host's 5 V over USB-C OTG, because the relay script does not work on the first power-up from fully off, and seed 25 was loaded with `openFPGALoader -c ft2232` from 11:02:56 to 11:07:02 as the first configuration. The loader's closing line, where `DONE` is printed, was dropped by the agent's output filter, so the load was not confirmed by `DONE`; it was not repeated so as to keep the cold result, and the image's identity rests on the trained controller and the TinyVCMI boot ROM answering. It trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane, STEP `0x2b`, and its memory test ran with no lane error; `tools/ddr3_write_probe.py handover --soak 60 --listen 15`, which refuses to hand over unless the 60 s soak is clean, handed over, its soak summary line lost to the same filter, and the A25 printed `TinyVCMI AE350 C OK UNC=0491d418 CAC=001f6cbc`, `TinyVCMI DDR3 OK 1024M-64K CAC=0097997e` and `TinyVCMI LOAD` once a second, the boot ROM's block RAM, lane, address-line and cached pattern tests of the DDR3 all passing. The probe's `handover` asked for a status frame after listening, which the AE350's UART cannot answer, and now returns instead. The user did not test the board, accepted the agent's report, and set VCMI on HDMI as the proof that counts. The `ddr3_ctl` change also reaches the controller image of `fpga/ddr3_ctrl`, whose simulations pass but which was not rebuilt. The board was left in one-wire mode with seed 25 in SRAM and the boot ROM waiting for a program, the desktop not restored. TOOL-073 was added and TOOL-072 gained a revision note. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Load a full-array memory test and the miss-latency measurement over the boot ROM's loader, adapting TinyNES's `tools/load_ae350.py` to the DDR3 window, and compare the miss cost with AE350-003's 570 cycles; and confirm every load by `DONE` in the loader's unfiltered output. Then move toward the user's acceptance test, VCMI visibly running on HDMI, which needs a video path from the DDR3 (VIDEO-001, VIDEO-002) and the TinyTang link. If a later netlist closes `pclk` on too few seeds, the most frequent remaining paths are `ddr3_bist`'s retry and log decisions, then `rd_check`. Robust closure, the STA disagreement on `m_n_r`, folding the settings into `tools/build_ddr3_ctrl.sh`, rebuilding the controller image with the new `ddr3_ctl`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release wait for the user.

#### Files Modified:

- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ahb_boot_rom.sv
- fpga/ae350_ddr3/ahb_ddr3.v
- fpga/ae350_ddr3/ahb_ram.sv
- fpga/ae350_ddr3/exts_uart.sv
- fpga/ddr3_ctrl/ddr3_ctl.v
- tools/ddr3_write_probe.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 17 COMMIT Unreleased 2026-11-25T11:27:09-07:00

#### Coming From:

v0.1.0 c049c6c

#### Purpose:

Prove the DDR3 from the A25's side with a loaded program that tests the whole array and measures what a cache miss costs, for comparison with AE350-003.

#### Outcome:

Every word of the array the A25 can be given passed and a miss costs 503 cycles. TinyNES's runtime came across as `firmware/rt` (`crt0.S`, `syscalls.c`, `link.ld`, `rt.mk`, `include/sys/dirent.h`, renamed to `tv_` and linked for the DDR3 from `0x40000000` to the block RAM at `0x7fff0000`, which holds the stack), `tinyvcmi.h` gained `tv_cycles64`, and TinyNES's `tools/load_ae350.py` became TinyVCMI's without its file service and link mode, defaulting to the Tang's UART by its `/dev/serial/by-id` path and discarding what arrives in its first second, because the boot ROM's text from while the port was closed arrives behind the open and the first run printed about 70 stale banners between `loaded` and `RUN`, where a stale `BAD` line would have failed a good run. `firmware/apps/ddr3_test` measures by Tang-PSX's memlat method, dependent loads along a random cycle of 32-byte lines (Sattolo), streamed loads and stored lines, then runs `tv_test_words` from the first MiB after the program to `0x7fff0000`, 1,022 MiB, a hashed address pattern and its inverse under two seeds, cached, with the D-cache written back and invalidated before each read; it builds under `-Werror`. On the board, entry 16's seed 25 image still in SRAM and the boot ROM at `LOAD`, it loaded 48,188 bytes in 0.35 s and reported, in core cycles, 3.2 for dependent loads within 16 KiB, 499.8, 503.0 and 503.1 over 256 KiB, 4 MiB and 64 MiB, 477.2 per streamed line and 662.6 per stored line with write-back, against Tang-PSX's 3.2, 568 and 570, 552 and 637 (AE350-004), then both seeds' passes with 0 failures in 102,950 ms each, `TinyVCMI DDR3 FULL OK 1022 MiB` and exit 0. Run again from the rebooted ROM with the loader's fix, it gave no stale text and the same figures to the tenth of a cycle with 0 failures. AE350-004 was added and BRD-001 gained a revision note. The board was left in one-wire mode with seed 25 in SRAM and the boot ROM waiting for a program, the desktop not restored; the user takes the agent's word for this result, VCMI on HDMI being their test. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Work toward the user's acceptance test, VCMI visibly running on HDMI. That needs an 800x600 video path scanning a framebuffer out of the DDR3 beside the CPU's traffic (VIDEO-001, VIDEO-002), which means a second client on `ddr3_ctl` with priority for scanout and an HDMI encoder in this open flow, the TinyTang link and input for keyboard and mouse (INPUT-002), and the VCMI port itself, starting from the source inventory GAP-004 asks for and the runtime's file and thread needs, with GAP-003's memory budget measured as subsets run. A first cycle should propose the video path's design and its memory bandwidth budget for the user's approval. Rebuilding the controller image with entry 16's `ddr3_ctl`, robust closure, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release wait for the user.

#### Files Modified:

- firmware/apps/ddr3_test/Makefile
- firmware/apps/ddr3_test/main.c
- firmware/include/tinyvcmi.h
- firmware/rt/crt0.S
- firmware/rt/include/sys/dirent.h
- firmware/rt/link.ld
- firmware/rt/rt.mk
- firmware/rt/syscalls.c
- tools/load_ae350.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 18 COMMIT Unreleased 2026-11-25T18:42:38-07:00

#### Coming From:

v0.1.0 c8fe27e

#### Purpose:

Put a 1280x720 picture on HDMI from a 32-bit frame buffer in the DDR3, drawn by the A25, as the video path VCMI will draw into.

#### Outcome:

The AE350 now shows 1280x720 at 60 Hz on HDMI from the DDR3 and the user saw the picture right (VIDEO-003). The user set 1280x720, TinyTang's resolution, as VCMI's target, an 800x600 Pmod VGA output being left for later, and approved a 32-bit XRGB8888 frame buffer, which is VCMI's own surface format. New in `fpga/ae350_ddr3`: `dvi_tx.v`, a DVI 1.0 transmitter of this project's own, its TMDS encoders in two registered stages feeding four OSER10s, the clock lane one of them as TinyNES DEV-018 requires; `video_ddr3.v`, whose `vid_fetch` on PCLK reads each line's 160 words into an eight-word flip-flop FIFO with Gray pointers, asking no further ahead than the FIFO has room for, and whose `vid_pix` on the pixel clock runs CEA-861 720p, asks for the next line at each line's start, writes two pixels a clock into block-RAM line buffers with both ports on the pixel clock (TinyNES's rule for this chip), takes BASE at the first blank line and counts LATE lines; `ddr3_arb.v`, the video before the CPU onto `ctrl_glue`'s CPU port, with a registered request, a one-entry video slot so the fetcher's ready is a register, and a tag FIFO routing each returning word; and `exts_video.sv`, CTRL, STATUS, FRAMES, BASE, LATE and ID at `0xe8010000`, beside `exts_uart` in `ae350_sys`. `tools/ddr3_write.py` generates the HDMI clocks, pins and wiring, `tinyvcmi.h` gained the registers and the runtime's heap now stops below 16 MiB kept for frame buffers at `0x7f000000`. Gates: `tools/sim_ae350_ddr3.sh` adds `tb_video.v`, which checked every pixel of three frames (2,764,800) across two page flips with CPU traffic beside them, decoded every TMDS symbol back to its pixel or sync with the disparity bounded, saw no late line after the first frame, and fails mutants of the arbiter's tags, the pixel pairs and the disparity's sign; `tools/sim_ddr3_ctrl.sh` adds a run with `ddr3_arb` and `vid_fetch` on the real `ddr3_ctl` and PHY model, 40 lines of 160 words with none wrong beside the CPU port's 1,280 writes and 598 reads with none wrong; every earlier run and mutant passes. Building it took most of the cycle. Every one of 49 placements of the first netlist failed routing, its final error naming the HDMI serial clock into an OSER10 or a ground tie into `hdmi_pll27`'s CLKFB, which led through a clock order, a free column at x 181, the stock nextpnr binary and a pixel-side placement region before the global router's own messages showed the cause: the fork lets only one CLKDIV clock onto the global network (TOOL-074), so the DDR3's `pclk` or a CLKDIV pixel clock lost every sink. The pixel clock now comes from `hdmi_pll`'s CLKOUT0 (VCO / 20) with the serial clock on CLKOUT1, no CLKDIV; it still reaches no global route from PLL_R[3] and runs on general routing (TOOL-075). `tools/ae350_place.py` now keeps the pixel side's 2,897 cells beside the HDMI bank and all other logic out of x 181, and `tools/ae350_clock_check.py`, run on every seed by `tools/ae350_ddr3_sweep.sh`, fails an image whose AE350 clock taps are not on GB10 (TinyNES DEV-016), whose pixel clock uses an unmeasured bridge set, or whose video block RAM is on two clocks or not in a 9-bit width; the empty set of general routing was accepted as measured after the user's test. Of 13 finished seeds of the final netlist, `pclk` reached a median of 94.30 MHz, the video slot having moved the worst path to `wr_core`'s pause bookkeeping, and seed 3 closed every clock, `pclk` 100.87, `bus_clk` 86.28, `core.rx.clk` 61.01, `mclk` 761.03 and `pix_clk` 96.88 MHz, no hold violation reported, all 306 DDR3 tables equal to the vendor reference and the boundary at 469 `DFFN` and 18 `DFFNS` (`.fs` SHA-256 `f9574b4fd4181f41e0dbe5bee59d493dcbf4da3abf76198ed2c57cd8015e48d7`). It was loaded warm in one-wire mode with `openFPGALoader -c ft2232` from 18:35:01 to 18:39:21; the agent's output filter again swallowed the loader's lines, so `DONE` was not seen, and the load is identified by a freshly started controller answering where the last image had been handed over. It trained `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane, STEP `0x2a`, soaked 51 passes clean in 60 s and handed over, and the boot ROM's tests passed. `firmware/apps/video_test` measured a full-frame fill at 105,197 us, drew the test screen and flipped a page every frame for 60 s, 3,601 frames and 3,601 flips with LATE 0, and exited 0; the user reported that everything passes and the video looks perfect. VIDEO-003, TOOL-074 and TOOL-075 were added. The board was left in one-wire mode with seed 3 in SRAM, the test screen up and the boot ROM waiting, the desktop not restored. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Start the VCMI port itself: inventory VCMI 1.7.5's dependencies and its threading and filesystem contracts (GAP-004) against the runtime in `firmware/rt`, plan an SDL video driver whose screen surface is the frame buffer at `0x7f000000`, and decide with the user how the Heroes III data files reach the DDR3 and how TinyTang's keyboard and mouse frames (INPUT-002) reach the AE350, which needs a link mode this image does not have yet; propose that plan for approval before building. A whole-screen redraw costs 105 ms of memory traffic, so redraw strategy matters from the start. Confirm every load by `DONE` in the loader's raw output saved to a file. Still open and waiting for the user: closure robustness, now led by `wr_core`'s pause bookkeeping, a heat test of the HDMI picture, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- firmware/apps/video_test/Makefile
- firmware/apps/video_test/main.c
- firmware/include/tinyvcmi.h
- firmware/rt/link.ld
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ddr3_arb.v
- fpga/ae350_ddr3/dvi_tx.v
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/open.sdc
- fpga/ae350_ddr3/tb_video.v
- fpga/ae350_ddr3/top.cst
- fpga/ae350_ddr3/top.v
- fpga/ae350_ddr3/video_ddr3.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/ae350_clock_check.py
- tools/ae350_ddr3_sweep.sh
- tools/ae350_place.py
- tools/ddr3_write.py
- tools/sim_ae350_ddr3.sh
- tools/sim_ddr3_ctrl.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 19 COMMIT Unreleased 2026-11-25T19:48:24-07:00

#### Coming From:

v0.1.0 59573a7

#### Purpose:

Hand the project to the next agent at the user's direction, with the live state after entry 18 in one place.

#### Outcome:

No source changed; this entry records the state entry 18 left. TinyVCMI at `59573a7` is an open-flow port of VCMI to the Tang Console 138K whose AE350 runs from the 1 GiB DDR3 through this project's own controller (entries 11 to 17) and now shows 1280x720 at 60 Hz on HDMI from a 32-bit frame buffer at `0x7f000000`, drawn by the A25 and confirmed by the user (VIDEO-003). The image to use is seed 3 of the entry-18 netlist (`.fs` SHA-256 `f9574b4fd4181f41e0dbe5bee59d493dcbf4da3abf76198ed2c57cd8015e48d7`, in the untracked `build/ae350/v6/s3`), rebuilt with `TINYVCMI_PIX_TRIAL` unset and `NEXTPNR_HIMBAECHEL=/home/vash/tools/nextpnr-tinyvcmi-arcs/nextpnr-himbaechel tools/ae350_ddr3_sweep.sh OUT SEED...`, which synthesises, places each seed with `tools/ae350_place.py`'s regions and runs `tools/ae350_clock_check.py`; the last seed of that sweep, 8, finished after entry 18 at `pclk` 99.28 MHz, failing, so one seed of fourteen closes every clock. The board path is one-wire mode: load the `.fs` with `openFPGALoader -c ft2232`, saving its output unfiltered to a file and accepting the load only on `DONE`, check training and soak with `tools/ddr3_write_probe.py --port /dev/serial/by-id/usb-SIPEED_USB_Debugger_2025041420-if01-port0 --baud 2000000 ctrl`, hand over with `handover --soak 60 --listen 5`, then load programs with `tools/load_ae350.py`, of which `firmware/apps/ddr3_test` and `video_test` exist on the runtime in `firmware/rt`. The relay script power-cycles the Tang into one-wire mode, but from fully off the user must switch it on by hand first. The board is in one-wire mode with seed 3 in SRAM, the test screen up and the boot ROM waiting for a program, the desktop not restored. The user judges the port by VCMI running on HDMI and takes the agent's board evidence for intermediate steps. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and active-log capacity.

#### Next Steps:

Entry 18's next steps stand: propose, for the user's approval, the first VCMI port cycle, covering VCMI 1.7.5's dependency, threading and filesystem inventory against `firmware/rt` (GAP-004), an SDL video driver whose screen surface is the frame buffer, how the Heroes III data files reach the DDR3, and how TinyTang's keyboard and mouse frames (INPUT-002) reach the AE350 through a link mode this image does not yet have, keeping in mind that a whole-screen redraw costs the A25 105 ms. Closure robustness, led by `wr_core`'s pause bookkeeping, a heat test of the HDMI picture, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release wait for the user.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 20 COMMIT Unreleased 2026-11-25T19:58:43-07:00

#### Coming From:

Unreleased 2679953

#### Purpose:

Plan the first VCMI port cycle that the recovery handoff asks for, settling VCMI 1.7.5's dependency, threading and filesystem questions against this project's runtime and fixing the video, asset and input approaches before any engine code is written.

#### Outcome:

No source, firmware or bitstream changed and no hardware ran. The inventory was read from the pinned engine in MiSTer-VCMI's `work/vcmi-src` (VCMI 1.7.5, commit `6901839`) and against `firmware/rt`, and it changes the shape of the port in three places. Single-player needs no network stack: `NetworkHandler::createInternalConnection` carries the client and local server's packets in memory, so TCP exists only for multiplayer and `boost::asio::io_context` is only an event loop. The engine's presentation path cooperates with the frame buffer: when the renderer names itself `software`, VCMI locks its one streaming `ARGB8888` texture and rebuilds the screen surface over that memory, so a driver whose texture lives in the DDR3 page and whose `RenderCopy` of it is a page flip removes both copies the MiSTer port had to fight. The AE350 cannot be preempted: `ae350_sys` drives `GP_INT` all zero and decodes no PLIC, so the 14 `std::thread` sites in 13 files, the oneTBB in 26 files and the `boost::filesystem` in 92 files must run on a cooperative runtime until the hard macro's machine timer is probed. The same read fixes the budget: 260 distinct `SDL_` symbols plus 49 `TTF_`/`IMG_`/`Mix_` symbols, `double` in 110 files and `float` in 91 with soft float on `rv32imac`, `boost::locale` and `boost::date_time` in one file each so they can be replaced rather than ported, and TinyTang's link negotiating 10, then 5, then 2 Mbaud within a 2047-byte frame, which is the only lever on the minutes a power cycle would cost to reload the game data. `docs/vcmi-port-plan.md` records all of it with citations, checks the 105 ms full-screen redraw against AE350-004's 662.6 cycles per stored line (115,200 lines is about 102 ms at 750 MHz), and proposes cycles B to F with three measurement gates: G0 a bench of fill, alpha, scale and 32-bit blits before any engine code, G1 SDL and the `tinyvcmi` driver on the board, G2 the main menu drawn and driven by the real keyboard and mouse. Five questions are left to the user: the canvas size, which data copy and delivery option, whether TinyTang firmware may change, whether audio is deferrable, and a frame-rate acceptance floor. `AE350-005`, `PROT-003`, `VCMI-003`, `VCMI-004` and `VCMI-005` were added, `GAP-004`'s close condition was narrowed to the runtime side, and the reference parses as YAML with 104 unique records. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 20 of 100 entries.

#### Next Steps:

Cycle B starts on the user's approval of the plan and its open questions: the cooperative pthread shim, the archive-backed read-only file layer, the link-mode keyboard and mouse receiver, and the G0 bench app, ending with G0 numbers from the board that choose the canvas and predict the frame rate. Nothing in cycles C to F should begin before G0's result, and the still-waiting hardware items are unchanged: closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- docs/vcmi-port-plan.md

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 21 COMMIT Unreleased 2026-11-25T20:05:54-07:00

#### Coming From:

Unreleased 33cf706

#### Purpose:

Stage the Heroes III game data the VCMI port will read onto the Tang's SD card and settle where it lives.

#### Outcome:

No source, firmware or bitstream changed and no hardware ran. `/run/media/vash/USB_HDD/homm3` held only the GOG "Heroes of Might and Magic 3 - Complete" 4.0 (3.2) installer, a `setup` executable, its 1.0 GB `.bin` and a redundant 4.0 (28739) to 4.0 (3.2) patch, so the game data was extracted with `innoextract 1.9` rather than copied. The card is now `/run/media/vash/TINYTANG/root/vcmi/data` holding `Data`, `Maps` and `Mp3`, the shape MiSTer's `/media/fat/vcmi/data` uses so the file layer's paths carry over: seven `Data` files (260 MiB: `H3bitmap.lod`, `H3sprite.lod`, `H3ab_bmp.lod`, `H3ab_spr.lod`, `H3ab_ahd.snd`, `H3ab_ahd.vid`, `Heroes3.snd`), 160 maps and 57 music tracks, 224 files and 345 MiB in all. Every one of the 224 was checked with `md5sum` against the installer's own MD5 with no mismatch. `VIDEO.VID`, 599 MiB, was deliberately left out as MiSTer leaves it out, since video playback is not built, and the `Mp3` tracks are staged but unused until audio lands, audio having been deferred. The card is vfat, so the port's file layer must not depend on case-sensitive names, which matters because the archives mix cases such as `AITHEME1.MP3` and `AITheme0.mp3`. The installers stay on the HDD and the data is not in the repository. `docs/vcmi-port-plan.md`'s Assets section now records the staged path, the counts and the verification, and its delivery options are reduced to two, boot-time images or a BL616 file service, with the arithmetic redone: 345 MiB is 30 minutes at 2 Mbaud, 9.6 at 5 and 4.8 at 10, and the 260 MiB of `Data` alone is 23 minutes at 2 Mbaud, which makes the file service the more attractive of the two. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 21 of 100 entries.

#### Next Steps:

The asset-delivery question is the one still open, now narrowed to boot-time send against a BL616 file service, and cycle B should settle it before the file layer's shape is fixed. Cycle B's remaining work is unchanged and awaits the user: the cooperative pthread shim, the archive-backed read-only file layer, the link-mode keyboard and mouse receiver, and the G0 bench, whose result chooses the canvas and predicts the frame rate. The hardware items still waiting are also unchanged: closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- docs/vcmi-port-plan.md

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 22 COMMIT Unreleased 2026-11-25T20:08:05-07:00

#### Coming From:

Unreleased 9dd165a

#### Purpose:

Follow the Heroes III data to the path the user moved it to and confirm the move kept it intact.

#### Outcome:

No source, firmware or bitstream changed and no hardware ran. The user moved the staged data from `root/vcmi/data` in entry 21 to `/run/media/vash/TINYTANG/root/media/vcmi/data`, which is the card's own convention, sitting beside `gb`, `gba`, `gbc`, `music`, `nes`, `reader`, `snes` and `ti89`; the old path no longer exists. All 224 files are present at the new path, `Data` with 7, `Maps` with 160 and `Mp3` with 57, 345 MiB, and every one was rechecked with `md5sum` against the installer's own MD5 from the GOG `.exe` with no mismatch, so the move across vfat lost nothing. No two staged files differ only by case, so nothing collided, but the card is case-insensitive and the archive this port will build is not, and the music already mixes conventions with `AITHEME1.MP3` beside `AITheme0.mp3`, so the plan now says the archive builder must store the card's exact names and that whether VCMI ever asks for one of these files in a different case is unmeasured. `docs/vcmi-port-plan.md`'s Assets section and its open questions name the new path. Entries 20 and 21 had been given timestamps a few minutes ahead of the clock, 20:02:11 against a commit at 19:58:43 and 20:09:37 against one at 20:05:54; both headers were corrected to their real commit times in this commit, and no other part of either entry changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering, the active log's 22 of 100 entries, and that the three timestamps now ascend.

#### Next Steps:

The asset-delivery choice is still the open decision, boot-time images against a BL616 file service, and the file layer's shape waits on it. Cycle B's other work is unchanged and awaits the user: the cooperative pthread shim, the archive-backed read-only file layer, the link-mode keyboard and mouse receiver, and the G0 bench, whose result chooses the canvas and predicts the frame rate. The hardware items waiting are unchanged too: closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- docs/vcmi-port-plan.md

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 23 COMMIT Unreleased 2026-11-25T20:19:48-07:00

#### Coming From:

Unreleased f105bfb

#### Purpose:

Run G0, the A25's drawing bench, on the board so the canvas and the frame rate are decided by measured costs rather than by estimate.

#### Outcome:

`firmware/apps/vcmi_bench` was written, built under `-Werror` at 54,106 bytes and run three times on the board, and it found that the DDR3 write path, not the canvas, is what limits this port. The board did not start in the state entry 19 left it: the loaded core answered core ID `0x00` rather than the training fabric's `0x56`, so the seed-3 AE350 image (SHA-256 `f9574b4f...`) was loaded over JTAG with `openFPGALoader -c ft2232`, accepting it only on `DONE` in the unfiltered log, and it trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, 7 CALIB a lane, then passed the boot ROM's own tests and was handed over. In 750 MHz cycles per 1280x720 pixel, with the video scanning out of the same array, best of three runs and reproducible to 0.1 cycles between the two independent runs: a 32-bit fill 92.3 (113 ms a screen, 8.81 fps alone), a 32-bit copy 158.3 (195 ms), an 8-bit indexed expand through a palette 104.3 (128 ms), a 32-bit alpha blend 165.9 (204 ms), a nearest 2x scale 103.6 (127 ms), the same fill served from the 32 KiB L1 data cache 3.2 (4 ms), and a page flip's write-back 298 us against a blank wait of 11 to 15 ms. So drawing here is not arithmetic but the store path: 92.3 cycles per 32-bit word is 738 per 32-byte line and a sustained 32 MB/s, about one per cent of the array's 3.2 GB/s peak, and cache-resident drawing is 29 times cheaper than the same drawing into the frame buffer while 1280x720 against 800x600 differs only 2.6 times. `LATE` stayed at 1 through every run while the A25 overwrote the buffer the video was scanning, so `ddr3_arb` holds scanout at maximum CPU write rate. The consequence is a reordering: at 30 fps the A25 can touch about 271,000 DDR3-bound pixels a frame, 29 per cent of a 1280x720 screen, so no canvas worth showing can be redrawn whole above about 8 fps until the write path improves, and the port depends on incremental redraws and on cache-resident work. AE350-004's suspicion that the bridge makes the next transfer wait for a write to land is consistent with this and is now priced. `docs/vcmi-port-plan.md` gained the measured table and a new cycle G for the write path, which now outranks the canvas work it used to follow; `AE350-006` records the figures. The board is left showing the bench's last frame with the AE350 image in SRAM and the boot ROM waiting for a program. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 23 of 100 entries.

#### Next Steps:

The write path is now the first technical question: cost how much of the 738 cycles per line is `ahb_ddr3`'s toggle handshake waiting for each store to land and how much is `ddr3_ctl`'s own, then decide with the user whether a write-combining stage, a pipelined bridge or a small fabric cache for the canvas is worth building, since G0 prices that lever at 29 times against the canvas's 2.6. Cycle B's runtime work still waits on the user: the cooperative pthread shim, the archive-backed file layer, and the link-mode keyboard and mouse receiver, with the asset-delivery choice between boot-time images and a BL616 file service still open. Also waiting: closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- firmware/apps/vcmi_bench/main.c
- firmware/apps/vcmi_bench/Makefile
- docs/vcmi-port-plan.md

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 24 COMMIT Unreleased 2026-11-25T20:24:10-07:00

#### Coming From:

Unreleased 7fec9c9

#### Purpose:

Find whether the A25's 738-cycle store cost is paid per cache line or per store, so the next change is aimed at the real cause.

#### Outcome:

`firmware/apps/write_cost` was written, built under `-Werror` at 50,052 bytes, and run on the board, and it answers the question directly: the cost is per line, not per store. Writing 115,200 lines of 32 bytes over a 3.6 MiB span with the video off cost 738.0 cycles per line when storing all eight words, 739.5 when storing four (words 0, 2, 4 and 6), 739.7 when storing only word 0, and 739.7 when storing only word 7, each stable to about 0.2 cycles over three runs. A read of all eight words of a line cost 513.3 cycles. So the A25's write-back cache already combines a line's eight stores into one transfer and the price is that one round trip, 74 bus clocks at the 75 MHz bus: a write-combining stage inside a line would buy nothing, and a sequential fill is already the best case. The lever is overlap, and there is none today, since successive line writes are serialized waiting for each toggle to return. The cross-check is worth recording too: the full-line store cost equals G0's 92.3 cycles per pixel, which G0 measured with the video on and this bench with it off, so scanout's reads do not measurably slow the CPU's stores. `docs/vcmi-port-plan.md` now carries the stores-per-line table, states that the write path is a pipelining problem in `ahb_ddr3`'s bus half rather than a combining problem, and moves the write path to cycle B ahead of the engine work, because a factor there rescales every frame-rate estimate. `AE350-007` records the measurement. The board is left with the AE350 image in SRAM and the boot ROM waiting for a program. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 24 of 100 entries.

#### Next Steps:

The plan this cycle was approved against has changed: the measured answer says a bridge change that overlaps line writes is small, well scoped and worth up to the overlap depth, so it should go ahead of cycle C rather than after it, and the user is to decide that. When it is approved the work is to let `ahb_ddr3`'s bus half accept a second transfer before the first toggle returns, re-run `firmware/apps/write_cost` and `firmware/apps/vcmi_bench` to measure the factor actually reached, and check that training and the whole-array test still pass and that closure still holds, since the bridge is on every path the image times. Cycle C's SDL work and cycle D's engine work stand next in the plan, along with the still-open asset delivery choice, and the hardware items also wait: closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- firmware/apps/write_cost/main.c
- firmware/apps/write_cost/Makefile
- docs/vcmi-port-plan.md

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 25 COMMIT Unreleased 2026-11-25T22:19:02-07:00

#### Coming From:

Unreleased 5d1bb07

#### Purpose:

Build, close, load and measure the cheapest available fix for the A25's DDR3 store cost -- gathering a cache line's four doublewords into one DDR3 write -- to find whether combining commands is the lever.

#### Outcome:

The gather was built, passed every simulation gate, closed on 1 seed of 16, ran on the board and was reverted, and the useful result is why it bought so little. `ahb_ddr3`'s bus half was changed to merge a line's four AHB doublewords into one 256-bit masked request acknowledged from registers, flushed before a read, before a different line and after 1024 bus clocks so the video could never see a held line, with the crossing widened to 256 bits and `tools/ddr3_write.py` regenerated, since `top.v` is generated and the sweep's staleness guard caught a hand edit. Three bugs came out of simulation and none from the board: a deadlock where a partial line could never age out while a request was pending, a mask polarity inversion that broke every byte because `ddr3_ctl` masks a byte it does not write, and the generated-file edit. `tools/sim_ae350_ddr3.sh` then passed in full -- every byte read back correctly across both clocks, both mutants failing, and the video path's 2,764,800 pixels and 11,059,200 TMDS symbols -- and DDR3 write requests fell from 28,259 to 13,421. Of 16 seeds only seed 4 closed every clock, `bus_clk` 75.44 MHz against 75.01 needed, with `pclk` 101.64, `pix_clk` 90.53, `mclk` 798.08 and `core.rx.clk` 64.72, GB10 on all four AE350 taps and all DDR3 tables equal; entry 18's image had `bus_clk` 86.28, so the 256-bit crossing cost about 11 MHz. That image (`.fs` SHA-256 `5a0de338...6fa2ae`) was loaded anyway at the user's direction, and it trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, 7 CALIB a lane, passed the boot ROM's array test and ran 425 passes of the memory test with no lane error. On it `firmware/apps/write_cost` gave a full-line write 654.8 and then 657.4 cycles per line against 738.0 before, a read 501.1 and 512.0 against 513.3, and `firmware/apps/vcmi_bench` gave fill32 82.2 cycles per pixel against 92.3, a whole screen 101,030 us against 113,387 and 9.89 fps against 8.81, with LATE still 1. So combining commands bought 11 per cent, not the 4 times four doublewords suggested, because a full-line write and a read each cost about one crossing round trip, 656 and 512, and command count was never what the line paid for. The user chose to revert, the bridge is back to its committed state with its simulation passing and 28,259 writes again, the v8 variant that replaced the second 256-bit merge with a buffer invalidation was cancelled unbuilt in the sweep, and the board was reloaded with entry 18's seed-3 image and confirmed training clean. `AE350-008` records the result. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 25 of 100 entries.

#### Next Steps:

Combining within a line is settled as a dead end, so the write path's remaining option is overlapping successive lines across the crossing or a small fabric cache for the canvas, and the user should choose between them before either starts: any crossing change must cost less than the 11 MHz of `bus_clk` the gather lost, while a cache sidesteps the crossing but needs its own memory and coherence argument with the video. If neither is worth it, the port should proceed to cycle C's SDL driver with whole-screen fills at about 9 fps and rely on incremental redraw. The rest of the queue is unchanged: cycle C's SDL2 and `tinyvcmi` driver, cycle D's engine, the still-open asset delivery choice, closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 26 COMMIT Unreleased 2026-11-25T22:27:31-07:00

#### Coming From:

Unreleased ed1e47c

#### Purpose:

Hand the project to the next agent at the user's direction, with the live state after tonight's write-path work and the measurements behind it in one place.

#### Outcome:

No source changed this cycle; this entry records the state `ed1e47c` leaves and the two findings that follow it. TinyVCMI at `ed1e47c` runs the AE350 from the 1 GiB DDR3 through this project's own open-flow controller and shows 1280x720 at 60 Hz on HDMI from a 32-bit frame buffer at `0x7f000000`. The board is in one-wire mode with entry 18's known-good seed-3 image in SRAM (`.fs` SHA-256 `f9574b4fd4181f41e0dbe5bee59d493dcbf4da3abf76198ed2c57cd8015e48d7`, in the untracked `build/ae350/v6/s3`), re-confirmed after tonight's experiments at `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, and it holds the boot ROM waiting for a program with the test screen up. The DDR3 itself is healthy and fast: v0.1.0's own measurement was 734 passes of the whole array in 600 s with no lane error, which is 1,491 GiB at 2.67 GB/s, about 83 per cent of DDR3-800 x32's 3.20 GB/s peak. The A25's path to that array is the whole problem and is now measured twice: `firmware/apps/write_cost` and `firmware/apps/vcmi_bench` show a 32-byte line costing 738 cycles to write (32.5 MB/s) and 513 to read (46.8 MB/s), about 1.2 per cent of what the array sustains, with one store to a line costing what eight cost, so the cost is per-line round-trip latency of about 984 ns with nothing ever in flight behind it, and cache-resident drawing at 3.2 cycles per pixel against 92.3 into the frame buffer. Entry 25 then built the obvious fix and refuted it: gathering a line's four doublewords into one 256-bit DDR3 write passed every simulation gate and ran on the board, buying 11 per cent (738.0 to 654.8 cycles per line, 113 to 101 ms a screen, 8.81 to 9.89 fps) at a cost of about 11 MHz of `bus_clk`, which left 1 seed of 16 closing, so it was reverted at the user's direction and the bridge is back to its committed state with its simulation passing. The reason it bought so little is the finding that matters: a full-line write costs 656 cycles and a read 512, each essentially one crossing round trip, so command count was never what a line paid for, and AE350-004's near-equal streamed and dependent load costs show the A25 is not pipelining its own misses either. So the remaining lever is decoupling acceptance from completion behind a buffered drain rather than combining commands, and whether the A25 can have more than one dirty-line writeback in flight is the unmeasured question that caps it. `AE350-006`, `AE350-007` and `AE350-008` carry these figures, and `docs/vcmi-port-plan.md` carries them with the costs and the proposed cycles. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 26 of 100 entries.

#### Next Steps:

Measure whether the A25 can keep more than one dirty-line writeback outstanding, which decides whether a buffered drain in `ahb_ddr3` can pay or whether the buffer belongs in the CPU's path, then put the buffered-drain design and a fabric cache for the canvas to the user and let them choose before either is built, since the one crossing change already tried cost 11 MHz of `bus_clk`. If the write path is left alone, cycle C's SDL2 and `tinyvcmi` driver goes ahead against whole-screen fills at about 9 fps and relies on incremental redraw, then cycle D's engine, with the asset delivery choice between boot-time images and a BL616 file service still open and the staged data at `root/media/vcmi/data`. Also waiting: closure robustness led by `wr_core`'s pause bookkeeping, now the top timing item at 1 seed of 14 on the entry-18 netlist, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release. Every load should be confirmed by `DONE` in the loader's raw output saved to a file, and the bench binaries are `firmware/apps/vcmi_bench` and `firmware/apps/write_cost`, run with `tools/load_ae350.py` after `handover`.

#### Files Modified:

- None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---
## 27 COMMIT Unreleased 2026-11-26T08:01:30-07:00

#### Coming From:

Unreleased fe0ab0c

#### Purpose:

Measure how many dirty-line writebacks the A25 can keep in flight, to settle whether a buffered drain in `ahb_ddr3` can pay or whether the write buffer belongs on the CPU side.

#### Outcome:

`firmware/apps/write_depth` was written, built under `-Werror` and loaded over the boot ROM's loader in 0.36 s, and run four times on the board, and it replaces entry 26's reading with a finer one: nothing is ever in flight, and the unit of cost is one 8-byte AHB transfer at 59.9 cycles rather than a line. On entry 18's seed-3 image (`.fs` SHA-256 `f9574b4fd4181f41e0dbe5bee59d493dcbf4da3abf76198ed2c57cd8015e48d7`), loaded with `openFPGALoader -c ft2232` and accepted only on `DONE` in its raw output saved to `build/board/load-write-depth.log`, and re-confirmed at `error 0`, lanes `1111`, 422 trials, `d 1 b 2` and 7 CALIB pulses a lane before the bench ran, with the video unit off and `write_cost`'s 3.6 MiB span: a full line stored cost 683.3 cycles and read 501.7; one dirty line written back by a whole-cache write-back-and-invalidate, with no fill and no CPU store inside the timed window, cost 239.2, which is exactly four bare transfers of 59.8; one uncached 4-byte store cost 59.9, a second word of the same line answered from the bridge's one-line buffer 113.3, and an uncached line read 374.9; a full line with the D-cache off cost 479.9 and half a line 239.9, both exactly the transfer count times 60; K = 2, 4 and 8 fresh-line stores back to back cost 684.3, 684.5 and 684.5, so successive lines do not amortise; and a store followed by a dependent chain of 32, 64, 128, 256 and 1024 cycles cost 582.5, 486.5, 417.2, 394.4 and 421.9 against 683.0 with no chain, so compute hides up to 261 cycles of a miss and the rest is throughput. The same 60 cycles a transfer is charged to an uncached CPU store and to a cache write-back, which puts it in the crossing rather than in the A25's store pipeline, and RV32 has no 64-bit store, so a line cannot be written from firmware in fewer than eight transfers: `E7`'s four `uint64_t` stores compiled to eight 32-bit ones and cost what eight 32-bit stores cost. Two consequences matter. A cached store also pays a 501.7-cycle read-allocate fill that no write-side change touches, which is why entry 25's gather bought only 11 per cent. And bypassing the D-cache on a write-only pass costs 479.9 against 683.3, 1.42 times better with no fabric change at all. The four runs reproduced to within 0.1 cycles on every best-of figure except this session's full-line store at 683.3 against entry 24's 738.0, a 7.4 per cent difference the read's 501.7 against 513.3 does not explain, so the ratios rather than the absolute figures are the durable result; `AE350-009` records the measurement, `AE350-007` and `AE350-008` are revised in place for the mechanism they had read as one round trip per line, and `docs/vcmi-port-plan.md` carries the table and the revised consequences. Every load was powered from the host's 5 V over USB-C OTG and warm, no cooldown having been taken. The board is left in one-wire mode with the seed-3 AE350 image in SRAM, its boot ROM printing `TinyVCMI LOAD` and waiting for a program, and the desktop not restored. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, validated both revised records and the new one against the reference schema, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 27 of 100 entries.

#### Next Steps:

The write path is now a choice for the user: a crossing that accepts more than one transfer at a time, the only lever that changes the 59.9-cycle charge and worth a ceiling of about 18 ms a screen; a write-around path for write-only passes in the SDL driver, firmware alone and worth 1.42 times now; or a small fabric cache for the canvas, which sidesteps both but needs its own memory and a coherence argument with the video. The recommended order is the write-around path first, because it is firmware, its result tells how much bandwidth the array can actually take, and it costs no closure. If the user leaves the write path alone, cycle C's SDL2 and `tinyvcmi` driver goes ahead against whole-screen fills at about 9.5 fps and relies on incremental redraw, then cycle D's engine. Also waiting: closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release. Every load is confirmed by `DONE` in the loader's raw output saved to a file.

#### Files Modified:

- docs/vcmi-port-plan.md
- firmware/apps/write_depth/Makefile
- firmware/apps/write_depth/main.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---
## 28 COMMIT Unreleased 2026-11-26T08:27:30-07:00

#### Coming From:

Unreleased 69f75ff

#### Purpose:

Make a write-only pass stop paying the 501.7-cycle read-allocate fill that entry 27 measured, which the plan expected to be a matter of marking the frame buffer's window non-cacheable.

#### Outcome:

The memory-attribute route does not exist and the win was taken another way, so the plan's recommendation is replaced with something measured. `firmware/apps/pma_probe` was written, built under `-Werror` and run on entry 18's seed-3 image (`.fs` SHA-256 `f9574b4fd4181f41e0dbe5bee59d493dcbf4da3abf76198ed2c57cd8015e48d7`), powered from the host's 5 V over USB-C OTG and warm, with `mtvec` repointed to a handler in `probe.S` that skips an illegal-instruction trap so an unimplemented CSR can be read safely. The machine-custom window holds `mxstatus` 0xa0000001, `mhcr` 0xa0200001, 0x7c2 0x00020000, 0x7c3 0x80000000, 0x7c7 and 0x7c8 0xffffffff, `mcache_ctl` 3, `mcctlbgnaddr` 0, `mcctlcommand` 6, `mmisc_ctl` 0x48, `micm_cfg` and `mdcm_cfg` 0x00439ada, `mmsc_cfg` 0x2007f039, `mvendorid` 0x31e, `marchid` 0x80000a25, `mimpid` 0x160 and `misa` 0x4094312d, while 0xfc3, 0xfc4 and 0xfc5 read as absent, which is what proves the trap path works; none of the present registers is a memory-region or attribute control, and `cbo.zero`, `cbo.clean`, `cbo.flush` and `cbo.inval` are all illegal instructions, so neither Zicboz nor Zicbom exists. The frame buffer is cached exactly as ordinary DDR3 is, 661.8 cycles a line to store and 523.4 to read against 661.7 and 523.4 at `0x40400000`, so no window of the array is already uncached, the AE350 hard macro exposes no attribute or region port, and neither U-Boot's AX25 cache driver nor its Andes CSR header defines such a register. What does work is switching the D-cache off around the pass: write back and invalidate, clear the enable bit, fill 115,200 lines of one screen, re-enable, which cost 480.0 and then 479.9 cycles a line against 683.1 cached, 104 ms a screen to 73, and read back 0 bad words over the whole screen on both builds. The boundary is sharp: a 32-byte copy under the same switch cost 1,614.9 cycles a line against 1,210.9 cached, 33 per cent worse, and the same fill with the video scanning the buffer being filled cost 563.2 cycles a line with `LATE` unchanged. Because a mis-ordered sequence writes stale lines back over fresh data, the procedure is now `tv_dcache_save_off` and `tv_dcache_restore` in `firmware/include/tinyvcmi.h`, with the invalidation, the leaf-loop rule and the read boundary written in the comment, and the probe calls them so the tested sequence is the shipped one. `AE350-010` records it and `docs/vcmi-port-plan.md` replaces the attribute plan with the cache-off window and moves the next write-path cycle to the crossing. The board is left with the seed-3 image in SRAM at its boot ROM prompt, desktop not restored. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` was unchanged, validated the new record and its routing and index lines against the reference schema, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 28 of 100 entries.

#### Next Steps:

The write path's remaining lever is the crossing, which accepts one 8-byte transfer at a time at 59.9 cycles: a design that keeps more than one outstanding would change that charge, with a whole-screen fill at 73 ms today and about 18 ms if four were in flight, and it must close inside the 11 MHz of `bus_clk` the gather lost. A small fabric cache for the canvas is the fallback. Otherwise cycle C's SDL2 and `tinyvcmi` driver goes ahead, using `tv_dcache_save_off` for fills, clears and opaque blits and leaving copies, alpha blends and 8-bit expands cached, then cycle D's engine. Also waiting: closure robustness led by `wr_core`'s pause bookkeeping, the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release. Every load is confirmed by `DONE` in the loader's raw output saved to a file.

#### Files Modified:

- docs/vcmi-port-plan.md
- firmware/apps/pma_probe/Makefile
- firmware/apps/pma_probe/main.c
- firmware/apps/pma_probe/probe.S
- firmware/include/tinyvcmi.h

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---
## 29 COMMIT Unreleased 2026-11-26T19:23:30-07:00

#### Coming From:

Unreleased f4ed7bc

#### Purpose:

Take the first step of the closure-robustness work that gates the near-term bridge rewrite: find which `pclk` endpoint actually binds across many placements, fix it, and measure whether the closure rate moves.

#### Outcome:

One endpoint named the whole problem and fixing it doubled the closure rate, and a posted-write bridge was then written, measured and withdrawn. A baseline census routed twelve seeds of HEAD with `tools/ddr3_sta.py` dumped per seed through a new `TINYVCMI_SWEEP_STA` hook in `tools/ae350_ddr3_sweep.sh`, read by a new `tools/closure_census.py`: **1 of 12 seeds closed every clock**, and every failure was `pclk` alone, with `glue.bist.a_last` over timing on all nine seeds that routed that far, worst -2.24 ns. The path was the 32-bit xorshift `xs_next` LFSR, its address mux, and a 25-input `== LAST` compare all in the cycle that sets `a_last`. `lfsr_nx` now holds `xs_next(lfsr)` in a register, advancing only when `lfsr` does, so the compare reads a register. The first attempt advanced it every clock from `lfsr`, which desynchronises the pair, and a new simulation invariant caught it before anything else ran; a C model of the correct two-deep pipeline was checked before the RTL was touched again. Both gates then passed: `tools/sim_ddr3_ctrl.sh` with its six mutants and `tools/sim_ae350_ddr3.sh` with every byte across both clocks and the video path's 2,764,800 pixels and three mutants. Re-routing twelve seeds gave **4 of 12 closing**, with `a_last` gone from the failing list and `core.check.hit` (-2.06 ns on 10 seeds) taking its place at nearly the same severity, so the median `pclk` barely moved, 97.32 to 96.03 MHz: this design has several paths near the constraint, not one. The bridge rewrite was then attempted as `docs/ahb-bridge-design.md` sets out, posting writes through an eight-entry Gray-pointer asynchronous FIFO in `ahb_ddr3` so a store is acknowledged as it enters instead of after a clock-domain round trip. It passed both simulation gates and drove 92,115 writes where the old bench made 30,000, and on seed 7 of a routed sweep (103.36 MHz, every clock passing, all 306 tables equal) the board trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2` and measured a write-back at 239.2 to 159.5 cycles a line, a 33 per cent cut, with an eight-word uncached store 479.9 to 439.9. But it was withdrawn: reads regressed 501.7 to 553.0 cycles a line from a six-PCLK read-settle delay added to stop a read overtaking a queued write, and under a heavily stalling controller model the write pointer passes the read pointer with `wfull` still low, which three attempts did not explain. `ahb_ddr3`, `ae350_sys.sv`, the generated `top.v`, `tb_ahb_ddr3.v`, `tools/ddr3_write.py` and `tools/sim_ae350_ddr3.sh` were reverted to HEAD, `tools/ddr3_write.py --check` reports the generated sources current, and both simulation gates pass on the reverted tree. Two limits are recorded rather than papered over: the posted writes only reach the FIFO, since `ahb_ram` still waits `sd_ack` per beat, so that change alone could not have reached the port's 600 MB/s; and the `nopush` mutant was removed because the 75 MHz AHB side cannot outrun the 100 MHz drain in that bench, `full` being unreachable by construction. The board was reloaded with entry 18's seed-3 image (`.fs` SHA-256 `f9574b4fd4181f41e0dbe5bee59d493dcbf4da3abf76198ed2c57cd8015e48d7`), accepted on `DONE`, and trains `error 0` with lanes `1111`; every load was powered from the host's 5 V over USB-C OTG and warm. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 29 of 100 entries.

#### Next Steps:

Attack the posted-write FIFO with a directed unit test of its full flag and a written occupancy argument, rather than through the integration bench, since three attempts at the full-flag logic failed to explain how the write pointer passes a synchronised read pointer with `wfull` low; then add the `ahb_ram` half of the posting, without which the port stays near a quarter of its 600 MB/s ceiling. The read-settle delay added to stop a read overtaking a queued write must be measured for its true minimum instead of being left at six PCLK, which cost reads 8 to 10 per cent. Closure stands at 4 of 12 seeds with `core.check.hit` (-2.06 ns on 10 seeds) and `glue.ctl.head_br` (-2.14 ns on 7) next, both in start-up test and controller logic rather than the AE350 store path; the `a_last` fix is verified in simulation only and wants a board run. Also waiting: the HDMI heat test, rebuilding the controller-only image with entry 16's `ddr3_ctl`, the STA disagreement on `m_n_r`, the frequency sweep, the nextpnr patch's upstream report and any 0.2.0 release.

#### Files Modified:

- docs/ahb-bridge-design.md
- fpga/ddr3_ctrl/ddr3_bist.v
- tools/ae350_ddr3_sweep.sh
- tools/closure_census.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---
## 30 COMMIT Unreleased 2026-11-26T22:00:55-07:00

#### Coming From:

Unreleased 241d716

#### Purpose:

Replace the serialised AE350-to-DDR3 bridge, which held the A25 near 100 MB/s, with an ordered asynchronous queue and zero-wait posted writes, as the user approved after entry 29's attempt was withdrawn.

#### Outcome:

The bridge is rewritten and roughly a quarter to four times faster on the board, but an intermittent hang in `video_test` is unexplained, so this is handed over unfinished and must not be released. `fpga/ae350_ddr3/ahb_ddr3.v` now carries every DDR3 access, reads and writes alike, in program order through one 16-entry Gray-pointer queue (`xfifo_w` on `bus_clk`, `xfifo_r` and the LUT-RAM queue on `pclk`, entries of 100 bits holding the write flag, line, doubleword, lanes and data), with a one-line read buffer in the bus half that merges posted writes; ordering through a single queue removes entry 29's read-overtakes-write hazard and its read-settle delay. `ahb_ram.sv` posts a write with zero wait states whenever the queue reports room, and `ae350_sys.sv`, `tools/ddr3_write.py` (regenerating `top.v`, `--check` current on all three images) and `tools/ae350_place.py` (keeping `xport.` out of the AE350 region gather so the queue RAM sits with the `pclk` half) carry the new ports. A new directed bench, `fpga/ae350_ddr3/tb_xfifo.v`, checks the queue alone at both clock ratios and with a reader at 40 MHz, and must fail its `MUT_FULL` and `MUT_BYPASS` mutants; `tb_ahb_ddr3.v` stalls the controller for up to 400 PCLK and counts posted and waiting writes; `tools/sim_ae350_ddr3.sh` runs all of it with the bridge mutants mask, nomerge, full and bypass, and it, `tools/sim_ddr3_ctrl.sh` and `tools/sim_ddr3_lockstep.sh` all pass. The first twelve-seed sweep closed one seed (q1 seed 1: `pclk` 103.75 MHz, `bus_clk` 79.34 MHz) and lost the rest on `bus_clk` through the queue's full and room logic, which now precomputes both outcomes so that the push only selects; the second sweep, `build/ae350/q2`, was still routing at this commit but seeds 2 (`pclk` 102.39, `bus_clk` 83.46 MHz) and 8 (100.21, 83.86) had closed every clock with all tables equal, and every finished seed held `bus_clk` at 81 to 84 MHz. On the board, q1 seed 1, warm and powered over USB-C OTG, trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, soaked 50 passes clean and measured, against the old image, a write-back of 51.5 cycles a line where it was 239.2 (about 466 MB/s), a cached line store of 524.6 cycles where it was 683.3, a cached read of 477.2 where it was 501.7, an uncached full line of 319.9 where it was 479.9, an uncached word read unchanged at 374.9, and a full-frame fill of 80.6 ms where it was 105.2 ms; `write_depth` verified 0 bad words and `ddr3_test` wrote and read 1022 MiB twice per seed with 0 failures. The new `firmware/apps/vid_stress` ran ten minutes of video page flips beside 2.3 GB of checked writes and reads with 0 bad words, 0 stuck flips and LATE 0. The defect is that `video_test` prints `VIDEO on` and then nothing: it hung in two of three runs that followed `write_depth`, `write_cost` and `ddr3_test` on one load, yet passed in three runs that did not follow that sequence, and passed once in that sequence with extra prints added, so it is timing-sensitive. Ruled out so far: a reset desync between the halves, since an app's exit jumps back to the boot ROM without a hardware reset; a controller read-after-write hazard, since `ddr3_ctl` is strictly in order with tWTR; and `ddr3_arb` and the `pclk` half, which read correctly. Not ruled out: a bus deadlock in the queue or `ahb_ram`, a corrupted word in the program, or the q1 image's untimed crossings. Two other things are unexplained: the first load of q1 seed 1 answered no `ctrl` command until after a load of the known-good image, and a one-side reset desync, already present before this work, remains if the halves are ever reset apart. `docs/ahb-bridge-design.md` still describes the gather proposal, and its status line now says so; it was not rewritten. Entry 29's staging, a stage-0 prerequisite before any posting, was superseded by the approved plan rather than followed. AE350-009 and AE350-010 in `.ai/core-reference.md` were not revised because the new figures are not yet released. The board was left on q1 seed 1 after a passing run. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 30 of 100 entries.

#### Next Steps:

Find the `video_test` hang before anything else: add a fabric watchdog to `ae350_sys.sv` that forces the existing NOBOOT report out of the UART when any AHB port holds HREADY low for about a second, adding the bridge's `b_read`, full flag, `stage[4]`, queue pointers and the `pclk` half's `cmd_valid` and `p_read`, so a hang shows whether the bus is stuck or the program is spinning; reproduce it with `write_depth`, `write_cost`, `ddr3_test` and then `video_test` on one load. In parallel, load q2 seed 2 or 8 from `build/ae350/q2` and repeat the same sequence, since q1 seed 1 predates the flag fix, and extend `tb_video.v` so the CPU drives `ddr3_arb` through `ahb_ddr3_pclk` back to back. After a fix, add a regression or mutant to the gates, rerun them and a twelve-seed sweep, repeat the board measurements cold, and then rewrite `docs/ahb-bridge-design.md`, revise AE350-009 and AE350-010, and ask the user to test. Entry 29's waiting items stand.

#### Files Modified:

- docs/ahb-bridge-design.md
- firmware/apps/vid_stress/Makefile
- firmware/apps/vid_stress/main.c
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ahb_ddr3.v
- fpga/ae350_ddr3/ahb_ram.sv
- fpga/ae350_ddr3/tb_ahb_ddr3.v
- fpga/ae350_ddr3/tb_xfifo.v
- fpga/ae350_ddr3/top.v
- tools/ae350_place.py
- tools/ddr3_write.py
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 31 COMMIT Unreleased 2026-11-27T09:41:57-07:00

#### Coming From:

Unreleased 270f3b8

#### Purpose:

Find where entry 30's `video_test` hang stops the A25 by adding a fabric stall watchdog, and record the hang as a known issue that the user chose to defer.

#### Outcome:

The watchdog works and has located the hang, which remains unfixed and is deferred by the user's decision, so the bridge must still not be released. `fpga/ae350_ddr3/ae350_sys.sv` now counts `bus_clk` cycles in which any AHB port holds HREADY low with a transfer open (`STALL_BITS` 27, 2^27 cycles, about 1.6 s at 82 MHz) and, when one is stuck, forces the existing NOBOOT report out of the UART under a `STALL:` header (`noboot_char` takes the stall flag so the header no longer garbles), with S1 replaced by a 32-bit `stall_state` (a zero, the RAM handshake `sd_req`, `sd_post`, `sd_post_ok` and `sd_ack`, the bridge's `b_read` and `lb_valid`, `y_tog`, the video flip handshake, the EXTS port, both queue Gray pointers, RAM HWRITE and HSIZE and two `y_line` bits) and SL by the last address the RAM port took; `exts_uart.sv` gains `fb_force` so the report can leave while the CPU owns the UART, and `ahb_ddr3.v` exports `{b_read, lb_valid}` as `dbg`. A stub bench confirmed the report appears only after the stub stops, `tools/sim_ae350_ddr3.sh` passed with every mutant failing as required, and `tools/ddr3_write.py --check` was current. The twelve-seed sweep `build/ae350/w1` closed every clock on seeds 10 (`pclk` 104.62, `bus_clk` 81.81 MHz) and 3 (102.08, 78.99) with all tables equal; w1 seed 10 (`ctrl.fs` sha256 `dc9fba10907a6a65...`) and q2 seed 2 were run on the board, both training `error 0`, `d 1 b 2`. The new reproducer `firmware/apps/vid_probe` is `video_test` with a 100 ms flip timeout, and the session script that power-cycles the Tang through the user's relay, loads an image and runs it showed the earlier link to `write_depth`, `write_cost` and `ddr3_test` was false: hangs followed a bare load too. Every hang this cycle stopped after `VIDEO on`, in the first `restore()` of page 1 at `0x7f400000`, on a box-area address (`0x7f498b60` three times, `0x7f493a00` once), and the STALL report showed the RAM port mid-burst on a 64-bit SEQ read with `sd_req` set and `sd_ack` clear, `b_read` and `lb_valid` set, the queue drained (write and read pointers equal) and the flip acknowledged, so the read was handed to the `pclk` half and its reply never came back through `ahb_ddr3_pclk`, `ddr3_arb` and `ddr3_ctl`. The working hypothesis, untested because the `pclk` side is not tapped, is a dropped or extra `rdata_valid` that desynchronises `ddr3_arb`'s read tag FIFO, which would also explain what the user saw on HDMI: on hung runs a white screen with yellow vertical lines that differ between hangs instead of the test screen, and after a cold start columns of corrupt pixels raining down in the first run, static in the second and gone afterwards. The hang clusters in roughly the first hour after the board has been off a long time: in the q2 seed 2 power-cycle runs four of the first five hung and the next eleven passed, and after a 30-minute cool-down by the user two runs passed, then four of the next nine hung and the last five passed, with the same ELFs, bitstreams and training throughout, so warming is suspected but not proven. The USB capture device on `/dev/video0` shows the TangCore splash but not our 720p output, so it gave no evidence. The user reported the hang and screen corruption and, considering that the Tang is a heavily used development unit, decided to log the issue and carry on, expecting it to recur where it can be addressed. The board was left on w1 seed 10 after a passing run. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 31 of 100 entries.

#### Next Steps:

Carry on with the user's next work on w1 seed 10, treating the lost DDR3 read as a known issue: a hang or corrupt video after a cold start is this fault, not a new one, and should be noted against it. When it is taken up, extend the STALL report with `pclk`-side taps (`p_read`, `ddr3_arb`'s tag pointers, `x_valid` and `x_ready`, `v_slot`, `vid_fetch`'s `flight`, and sticky flags for a read word returned with no read open on either the CPU or the video side), sweep, reproduce with `vid_probe` after a long power-off, and stress the CPU and video read overlap in simulation with a randomised refresh phase; after a fix, add a regression to the gates, repeat entry 30's board measurements cold, rewrite `docs/ahb-bridge-design.md`, revise AE350-009 and AE350-010, and ask the user to test. Entry 29's waiting items stand.

#### Files Modified:

- firmware/apps/vid_probe/Makefile
- firmware/apps/vid_probe/main.c
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ahb_ddr3.v
- fpga/ae350_ddr3/exts_uart.sv

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---

## 32 COMMIT Unreleased 2026-11-27T11:04:30-07:00

#### Coming From:

Unreleased 8e0b08c

#### Purpose:

Measure where a cached DDR3 read's time goes with hardware latency counters, so that the read path can be redesigned from evidence rather than estimates.

#### Outcome:

The counters work and show that the read path is correct but slow by design, which the user has decided to redesign properly rather than trim. `fpga/ae350_ddr3/ddr3_perf.v` counts on PCLK the CPU's reads and writes taken by `ddr3_arb`, the PCLK a CPU read waits there, the PCLK from a read taken to its word returned, from the read taken by `ddr3_ctl` to the READ loading `dfi_phy`'s command registers (`ctrl_rd`) and from there to the word, and the longest of the first two, snapshotting the eight words every 2^10 PCLK behind a toggle; `fpga/ae350_ddr3/exts_perf.sv` is an EXTS slave at `0xe8020000` (ID `TVP1`, one wait state, ERROR on writes, unaligned addresses and offsets from 0x40) that counts bus clocks, `sd_req` beats and high clocks, bridge misses (`b_read` rises) and their high clocks and RAM port wait clocks, and copies the snapshot through a three-flop synchroniser; `ae350_sys.sv` decodes it on HADDR bit 17 beside the video and UART slaves, `tools/ddr3_write.py` wires it in `top.v`, the sweep reads both files, `firmware/include/tinyvcmi.h` names the registers and `firmware/apps/rd_lat` reads 115,200 lines three ways with video off and prints the breakdown. A throwaway bench checked the counts, the ID and the ERROR cases and caught the maxima one short, `tools/sim_ae350_ddr3.sh` passed with every mutant failing as required, and `tools/ddr3_write.py --check` was current. The twelve-seed sweep `build/ae350/p1` closed every clock on seeds 1, 5, 6, 8, 9 and 11; seed 1 (`pclk` 107.34, `bus_clk` 95.68 MHz, `ctrl.fs` sha256 `9592c1ce43e72dda...`) was loaded on the warm board, trained `error 0`, `d 1 b 2`, passed 34 memory test passes and ran `rd_lat` to completion. A 32-byte line costs about 636 ns sequential and scattered alike (about 50 MB/s, against about 466 MB/s for posted writes): about 436 ns with `sd_req` high, of which a miss round trip is about 330 ns (25 bus clocks) and each of the three line-buffer hits about 35 ns, and inside the miss 10 ns in the arbiter, about 85 ns from `ddr3_ctl` taking the read to the READ in the command registers (its FIFO, `nxt` and `cur`, then `dfi_phy`'s three-PCLK command pipeline) and 140 ns from there to the word (the PHY's fixed 12 PCLK, padded for every `rd_off`, and the controller's output register), while the DRAM itself needs about 25 ns; the remaining 200 ns per line, `sd_req` low, is mostly `ahb_ram`'s per-beat handshake, which takes every 8-byte beat as its own request and adds about two bus clocks between beats. Refresh collisions stretch a read to 67 PCLK. Screen capture on `/dev/video0` now works at the device's default 1920x1080 mode, and it showed the colour bar test with faint single-pixel columns at multiples of 160 pixels, on the bar edges, which the user confirmed are on the monitor too and are entry 31's raining columns gone static, so they are wrong words held in the frame buffer or on the fetch path. The user judged 50 MB/s a design fault rather than a tuning matter and approved redesigning the read path: a whole line fill as one burst with the remaining beats from the line buffer at zero wait states in the bus domain, then fetching ahead, then trimming the PHY padding, the crossing and the controller queue. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 32 of 100 entries.

#### Next Steps:

Plan the read path redesign for the user's approval, starting with the burst line fill across `ahb_ram.sv` and `ahb_ddr3.v`, then fetch-ahead with invalidation by overlapping writes, then the trims, keeping the counters in the image and re-running `rd_lat` after each step; read the frame buffer back against the colour bar pattern to tell whether the static columns are in memory or on the video fetch path. Entry 31's known issue and entry 29's waiting items stand.

#### Files Modified:

- firmware/apps/rd_lat/Makefile
- firmware/apps/rd_lat/main.c
- firmware/include/tinyvcmi.h
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ddr3_perf.v
- fpga/ae350_ddr3/exts_perf.sv
- fpga/ae350_ddr3/top.v
- tools/ae350_ddr3_sweep.sh
- tools/ddr3_write.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 33 COMMIT Unreleased 2026-11-27T13:30:00-07:00

#### Coming From:

Unreleased 24204e2

#### Purpose:

Answer the AE350's sequential read beats from the bridge's line buffer at zero wait states, as the first stage of the approved DDR3 read path redesign.

#### Outcome:

Sequential reads that stay in the previous beat's line now complete with no wait state, which cut a cached line read from about 636 ns to 508 to 553 ns, and the user found the board behaving as before. A first version looked the line up from HADDR in the address phase with a 27-bit tag compare and pushed misses early, and it passed the bench, but the twelve-seed sweep `build/ae350/b1` failed timing on every seed (`bus_clk` 62 to 71 MHz against 75) because the path ran from the AE350's `DDR_HADDR` through the compare to `hrdata`, so it was redesigned and `b1` deleted. In the second version `ahb_ram.sv` takes HBURST and answers a beat at once when a register says the previous accepted beat was a DDR3 read, the beat is SEQ and in the same line (HADDR[4:0] not zero, or a wrapping burst no wider than 32 bytes), and `ahb_ddr3_bus` reports the line buffer holding the line of its registered address, reading the doubleword from `lb_data` by HADDR[4:3]; NONSEQ reads keep the request and acknowledge path, whose acknowledge and read data are now combinational, and the early push was dropped. Such a beat's predecessor is a read of the same burst that waited for no queued write, and nothing is posted during a read burst, so no unmerged write can be pending, which the bench asserts at every zero-wait answer. `ae350_sys.sv` wires the new ports; `tb_ahb_ddr3.v` drives HBURST, WRAP4 and INCR4 bursts including INCR4 bursts that cross into the next line, read, write and read sequences of one line with zero to two idle clocks, and counts zero-wait answers, hazard sequences and crossing bursts against minimums; `tools/sim_ae350_ddr3.sh` replaces the `nohazard` mutant with `seqline`, which drops the same-line test. The gate passed with 54,396 reads, 37,489 writes, 19,323 zero-wait answers, 3,912 hazard sequences and 2,367 crossing bursts, with every mutant and the video bench mutants failing as required, and `tools/ddr3_write.py --check` was current. The sweep `build/ae350/b2` closed every clock on seeds 2, 5, 9 and 10; seed 2 (`bus_clk` 82.45, `pclk` 102.20 MHz, `ctrl.fs` sha256 `1279bd088636e532...`) was loaded on the warm board, trained `error 0`, `d 1 b 2`, passed 34 memory test passes, and `rd_lat` gave 538.6 ns per line for seq8, 508.0 for seq1 and 553.1 for scatter, with hit beat waits at zero, about 338 ns of port wait per line of which a miss round trip is about 325 ns, and about 200 ns per line with the port not waiting, which is not the handshake as entry 32 supposed but most likely the AE350 between cache misses. Because the CPU waits for each miss, a single sequential read stream is bound to about 130 to 150 MB/s even with fetch-ahead, so read throughput near the 466 MB/s of posted writes needs several reads outstanding, from a DMA engine or the video fetch, which the user was told. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 33 of 100 entries.

#### Next Steps:

Plan stage 2 for the user's approval: a four to eight line read buffer with several reads in flight, an asynchronous return FIFO, sequential fetch-ahead, invalidation and merging by overlapping writes, a counter for the clocks the AE350 spends between misses, and PCLK-side taps on `ddr3_arb`'s tags for entry 31's hang, with a bench mutant for each; then stage 3 (the PHY padding and the controller path) and stage 4 (the crossing). Entry 31's known issue, the static columns and entry 29's waiting items stand.

#### Files Modified:

- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ahb_ddr3.v
- fpga/ae350_ddr3/ahb_ram.sv
- fpga/ae350_ddr3/tb_ahb_ddr3.v
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 34 COMMIT Unreleased 2026-11-27T15:52:14-07:00

#### Coming From:

Unreleased c2d1e3b

#### Purpose:

Implement stage 2 of the approved DDR3 read path redesign, a multi-line read buffer with fetch-ahead and several reads in flight, and record its unfinished timing closure for an agent handoff after the user deferred the cycle.

#### Outcome:

`ahb_ddr3.v` now holds four line ways with several reads in flight, sequential fetch-ahead whose depth is set by the new read/write register `TV_PERF_PF_DEPTH` (0x40, 0 to 3, reset 2), invalidation and poisoning of ways by overlapping writes, and `w_tag` flattened to `[4*AW-1:0]`; `ddr3_arb.v` gained a `dbg` tap with per-client reads in flight, sticky stray-return flags and the tag FIFO pointers for entry 31's hang; `ddr3_perf.v` and `exts_perf.sv` add prefetch, prefetch-hit and RAM-port idle counters and snapshot words 8 to 11 (0x44 to 0x5c), exposed in `firmware/include/tinyvcmi.h`, and `rd_lat` runs each pass at depths 0 to 3. `tb_ahb_ddr3.v` adds write storms, because the queue now drains faster (305 waits against stage 1's 1963 on the same stimulus), and `tools/sim_ae350_ddr3.sh` replaces the `nomerge` mutant with `noinval`, `nopoison` and `clkeep`; the gate exits 0 with every bench passing and every mutant failing. The first twelve-seed sweep `build/ae350/c1` closed no seed: the 1024-bit `r_line` doubled the bus-side bridge LUTs (972 to 1934), and the combinational `ddr3_perf` open-read counter enables from `ctl.rdy` failed on up to eleven seeds. The line slots were then moved into a distributed RAM `slot[0:3]` in `ahb_ddr3_pclk` read through the new `r_way`/`r_slot` ports (RAM16SDP4 132 to 196), `p_open` counts from the registered strobes `o_take`/`o_back`, every `ddr3_perf` input is registered once, `top.v` was regenerated with `tools/ddr3_write.py` and `--check` passed, and the sim gate passed again. The second sweep `build/ae350/c2` also closed no seed under `tools/closure_census.py`: the perf taps no longer fail, but `bus_clk` fails on all twelve seeds (66.45 to 74.37 MHz against 75, best seed 4 at -0.11 ns) on stage 1's address-phase path from `soc.cpu.DDR_HADDR` through `soc.ram.hit` and `sd_rd` to `hrdata` in `ahb_ram.sv`, and `pclk` closes only on seeds 7 and 11, failing elsewhere on the clock enables of `arb.c_addr`, `arb.c_wdata` and `xport.cmd_we` driven from the bridge's `pop` and `cmd_ready` (up to -2.67 ns) and on the controller's existing `core.check.pr2_gt` and `core.check.hit` (up to -1.95 ns). No stage 2 image was loaded, since none closed timing; the board was last loaded with stage 1's `b2` seed 2. The user then deferred the cycle, and in the same session the open-flow build, timing, simulation, loading and HDL procedures were published as agent skills in the separate repository `aquasock/tinytang-skills`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 34 of 100 entries.

#### Next Steps:

Close stage 2's timing before any load: shorten the `bus_clk` path from `DDR_HADDR` through `soc.ram.hit` and `sd_rd` to `hrdata` in `ahb_ram.sv`, add a registered-ready skid between the bridge and `ddr3_arb` so `pop` and `cmd_ready` no longer reach the `arb.c_addr`, `arb.c_wdata` and `xport.cmd_we` enables, and address `core.check.pr2_gt` and `core.check.hit` if they still fail; rerun `tools/sim_ae350_ddr3.sh`, sweep twelve seeds into a new directory and judge it with `tools/closure_census.py`. Then load a seed that closes every clock on a warm board, run `rd_lat` against stage 1's 538.6, 508.0 and 553.1 ns per line, and hand the board to the user for testing. Stages 3 and 4, entry 31's known issue, the static columns and entry 29's waiting items stand.

#### Files Modified:

- firmware/apps/rd_lat/main.c
- firmware/include/tinyvcmi.h
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/ahb_ddr3.v
- fpga/ae350_ddr3/ddr3_arb.v
- fpga/ae350_ddr3/ddr3_perf.v
- fpga/ae350_ddr3/exts_perf.sv
- fpga/ae350_ddr3/tb_ahb_ddr3.v
- fpga/ae350_ddr3/top.v
- tools/ddr3_write.py
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 35 COMMIT Unreleased 2026-11-27T18:53:00-07:00

#### Coming From:

Unreleased 8d9a9b3

#### Purpose:

Close stage 2's timing so the four-way read buffer can be loaded, and measure it on the board against stage 1.

#### Outcome:

Stage 2 closes every clock on three of twelve seeds and roughly halves a sequential read's cost on the board. `fpga/ae350_ddr3/ahb_ram.sv` tests HWRITE before the DDR3 window compare, so the compare no longer reaches HRDATA's mux on a read's zero-wait path; the same edit fixes a defect the review found in the old block, a write accepted while `sd_zw` was high being answered with no wait state, nothing posted and its data dropped, which the bench never drove. `fpga/ae350_ddr3/ddr3_arb.v` loads its request register only while that register is empty, so `ddr3_ctl`'s ready reaches one flop instead of 314 clock enables, and its two in-flight counts register their increments before the adders; a review of the first, more elaborate form found it could lose or duplicate a request across a stall, so the single-register form is what was kept, at one request every two PCLK against the video's one per 13.9 and the CPU's one per 6.9. `fpga/ddr3_write/rd_check.v` registers the four-lane compare (`all_r`) and a per-class phase stage (`pr1`), and moves the older-pattern ROM behind the selection register into the check stage, which took `pclk` from 91 failing endpoints at -1.00 ns to 8 at -0.43 ns on the widest seed; the `clr_h` gate had to stay on `hit`, `m11` and `m19` at their own edge, because a mid-stream `arm` otherwise reported the last pre-arm comparison one cycle after the counters were zeroed. `tools/ddr3_sta.py` now times `bus_clk` and `pix_clk` as well as `pclk`, `mclk` and `core.rx.clk`, which is why the bus path had never appeared in the census; the 50 MHz pin's only sink is one IBUF whose output net is `core.rx.clk`, already timed at 20 ns. Every gate passed: `tools/sim_rd_check.sh` with a new scenario 13 (an arm mid-stream) and its `MUT_HITGATE` mutant, `tools/sim_ddr3_ctrl.sh` with its six mutants, `tools/sim_ddr3_lockstep.sh` equal to `0d3bce3` on every output, and `tools/sim_ae350_ddr3.sh` with seventeen passes including a new `MUT_LOAD` in `ddr3_arb` whose invariant catches a request loaded in the cycle it was taken. The sweep `build/ae350/d1` closed no seed but passed `bus_clk` on ten of twelve, and `build/ae350/e1`, after the counter fix, closed `pclk` on five and every clock on three: seeds 3 (106.69 MHz `pclk`, 75.09 `bus_clk`), 4 (100.68, 75.22) and 8 (102.90, 75.64), each with GB10 at all four AE350 taps, all 306 DDR3 tables equal and the 469 `DFFN`/18 `DFFNS` boundary intact. On the warm board both seeds trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2` with 7 CALIB pulses a lane, and handed over to a booting A25 (`TinyVCMI DDR3 OK 1024M-64K`, `AE350 C OK`, `LOAD`); `rd_lat` then gave, per 32-byte line, sequential-8 549.7 ns at prefetch depth 0 and 233.5 at depth 2, sequential-1 538.6 and 206.0, and scattered 583.4 at every depth, against stage 1's 538.6, 508.0 and 553.1. Seed 3 is not usable: its first video flip never acknowledged (`BAD FLIP STUCK status 00000002`) and `vid_probe` died there, while seed 8 ran 2,641 frames with 2,641 flips and LATE 0 over 45 s, and the stage 1 image `build/ae350/b2/s2` also ran clean, so the fault is that placement's and not the RTL, which no gate catches because the flip handshake is in the pixel-clock raster and not on a timed path. The board is left on seed 8 in one-wire mode with the boot ROM at `LOAD`, and the user has not yet tested it. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 35 of 100 entries.

#### Next Steps:

The user is to test seed 8's image on the HDMI picture and the flips, and a seed now needs a video-liveness check before it is loaded, since the placement with the most timing margin is the one whose flip hangs and nothing in the flow tests the pixel-clock handshake. The nine seeds that still miss `pclk` fail mostly on `glue.bist.rcnt`'s enable (up to -1.61 ns), `core.check.all_r` and `glue.ctl.rdy`, and the five that miss `bus_clk` fail on the STALL report's formatter (`soc.regs.hold`, up to -3.4 ns through the 111-character barrel shift) and on `soc.ram.hrdata`, so closing more seeds means registering the report's formatter and shortening the `rcnt` enable before anything else is attempted. Scattered reads are slower than stage 1's 553.1 ns at 583.4 and were not investigated, `docs/ahb-bridge-design.md` still describes the pre-rewrite bridge and should be rewritten now that the port's measurements exist, and the placement finding deserves a reference record of its own. Entry 31's lost DDR3 read is still open and deferred, as are stages 3 and 4, the static columns and entry 29's waiting items.

#### Files Modified:

- fpga/ae350_ddr3/ahb_ram.sv
- fpga/ae350_ddr3/ddr3_arb.v
- fpga/ddr3_write/rd_check.v
- fpga/ddr3_write/tb_check.v
- tools/ddr3_sta.py
- tools/sim_ae350_ddr3.sh
- tools/sim_rd_check.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 36 COMMIT Unreleased 2026-11-27T18:56:00-07:00

#### Coming From:

Unreleased 361b474

#### Purpose:

Record the user's acceptance of stage 2's board result, which entry 35 left as not run.

#### Outcome:

The user reports the HDMI picture perfect on seed 8 of `build/ae350/e1`, and the full `video_test` run agrees: 48,348 bytes loaded in 0.26 s, the 1280x720 test screen on both pages, then 3,601 frames and 3,601 flips over 60 s with `LATE` 0 at every one-second report, ending `TinyVCMI VIDEO OK` and `TinyVCMI EXIT 0`, with a full-frame fill of 27,785 us against 73,000 before entry 33. That completes the cycle's evidence, so entry 35's `User Test: NOT RUN` is superseded by this entry rather than rewritten, and stage 2 of the read path redesign is accepted on the board. The board is left on seed 8 (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`, `pclk` 102.90 MHz, `bus_clk` 75.64) in one-wire mode, trained, with the boot ROM waiting for a program; the desktop is not restored. Nothing was built, rebuilt or reloaded for this entry. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 36 of 100 entries.

#### Next Steps:

The next cycle's largest lever on closure is the STALL report's formatter, `soc.regs.hold` through the 111-character barrel shift, which is up to 3.4 ns over on the five seeds that miss `bus_clk`; then `glue.bist.rcnt`'s enable (-1.61 ns on four), `core.check.all_r` and `glue.ctl.rdy`. A seed must then pass a video-liveness check before it is loaded, since seed 3 closed with the most margin and its flip never acknowledged while seed 8 ran 3,601 flips clean, and nothing in the flow tests the pixel-clock handshake. Scattered reads at 583.4 ns are slower than stage 1's 553.1 and unexplained, `docs/ahb-bridge-design.md` still describes the pre-rewrite bridge, and the placement-dependent flip hang deserves a reference record. Entry 31's lost DDR3 read is still open and deferred, as are stages 3 and 4, the static columns and entry 29's waiting items.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: PASS

---

## 37 COMMIT Unreleased 2026-11-27T20:18:00-07:00

#### Coming From:

Unreleased 61c660a

#### Purpose:

Begin cycle C by porting SDL2 to the AE350 as G1 requires, and hand the unfinished result to the next agent at the user's direction.

#### Outcome:

SDL2 2.32.10 now builds for the AE350 and links into a program that reaches the video driver, but G1 is not met: the first program traps inside SDL after `VideoInit`, and the board's link was left unreliable. `tools/build_sdl2.sh` fetches the pinned release, applies three patches under `firmware/sdl`, compiles SDL's own source list with `-march=rv32imac_zicsr_zifencei -mabi=ilp32` and archives `libSDL2.a` (99 objects, 22.9 MB) reproducibly; the patches are the RV32A `amoswap.w.aq` spinlock SDL otherwise rejects with "please implement for your platform", the dynamic API off for bare metal as SDL does for PS2 and PSP, and the driver's registration in SDL's bootstrap table. Following MiSTer's shape (`sdl-driver/mister`, read at `76e1e1c`) the drawing is SDL's own software renderer and only the platform hooks are ours: `firmware/sdl/SDL_tinyvcmivideo.c` reports 1280x720 ARGB8888, hands out the back DDR3 page at `0x7f000000` as the window framebuffer, and turns `UpdateWindowFramebuffer` into a `TV_VID_BASE` move with a D-cache write-back before it; `firmware/sdl/SDL_systimer_tinyvcmi.c` takes the clock from `mcycle` at 750 MHz. The config is `HAVE_MALLOC`, so SDL shims onto newlib rather than carrying dlmalloc, and the generic thread backend supplies mutexes and semaphores while `SDL_THREADS_DISABLED` keeps `SDL_CreateThread` from pretending to start one; audio is off because it is deferred. `firmware/apps/sdl_test` builds at 566 KB and on the board printed `TinyVCMI SDL 2.32.10` and `INFO: tinyvcmi: VideoInit` before `BAD TRAP C=`, whose cause and address were lost because `tv_put_hex` emitted nothing and the loader closes the port on a `BAD` line. Two defects in this cycle's own work were found and fixed: clearing `SDL_PREALLOC` told SDL it owned pixels it did not, so `SDL_FreeSurface` would have freed a DDR3 address, and enabling the raster in `VideoInit` left whatever the DDR3 held on screen for good if the program then died, which is the likely source of the distorted pixels the user saw, so the raster now starts on the first completed flip. `THIRD_PARTY.md` was added because PROV-001 requires an inventory once implementation begins and because SDL2's zlib licence and this project's three patches to it have to be recorded: SDL's source is fetched and ignored, only `firmware/sdl` is committed, and the new driver files carry the zlib identifier rather than the project's. The user reported the HDMI showing something after the driver initialised and later distorted pixels, which is not acceptance. The board was loaded with seed 8 and trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2` before each run, but its UART became unreachable partway through this cycle: the FT2232 re-enumerated during one load and both channels then answered nothing to command `0x01`, so the last runs could not be completed, and the board's final state is unknown. Nothing was committed before this entry. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 37 of 100 entries.

#### Next Steps:

Establish the board's link before anything else: power-cycle the Tang, confirm the TinyTang console or the FT2232 answers, load `build/ae350/e1/s8/ctrl.fs`, train and hand over, since nothing can be measured on the board until it replies. Then find the trap that follows `VideoInit`, starting with the two decode paths rather than SDL's internals: make `tv_put_hex` in `firmware/common/uart.c` actually emit before `tv_rt_reboot` (it printed nothing, so the cause, EPC and trap value were lost), and capture the full line by wrapping `load_ae350.py`'s `Board.check_line` so it does not close the port on `BAD`. The three candidates in order are `SDL_GetNumVideoDrivers` beside the patched bootstrap table, SDL's display-mode and window-framebuffer path through `SDL_AddBasicVideoDisplay`, and the first `SDL_FillRect`'s blitter selection; the step markers `step A` to `step D` in `firmware/apps/sdl_test/main.c` are already in the binary and will name the next one. With the trap fixed, G1's remaining work is the second half of the gate, drawing the same pattern through the engine's blitter path, and only then the frame-time measurement the plan asks for. `docs/vcmi-port-plan.md`'s cycle C should also be corrected: it names SDL_image and SDL_ttf, but VCMI's `client/renderSDL` references 170 distinct SDL and TTF symbols and the whole engine 260, MiSTer vendors SDL2 2.32.10 rather than writing a shim, and `libSDL2.a` at 566 KB of text in one program is already a size the image's linker and the loader's 3 s per 575 KB should be checked against. Entry 36's closure and video-liveness findings stand, and nothing in the pending list has changed except that the STALL formatter and `glue.bist.rcnt` are still the largest closure levers.

#### Files Modified:

- THIRD_PARTY.md
- firmware/apps/sdl_test/Makefile
- firmware/apps/sdl_test/main.c
- firmware/sdl/SDL_config.h
- firmware/sdl/SDL_config_tinyvcmi.h
- firmware/sdl/SDL_systimer_tinyvcmi.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/SDL_tinyvcmivideo.h
- firmware/sdl/sdl2-baremetal-dynapi.patch
- firmware/sdl/sdl2-riscv-atomics.patch
- firmware/sdl/sdl2-tinyvcmi-bootstrap.patch
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---

## 38 COMMIT Unreleased 2026-11-27T21:24:58-07:00

#### Coming From:

Unreleased 434d4a2

#### Purpose:

Find and fix the fault that stopped entry 37's `sdl_test` after `VideoInit`, as the user approved, so that SDL2 draws and flips on the board.

#### Outcome:

SDL2 now draws and flips on HDMI through the `tinyvcmi` driver, which the user accepted as clean, and the fault was two defects of entry 37's port and one undocumented property of the A25. The board's link had come back on its own when the FT2232 re-enumerated at 20:21, but the FPGA answered core ID `0x00`, so seed 8 of `build/ae350/e1` (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`) was reloaded, accepted on `DONE` in the loader's raw output, and before every run trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2` and passed the 60 s soak and hand-over, warm and powered from the host's 5 V over USB-C OTG. The trap report was made independent of the memories it reports on: `firmware/rt/crt0.S` now holds `tv_rt_trap_entry`, which prints `BAD TRAP` with `mcause`, `mepc`, `mtval`, `ra`, `sp`, `gp` and `mstatus` using only immediates, computed hex digits and the UART's registers, marks the report in `mscratch` and prints `BAD TRAP2` and stops on a trap inside it, replacing the C `tv_rt_trap`, whose strings and hex table were in the DDR3; `firmware/apps/pma_probe/probe.S` jumps to it, and `tools/load_ae350.py --hold-on-bad S` keeps printing after a `BAD` or `NOBOOT` line. Rerun, `sdl_test` did not trap but spun inside `SDL_CreateWindow` with no STALL report, and `SDL_TRACE=1 tools/build_sdl2.sh DIR` was added to build SDL with `-finstrument-functions` and the hook `firmware/sdl/SDL_trace_tinyvcmi.c`, which prints each function entry straight to the UART while a program sets `tv_sdl_trace`; its trace ended entering `SDL_AtomicTryLock` from `SDL_malloc`, so entry 37's one-instruction `amoswap.w.aq` spinlock never returned. The new `firmware/apps/amo_probe` showed why, recorded as AE350-011: with the D-cache on, AMOs and LR/SC are correct on resident lines in the DDR3 and the block RAM, but on a line just written back and invalidated a bare AMO never returns, LR returns the value without allocating the line so 1,000 SC retries all fail, and an ordinary load first makes both correct, while any AMO with the D-cache off never returns. `firmware/sdl/sdl2-riscv-atomics.patch` now loads the lock word and runs `lr.w.aq`/`sc.w` on every pass, `tools/build_sdl2.sh` refuses a tree extracted under an older patch, and the probe's hanging cases build only with `make HANG=1`. `sdl_test` then passed with a picture the user called flickery, and a capture of `/dev/video0` at 1280x720 showed the raster alternating between never-drawn grey noise and the page being drawn: SDL builds `window->surface` itself over the pointer `CreateWindowFramebuffer` returns, while the driver flipped the pixels of a private surface nothing drew into. `firmware/sdl/SDL_tinyvcmivideo.c` now hands out the back page and repoints `window->surface->pixels` at the new back page after each flip, which matches SDL's renderer contract that the back buffer is undefined after a present, and `sdl_test` reads the page `TV_VID_BASE` shows after every present and fails unless the moving box and bar 1 are there. Its Makefile also pointed its include path at a nonexistent `build/sdl/port`, so the app had compiled against SDL's stock minimal config while the library used `firmware/sdl/SDL_config_tinyvcmi.h`, and it now includes `firmware/sdl`. On the board `sdl_test` (ELF SHA-256 `de60708aa63eb62a33e7d1fbefa01c09e0a6394d8abd070058fe1ec838d1fde8`) drew 1,620 rects and flipped 180 frames in 11.98 s, 45 us of drawing calls and 66.5 ms of present a frame, about 15 fps because the software renderer rasterises the whole screen at present time, with the shown page right on all 180 frames, `LATE` 1, `TinyVCMI G1 PASS` and exit 0; twelve consecutive captured frames all showed the full pattern, and the user reported it clean. Every other app and the boot ROM rebuild under the new runtime, and with the trace option in the script the normal SDL build still reproduced entry 37's 99 objects byte for byte, before the spinlock and driver changes. `docs/vcmi-port-plan.md`'s cycle C now names SDL2 as the vendored upstream release beside MiSTer's SDL2 2.32.10, SDL2_ttf 2.24.0, SDL2_image 2.8.12 and SDL2_mixer 2.8.1, with a recount of 266 `SDL_` and 49 `TTF_`/`IMG_`/`Mix_` identifiers of which only three are `IMG_`, and the load-time budget of 567 KB in 3.1 s; a new runtime item records that `std::atomic` compiles to AMOs while `shared_ptr` with this libstdc++ does not. `THIRD_PARTY.md` describes the new patch and the trace hook, and AE350-011 was added to `.ai/core-reference.md`. The board is left in one-wire mode with seed 8 trained, the raster off and the boot ROM at `LOAD`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, validated the new record against the reference schema with every YAML block parsing and 111 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 38 of 100 entries.

#### Next Steps:

G1's second half is next: draw the same pattern through the path VCMI uses, a streaming `ARGB8888` texture locked and written as a surface and presented with `SDL_RenderCopy` (VCMI-004), and measure the frame time the plan asks for, against this cycle's 66.5 ms for full-screen fills. Before any engine code, decide with the user how cycle D removes AMOs from the engine (AE350-011): the `rv32imc` multilib with `__atomic_*` as plain loads and stores, or a RAM port change once the A25's bus atomic is understood. The present cost, the whole screen rasterised and written back each frame, is the write path's again and is the case for SDL's dirty-rectangle and cache-off fill paths (AE350-010). Entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, stages 3 and 4 of the read path, the static columns and entry 29's waiting items stand.

#### Files Modified:

- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/amo_probe/Makefile
- firmware/apps/amo_probe/main.c
- firmware/apps/pma_probe/probe.S
- firmware/apps/sdl_test/Makefile
- firmware/apps/sdl_test/main.c
- firmware/rt/crt0.S
- firmware/rt/syscalls.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/SDL_tinyvcmivideo.h
- firmware/sdl/SDL_trace_tinyvcmi.c
- firmware/sdl/sdl2-riscv-atomics.patch
- tools/build_sdl2.sh
- tools/load_ae350.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 39 COMMIT Unreleased 2026-11-27T21:31:41-07:00

#### Coming From:

Unreleased 609b584

#### Purpose:

Bring the README up to date with the project's state since v0.1.0 and with the latest measurements of the DDR3 as the A25's memory, at the user's request.

#### Outcome:

The README, last revised at entry 15 and describing only the v0.1.0 controller, now states the current state (the AE350 running from the DDR3, 1280x720 scanout, SDL2 drawing and flipping) and carries a section of the A25's DDR3 results against the first image that ran it, with what changed and the limits still measured; the v0.1.0 section is kept, and short build and run notes and a pointer to `THIRD_PARTY.md` were added. So that every figure is from the image the README names, `write_cost`, `vcmi_bench`, `rd_lat` and `ddr3_test` were rebuilt from `609b584` and run again on seed 8 of `build/ae350/e1` (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`), still trained and handed over from entry 38, warm and powered from the host's 5 V over USB-C OTG, every run exiting 0. Against the first image (entries 17, 23 and 24) a dependent miss over 4 MiB is 437.3 cycles against 503.0, a streamed line read 154.4 against 477.2, a stored line with write-back 180.2 against 662.6, a sequential line read 175.0 against 513.3, a full-line store 180.4 with the video off and 234.4 with the 720p raster running against 738.0, a 32-bit whole-screen fill 36.0 ms against 113 ms, and the A25's 1022 MiB array test 35.65 s a seed against 102.95 s, with 0 failures on both seeds; `rd_lat`'s per-line figures at prefetch depths 0 to 3 reproduced entry 35's to 0.1 cycle. Two defects in `firmware/apps/write_cost` were found and worked around in the README rather than fixed in this documentation cycle: it never writes `TV_VID_CTRL` although it prints "video off", so a run after `vcmi_bench`, which leaves the raster on, measures with scanout, which is why the unlogged run at 19:02 after entry 36 gave 233.0 cycles where this cycle's gave 180.4, as a run of `vcmi_bench` then `write_cost` confirmed at 234.4; and its ns column prints cycles per line, not nanoseconds, so the README converts at 750 MHz. The alpha blend measured 152.4 cycles where the 19:02 build of the same source gave 138.9, which the README attributes to the program's placement. `AE350-004`, `AE350-006`, `AE350-007` and `AE350-009` in `.ai/core-reference.md` still hold the first image's figures, and `docs/vcmi-port-plan.md`'s redraw budget and `docs/ahb-bridge-design.md` are older than the current bridge; none was revised here. The board is left in one-wire mode with seed 8 trained, the raster off after `rd_lat` and `ddr3_test`, and the boot ROM at `LOAD`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 39 of 100 entries.

#### Next Steps:

Fix `firmware/apps/write_cost` to set the video state it reports and to print nanoseconds, then revise `AE350-004`, `AE350-006`, `AE350-007` and `AE350-009` in place with this cycle's figures and rewrite `docs/ahb-bridge-design.md` and the port plan's redraw budget to match the current bridge. Entry 38's next steps stand: G1's second half through a streaming texture and `SDL_RenderCopy`, and the user's decision on removing AMOs from the engine (AE350-011), with entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, stages 3 and 4 of the read path, the static columns, the unexplained scattered-read cost and entry 29's waiting items.

#### Files Modified:

- README.md

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 40 COMMIT Unreleased 2026-11-27T21:38:48-07:00

#### Coming From:

Unreleased 5921d20

#### Purpose:

Bring the reference records, the bridge document and the port plan up to the current bridge's measurements, and fix the `write_cost` defects entry 39 found, as the user approved.

#### Outcome:

The documentation now describes the bridge as built and measured, and one of its earlier conclusions is reversed: turning the D-cache off around a store-only pass, which entry 28 found worth 1.42 times, is now slower than the cache. To revise the records from the image they describe, `write_depth` and `pma_probe` were run on seed 8 of `build/ae350/e1` (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`), still trained and handed over from entry 38, warm and powered from the host's 5 V over USB-C OTG, both exiting 0: a full line stored costs 187.1 cycles cached and 319.9 with the D-cache off, a whole-screen store-only pass 27 ms against 49 ms and a copy 881.8 against 1,020.0 cycles a line; a dirty line's write-back in an eviction stream 62.8 cycles, 15.7 a transfer, against 39.9 for one uncached store, so posted writes overlap; one uncached word read 131.2; K = 2 to 8 fresh-line stores 180.0 a line each; the frame buffer's range 179.8 and 175.8 cycles a line against 179.8 and 175.7 for ordinary DDR3; and the CSR dump and `cbo` results identical to entry 28's. `firmware/apps/write_cost` now turns the video off itself, prints nanoseconds rather than cycles in its ns column and its ratio as a ratio, and run straight after `vcmi_bench`, which leaves the raster on, it gave 180.4 cycles and 240 ns a line where the unfixed program had given 234.4. AE350-004, AE350-006, AE350-007, AE350-009 and AE350-010 in `.ai/core-reference.md` were revised in place with entries 39 and 40's figures, each with a revision note keeping the first image's figures, with their fast-index lines and three routing questions updated; AE350-009's revision corrects entry 27's reading of the 374.9-cycle E5 figure as an uncached line read, since E5 reads one word. `docs/ahb-bridge-design.md` was rewritten from the RTL's own comments as the bridge as built (`ahb_ram`'s posted writes and zero-wait sequential reads, the 16-entry ordered queue, the four ways with `cl`, prefetch, invalidation and poisoning, `ddr3_arb` and the reset rule), with the serialised bridge, the proposal's predictions and the as-built figures side by side, the simulation gates and mutants as `tools/sim_ae350_ddr3.sh` runs them, and the open items. `docs/vcmi-port-plan.md`'s redraw-budget section now leads with the current drawing and line costs and their consequences, that fills reach 27.8 fps with the raster on and reads are now the expensive half, and condenses entries 23 to 28 into a short history; cycle B is marked done, cycle C in progress, cycle G is now the read path, G1's first half is recorded, and the decisions list replaces the finished write-path choice with the atomics choice from entry 38 and the timing of read path stages 3 and 4. The comment on `tv_dcache_save_off` in `firmware/include/tinyvcmi.h` now says it does not pay and is kept for the probes, and the README carries the `write_cost` correction and a "keep the D-cache on" limit. Every program that includes `tinyvcmi.h` and the boot ROM rebuild; all YAML in the reference parses with 111 unique record IDs. The board is left in one-wire mode with seed 8 trained, the raster off and the boot ROM at `LOAD`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the five revised records against the reference schema, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 40 of 100 entries.

#### Next Steps:

Entry 38's next steps stand: G1's second half, drawing through a streaming texture and `SDL_RenderCopy` as VCMI does and measuring the frame time, and the user's choice of how the engine is built without AMOs (AE350-011), for which the plan recommends the `rv32imc` multilib. Read path stages 3 and 4 wait on that measurement, and the copy's cost of about four fills and the scattered reads' 583.4 ns should be explained before either is built. Entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- README.md
- docs/ahb-bridge-design.md
- docs/vcmi-port-plan.md
- firmware/apps/write_cost/main.c
- firmware/include/tinyvcmi.h

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: N/A

---

## 41 COMMIT Unreleased 2026-11-27T21:51:39-07:00

#### Coming From:

Unreleased e2fe554

#### Purpose:

Trial building runtime programs and SDL2 without the A extension, the option the user chose for keeping hardware atomics out of the engine (AE350-011), and adopt it once the trial passes.

#### Outcome:

Runtime programs and SDL2 are now built for `rv32imc_zicsr_zifencei` with every atomic in software, verified on the board, and the trial found a second, unexplained cost in the A25's fences. `firmware/rt/atomic.c` implements libatomic's sized and generic `__atomic_*` functions for 1, 2, 4 and 8 bytes and any size, `__atomic_test_and_set`, `__atomic_clear`, `__atomic_is_lock_free` and the `__sync_*` builtins, under their ABI names through asm labels, each as a plain read-modify-write with machine interrupts masked, which is atomic because the A25 is the only hart. `firmware/rt/rt.mk` takes `RT_MARCH`, now defaulting to `rv32imc_zicsr_zifencei` so that the toolchain's `rv32imc/ilp32` newlib and libstdc++ are linked, adds `atomic.c` to the runtime and fails the link of any A-free image containing an AMO, LR or SC, which a throwaway program with one `amoswap.w` proved; `amo_probe` keeps `rv32imac`, and the boot ROM, which has its own flags and no atomics, was not changed. `tools/build_sdl2.sh` takes `SDL_MARCH` with the same default, and `firmware/sdl/SDL_config_tinyvcmi.h` sets `HAVE_GCC_ATOMICS` when the A extension is absent, since SDL otherwise stops at its `#error`, so SDL's atomics become three `__sync` calls into `atomic.c`; an `rv32imac` build is unchanged and still uses the patched spinlock. A survey found no lock-free assumption in oneTBB 2022.3.0 or the Boost libraries VCMI uses, and that VCMI's `std::atomic` is on `int32_t`, `int`, `int64_t`, `bool` and enums. The new `firmware/apps/atomic_test` runs every `std::atomic` operation at 1, 2, 4, 8 and 12 bytes, `atomic_flag`, an enum, `shared_ptr` and the `__sync` builtins, each on a line just written back and invalidated, the case that hangs an AMO, and on seed 8 of `build/ae350/e1` (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`), still trained and handed over from entry 38, warm and powered from the host's 5 V over USB-C OTG, it reported 0 of 97 wrong on every run. Its timing showed a `seq_cst` `fetch_add` at 1,470 cycles against 22 relaxed, and further loops found why, recorded as AE350-012: a fence that orders writes costs 3 to 8 cycles alone but 1,431 to 1,500 after a store to the DDR3, 1,400 after a store to the block RAM and 1,170 after a load, while `fence r,rw` after a load costs 4, so the cost is the core's and not the bridge's, and its cause is unknown. `atomic.c` therefore uses compiler barriers, which meet every memory order with one hart, and a `seq_cst` `fetch_add` now costs 20 cycles, a 64-bit one 26 and a CAS loop 30; GCC still puts such fences inline around `seq_cst` atomic loads and stores and before release stores, with or without the A extension. With the defaults switched every app built and passed the link check, both SDL libraries were rebuilt, and on the board `atomic_test` passed again, `sdl_test` gave `G1 PASS` with the shown page right on 180 frames at 66.5 ms, `video_test` ran 3,601 flips in 60 s with `LATE` 0, `write_cost` gave 180.4 and 175.0 cycles a line and `vcmi_bench` a fill of 29.2 cycles a pixel, the `rv32imac` builds' figures. AE350-011 was revised in place with the chosen build and its verification, AE350-012 was added, `docs/vcmi-port-plan.md` records the decision and a new fences item and replaces the atomics decision with the fences one, the README's limits say the same, and `THIRD_PARTY.md` says the spinlock patch serves only an A build. The board is left in one-wire mode with seed 8 trained, the raster on after `vcmi_bench`, and the boot ROM at `LOAD`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the revised and new records against the reference schema with 112 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 41 of 100 entries.

#### Next Steps:

G1's second half is next: draw through a streaming texture and `SDL_RenderCopy` as VCMI does and measure the frame time. When the engine is built, build it and its libraries for `rv32imc` as the runtime is, and count the fences it executes before deciding, with the user, whether to leave GCC's inline fences, build with the Ztso mapping or weaken the engine's memory orders (AE350-012); why the A25's fences cost so much is worth a probe of its own. Read path stages 3 and 4, the copy's cost, the scattered reads, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- README.md
- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/amo_probe/Makefile
- firmware/apps/atomic_test/Makefile
- firmware/apps/atomic_test/main.cpp
- firmware/rt/atomic.c
- firmware/rt/rt.mk
- firmware/sdl/SDL_config_tinyvcmi.h
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 42 COMMIT Unreleased 2026-11-27T21:57:55-07:00

#### Coming From:

Unreleased 73eb29c

#### Purpose:

Complete gate G1 by drawing the test pattern through the presentation path VCMI 1.7.5 uses and measuring its frame time.

#### Outcome:

G1's second half passes on the board and shows where a VCMI frame's time goes. `firmware/apps/sdl_test` now runs a second pass after the renderer pass, copying MiSTer-VCMI's `client/renderSDL/ScreenHandler.cpp` (VCMI-004): a streaming `ARGB8888` texture locked once and aliased by a screen surface, each frame drawn into that surface with SDL's blitter (an `SDL_FillRect` clear, the eight bars, an opaque 64x64 sprite blit, a half-transparent sprite blit and the moving box), then `SDL_RenderCopy` of the whole texture with `SDL_RenderFlush`, and `SDL_RenderPresent`, each part timed; after every present the page the raster shows is read back and must hold the box, bar 1 and the opaque sprite, a check both passes now share. Built for `rv32imc` (ELF SHA-256 `c8c2fac45ffbfa4cbaac273ec5302820f6d5aba7085e8df29c11ff97e13d9321`) and run on seed 8 of `build/ae350/e1` (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`), still trained and handed over from entry 38, warm and powered from the host's 5 V over USB-C OTG, the renderer pass gave 66.6 ms a frame as before and the engine pass 183.4 ms, about 5.5 fps: 58.0 ms of drawing, 123.9 ms of `SDL_RenderCopy` and flush, which copies the whole texture onto the window surface and matches `vcmi_bench`'s full-screen copy, and 1.5 ms of present, with the shown page right on all 180 frames of each pass, `TinyVCMI G1 PASS` and exit 0. Twelve consecutive frames captured from `/dev/video0` during the engine pass all showed the bars, the box, the checker sprite and the alpha sprite as dark red over black. The proposed fix, allocating the texture in the frame-buffer pages so that presenting is a page flip, does not fit VCMI: `WindowHandler::simpleRedraw` draws only the top window into a screen surface VCMI keeps for the whole run, so the surface must keep its content between frames and cannot alternate pages. Asked to choose, the user chose a single buffer with no copy, the texture being the page the raster shows and presenting only the cache write-back, accepting that a half-drawn update may show, over a fabric copy engine or dirty-region copies, and chose to commit G1 without watching it, so the user test was not run. `docs/vcmi-port-plan.md` records G1 as passed with these figures. The board is left in one-wire mode with seed 8 trained, the raster off and the boot ROM at `LOAD`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 42 of 100 entries.

#### Next Steps:

Build the single-buffered present the user chose: make the streaming texture's pixels the page the raster shows and `SDL_RenderCopy` of that texture over the whole window a no-op in SDL's software renderer, so that presenting is the cache write-back, then measure the engine pass against this entry's 183.4 ms and look at the picture for torn updates on HDMI. The fence decision (AE350-012), read path stages 3 and 4, the copy's and scattered reads' costs, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- docs/vcmi-port-plan.md
- firmware/apps/sdl_test/main.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 43 COMMIT Unreleased 2026-11-27T22:05:21-07:00

#### Coming From:

Unreleased 40603dd

#### Purpose:

Remove the full-screen `SDL_RenderCopy` from VCMI's present by showing its texture itself on a single-buffered display, as the user chose in entry 42.

#### Outcome:

VCMI's presentation path no longer copies the screen, and the user saw its incremental updates clean on HDMI. The new `firmware/sdl/sdl2-tinyvcmi-zerocopy.patch`, applied by `tools/build_sdl2.sh` and compiled only with the `tinyvcmi` driver, changes SDL's software renderer in two places: `SW_CreateTexture` makes a streaming texture the size and format of the window over the window surface's own pixels, and `SDL_RENDERCMD_COPY` skips a copy whose source pixels and pitch are the window surface's, with identical rectangles, no blending and no colour or alpha modulation, since it would copy memory onto itself. `firmware/sdl/SDL_tinyvcmivideo.c` is now single-buffered, its window surface always the page at `0x7f000000` and a present only the D-cache write-back, the raster started on the first, with no wait for vertical blank since nothing flips. `firmware/apps/sdl_test` fails if the texture is not the shown page, gains an update pass that draws the frame once and then for 600 frames, paced to the raster, restores only the box's old rectangle from a background copy and draws the box anew, as VCMI's `simpleRedraw` does, and skips any sample of its shown-page check that the box covers. On seed 8 of `build/ae350/e1` (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`), still trained and handed over from entry 38, warm and powered from the host's 5 V over USB-C OTG, `sdl_test` (ELF SHA-256 `825d230404515362350bf00aea8e1cfd108011b370fb72cef6d28615211487b2`) gave the renderer pass 55.7 ms a frame against 66.6, the full-redraw engine pass 57.1 ms against 183.4, of which `SDL_RenderCopy` and flush are now 28 us against 123.9 ms and the present 90 us, and the update pass 3.05 ms a frame, with the shown page right on every frame of all three passes, `TinyVCMI G1 PASS` and exit 0, the full-redraw passes to within 0.1 ms over three runs and the update pass identically over the two that had it. Captures from `/dev/video0` showed the expected cost: the two full-redraw passes, which clear and redraw the whole screen every frame, tear badly, with frames caught half drawn or blank, while twelve consecutive frames of the update pass were whole with the box moving one step a frame. The user watched the last run and reported the last 10 seconds, the update pass, perfect. VCMI-004 in `.ai/core-reference.md` was revised in place, its consequence's page-flip proposal replaced by the measured single-buffered present and its statement given `simpleRedraw`'s persistent surface; `docs/vcmi-port-plan.md`'s G1 and `THIRD_PARTY.md`'s patch list were updated. The board is left in one-wire mode with seed 8 trained, the raster on the test's last frame and the boot ROM at `LOAD`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the revised record against the reference schema with 112 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 43 of 100 entries.

#### Next Steps:

The SDL side of cycle C is ready for the engine: next are SDL_ttf and a minimal SDL_image for what `IMG_Load_RW` is handed, then cycle B's runtime pieces the engine needs (the cooperative thread shim, the read-only file layer and the event loop) and the asset delivery choice, before cycle D builds VCMI for `rv32imc`. A full-screen redraw still tears and costs about 57 ms, which is the drawing itself; if tearing on total redraws proves objectionable in the engine, the fabric copy engine of entry 42 remains the fix. The fence decision (AE350-012), read path stages 3 and 4, the copy's and scattered reads' costs, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/sdl_test/main.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-zerocopy.patch
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 44 COMMIT Unreleased 2026-11-27T22:15:09-07:00

#### Coming From:

Unreleased f191b1d

#### Purpose:

Build SDL2_ttf and SDL2_image for the AE350 as VCMI uses them, the next part of cycle C the user approved, and prove them on the board.

#### Outcome:

SDL2_ttf 2.24.0 with its vendored FreeType 2.13.2 and SDL2_image 2.8.12 now build for `rv32imc` and render and decode correctly on HDMI, which the user saw. A survey of VCMI 1.7.5 at `6901839` found it uses about twenty `TTF_` calls on plain TrueType Noto fonts (`config/fonts.json`, `Mods/vcmi`) and SDL_image only for `IMG_Load_RW` of images that are not H3 PCX and `IMG_SavePNG`, and MiSTer-VCMI's `scripts/build-deps.sh` gave the proven options. The new `tools/build_sdl2_addons.sh` fetches both release tarballs and VCMI's `NotoSans-Medium.ttf`, each with a SHA-256 pinned and equal to MiSTer-VCMI's independent copy, and builds `libSDL2_ttf.a` (FreeType's base, bitmap, glyph, stroker and synthetic-bold files, and the autofit, truetype, sfnt, psnames, smooth and raster modules, 19 objects) and `libSDL2_image.a` (the stb backend for PNG and JPEG, CMake's default BMP, GIF, LBM, PCX, PNM, QOI, SVG, TGA, XCF, XPM and XV loaders, PNG and JPEG saving, 20 objects) beside `libSDL2.a` in about 11 s; FreeType's module list and options are TinyVCMI's headers in `firmware/sdl/freetype`, selected through `FT_CONFIG_MODULES_H` and `FT_CONFIG_OPTIONS_H`, with zlib, bzip2, PNG, Brotli and HarfBuzz off as SDL_ttf's CMake sets them, so no source was patched. The new `firmware/apps/ttf_test` (ELF SHA-256 `7ed9d70e8658dc3ff5eafd4021d5bf030b1850b04b277edc6f2c8f48e7042e18`, 1.56 MB of text with the 601,272-byte font embedded by `objcopy`, loaded in 8.4 s) sets up VCMI's software-renderer screen on the zero-copy path, opens the font with `TTF_OpenFontRW` and mono hinting in about 2 ms, checks the metrics, `TTF_SizeUTF8` and `TTF_GlyphIsProvided`, draws five 28-point lines blended plain, bold and italic, solid and in UTF-8, each in 9 to 17 ms, and requires their glyph pixels on the shown page, then round-trips a 64x48 pattern through memory as PNG (4,055 bytes, 20.7 ms, exact), BMP (12,410 bytes, 1.2 ms, exact) and JPEG (2,082 bytes, 23.1 ms, mean error 0.35) and shows all three. On seed 8 of `build/ae350/e1` (`ctrl.fs` SHA-256 `6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6`), still trained and handed over from entry 38, warm and powered from the host's 5 V over USB-C OTG, it reported `TTF OK, 0 wrong` and exit 0 on all three runs, and frames captured from `/dev/video0` showed the five lines, with é, ñ, ö, ß and Å drawn, and the three decoded patterns equal to the originals; the user reported that it looks good. The first run's 15-second hold, a loop reading only the cycle counter, drew fifteen `STALL:` reports and then exited normally: `ae350_sys.sv`'s watchdog counts bus clocks in which no port accepts a transfer, not, as entry 31 described it, clocks in which a port holds `HREADY` low, so a program running from its caches with no bus access for about 1.8 s reads to it as a stopped CPU, and the report's own state showed nothing pending in the DDR3 path. The hold now polls the video unit's frame counter, and the later runs drew no report. `THIRD_PARTY.md` records SDL2_ttf, FreeType under its GPL option, SDL2_image with the licences of its bundled `stb_image`, `miniz`, `tiny_jpeg`, `nanosvg` and `qoi`, and the OFL font as test data not committed; `docs/vcmi-port-plan.md` and the README record the libraries. The board is left in one-wire mode with seed 8 trained, the test's last picture shown and the boot ROM at `LOAD`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 44 of 100 entries.

#### Next Steps:

Cycle C's last piece is input: decode TinyTang's mouse and keyboard frames (INPUT-002, PROT-003) into SDL events in the `tinyvcmi` driver's `PumpEvents`, which needs a link mode this image's UART does not yet have. Then cycle B's runtime pieces the engine needs, the cooperative thread shim, the read-only file layer and the event loop, and the asset delivery choice, before cycle D builds VCMI for `rv32imc`. A program idling from its caches for more than about 1.8 s will draw false `STALL:` reports; if the engine's waits do that, the watchdog should count only clocks with a transfer waiting, a fabric change. The fence decision (AE350-012), read path stages 3 and 4, the copy's and scattered reads' costs, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- README.md
- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/ttf_test/Makefile
- firmware/apps/ttf_test/main.c
- firmware/sdl/freetype/ftmodule_tinyvcmi.h
- firmware/sdl/freetype/ftoption_tinyvcmi.h
- tools/build_sdl2_addons.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 45 COMMIT Unreleased 2026-11-27T22:26:56-07:00

#### Coming From:

Unreleased 87fef58

#### Purpose:

Bring TinyVCMI's AE350 image and programs up in 2-wire mode through TinyTang, the first cycle of the plan the user approved for running VCMI on the Heroes III data on the card.

#### Outcome:

The whole board path now works in 2-wire mode with no change to the image or the tools. The user rebooted the board into 2-wire mode, TinyTang's console enumerating as `ffff:5454` on `/dev/ttyACM1` beside the ESP32 on `ttyACM0`, and `ls` on it showed the game data on the card at `/root/media/vcmi/data`, its seven `Data` files at the sizes of MiSTer-VCMI's extracted copy, with `Maps` and `Mp3`. The card already held `/root/cores/console138k/tinyvcmi.bin`, and reading it back with `tangget` (4,751,744 bytes in 0.8 s) showed it byte for byte seed 8 of `build/ae350/e1`'s `ctrl.bin` (SHA-256 `66783363b4694e22401040f5379e4a1fd67a240e1091cb9ab8d86551b288b0f8`), so nothing was written to the card. `tangload` programmed the FPGA with it; `tools/ddr3_write_probe.py` on the console port, which sends `fpgapipe` itself, found training done at `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, 7 CALIB pulses a lane and the test running with no lane error; `handover --soak 60` handed the DDR3 to the A25, whose boot ROM printed `TinyVCMI LOAD` through the pipe; and `tools/load_ae350.py --tinytang` loaded `sdl_test` (578,956 bytes in 3.10 s) and `ttf_test` (1,564,424 bytes in 8.37 s), both at 187 KB/s, the 1-wire rate, `sdl_test` giving `G1 PASS` with every frame of all three passes checked right and the same frame times as entry 43, and `ttf_test` `TTF OK, 0 wrong`, both exiting 0. Reading TinyTang at `8a52baf` found that its `ae350run <program.elf> [<file>]` loads a program from the card through the boot ROM's TNL1 protocol and sends one whole data file on `<name> WANT`, but recognises only the names TinyNES, TinyGBC, Tiny89 and TinyCreature, so it does not yet answer `TinyVCMI LOAD`; and that the link runs above 2 Mbaud only for a core answering register `0x1C`. Since `ae350run` must change anyway for the file service, adding TinyVCMI's name was left for that cycle so the BL616 is flashed once. PROT-004 records the path and these limits. The board is left in 2-wire mode with the TinyVCMI image loaded, the A25 at its boot ROM's `LOAD` and the TinyTang desktop core not loaded, which `tangload /root/cores/console138k/tinytang.bin` restores. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the new record against the reference schema with 113 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 45 of 100 entries.

#### Next Steps:

Cycle 2, the card file service: in TinyTang, add TinyVCMI to `ae350run`'s names and a ranged read of a card file by path, offset and length, answered from FatFS over the link; in `firmware/rt`, a file layer giving `open`, `read`, `lseek`, `stat`, `opendir` and `readdir` over it with a DDR3 cache and RAM-only writes; copy VCMI's `config` and `Mods` to the card once; and prove it by reading entries of `H3bitmap.lod` on the board. Building and flashing TinyTang's BL616 firmware needs its procedure confirmed and the user's go-ahead before the first flash. Then the 10 Mbaud link, the threaded libstdc++, the libraries and VCMI itself, as approved. The fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: PASS
- User Test: NOT RUN

---

## 46 COMMIT Unreleased 2026-11-27T22:37:12-07:00

#### Coming From:

Unreleased 5227ce1

#### Purpose:

Build the card file service that lets TinyVCMI's runtime read the Heroes III data from the SD card through TinyTang, cycle 2 of the approved plan, and hand the unfinished cycle to the next agent at the user's direction.

#### Outcome:

Both halves of the service are written and build, the BL616 was flashed with them, and nothing has yet been tested on the board, because the user stopped the cycle for a handoff while the flash was being confirmed. TinyTang `6519c3e` (pushed to aquasock/TinyTang, only `ports/bl616/tang_fpga_uart.c`; the uncommitted `third_party/tinydesk` edits, which are not ours, were built with but not committed, as the user chose) adds `TinyVCMI` to `ae350run`'s program names and, in its follow loop, `ae350_file_service` answering `TinyVCMI FILE READ <address> <room> <offset> <length> <path>`, `STAT <address> <room> <path>` and `LIST <address> <room> <index> <path>` (hex numbers, paths relative to `/sd/root/media/vcmi`, the empty path its root, `..` and absolute paths refused) with a 16-byte `TVF1` header (status as a negative errno, size, count) and data pushed to the address in the boot ROM's load protocol, a READ streamed from FatFS and a LIST paged from an index in at most 4 KiB. TinyVCMI's `firmware/rt/card.c` and `firmware/rt/include/tv_card.h` add the runtime's receiver for that protocol, `tv_card_stat`, `tv_card_read` (64 KiB a request) and `tv_card_list`, and `open`, `read`, `lseek`, `close`, `fstat`, `stat`, `opendir`, `readdir` and `closedir` for paths under `/card/` through 64 slots of 64 KiB of read cache, read-only (EROFS for writing); `firmware/rt/syscalls.c` routes to it and `firmware/rt/rt.mk` builds it. `firmware/apps/card_test` (built, not run) lists `/card` and `/card/data/Data`, reads `H3bitmap.lod`'s header, table and two entries through `fopen`, times the first MiB from the card and from the cache, and checks the refusals, printing CRC-32s to check against the host's copy (MiSTer-VCMI's `work/h3-extract/Data` has files of the same sizes). The new `tools/tang_ae350run.py` puts an ELF on the card in `/root/tinyvcmi` and runs it under `ae350run`, following its output to the prompt. Flashing found a defect in `tools/tang_console.py put`: it ended the `tangput` command with `\r\n` and the shell took the `\n` as the file's first byte, so the card copy was the file shifted by one with its last byte lost, which `tangflash` refused as `not a BL616 boot image`; both tools now end that command with `\r`, and a re-put read back with `tangget` matched the build byte for byte (`tinytang_bl616.bin`, 1,063,072 bytes, SHA-256 `d77aaaf1d978237065a20b3d076f78a0d1c97bab1fafde631622b82f54536c81`, at `/root/tinyvcmi/tinytang_bl616-fileservice.bin`). `tangflash` of that copy ran and the console disconnected, which is how the BL616's reset after a committed image looks, but the board was not checked afterwards: the next agent must confirm `platform` reports `8a52baf-dirty` or later and not `c3f369c-dirty.36ce645`, which it reported before. The board was in 2-wire mode with the TinyVCMI image (`tinyvcmi.bin`, seed 8 of `build/ae350/e1`) loaded and handed over before the flash; after the BL616 reset the FPGA may hold the desktop core instead. The card's `bl616-firmware.bin`, which TinyTang's Software Update installs, was not refreshed and is older than the flashed firmware if the flash took. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 46 of 100 entries.

#### Next Steps:

On TinyTang's console (`ffff:5454`, by its `/dev/serial/by-id` name), run `platform` and confirm the new firmware; if the console does not return, the user must power-cycle the board in 2-wire mode. Then `tangload /root/cores/console138k/tinyvcmi.bin`, train and hand over with `tools/ddr3_write_probe.py --port /dev/ttyACMn ctrl` and `handover --soak 60` (the probe sends `fpgapipe` only for a `ttyACM` port name), run `tools/tang_ae350run.py build/firmware/apps/card_test/card_test.elf`, check its CRC-32s against the host's `H3bitmap.lod`, and fix what fails; then refresh the card's `bl616-firmware.bin` with TinyTang's `tools/tinytang_card_firmware.py`, record a PROT record of the service, and log the cycle with the user's test. After that the approved plan continues: the 10 Mbaud link, the threaded libstdc++, the libraries and VCMI. Entry 45's waiting items stand.

#### Files Modified:

- firmware/apps/card_test/Makefile
- firmware/apps/card_test/main.c
- firmware/rt/card.c
- firmware/rt/include/tv_card.h
- firmware/rt/rt.mk
- firmware/rt/syscalls.c
- tools/tang_ae350run.py
- tools/tang_console.py

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 47 COMMIT Unreleased 2026-11-28T06:33:26-07:00

#### Coming From:

Unreleased 3c89c3e

#### Purpose:

Prove and fix the card file service that entry 46 built and flashed untested, the rest of cycle 2 of the approved plan, so that TinyVCMI's runtime reads the Heroes III data from the SD card.

#### Outcome:

The service now works on the board, byte-exact against the host's copy of the data. Entry 46's flash had taken: after the user powered the board up in 2-wire mode `platform` reported `8a52baf-dirty.bc74fa9`, and seed 8 of `build/ae350/e1` (`tinyvcmi.bin`) was tangloaded, trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, and handed over with a clean 60 s soak. The first `card_test` runs found three defects and one measurement problem. TinyTang's STAT put the entry's kind in the reply's `count`, which also set the bytes sent after the header, so the sender's CRC pass read past the reply and every STAT failed with `cannot read the file`. `firmware/rt/card.c` mapped only `/card/...`, so `opendir("/card")` failed locally with ENOENT, and it checked `16 + count` against a STAT reply. Request lines lost bytes: one arrived cut short and joined to its retry, one damaged STAT parsed as another path and drew ENOENT, and a program's `EXIT` line vanished. The A25's side, `exts_uart` straight to the pin, has no FIFO to lose. TinyTang's desk layer, on after every boot, ran its terminal emulator over each console write inside `taskENTER_CRITICAL`, and so over each program line ae350run echoes. With interrupts off, UART1's receive FIFO, taken as 32 bytes and about 160 us at 2 Mbaud, overflowed. With `osd desk off` a run lost nothing in 13 requests. `tools/tang_ae350run.py` had waited a second time for a prompt that had arrived in the same read as `tangput: wrote`. TinyTang `44353b6` (local, not yet pushed; only `ports/bl616/tang_fpga_uart.c`, `ports/bl616/tang_osd_desk.c` and host-test files, with the uncommitted `third_party/tinydesk` edits built with as before) does four things. It sends a STAT reply as the header alone. It runs the desk feed under `vTaskSuspendAll`, since no interrupt touches the emulator. Its receive interrupt counts the FIFO's sticky overflow flag and clears it. And ae350run marks a line damaged when an overflow or ring drop occurred while it arrived or when it ran past the line buffer, now 320 bytes, and refuses a damaged file request so the program asks again; it also prints a run's overflow count at the end. `tb_tang_fpga_uart` had not compiled since `6519c3e`, its FatFS stub lacking the directory calls; its stubs now have them and the test checks the overflow count, damaged and long lines and every reply's length. Three planted faults (the old STAT length, a damage mark that never fires, an uncounted overflow) failed 11, 4 and 3 checks. TinyTang's host gate passed 57 of 57. `card.c` now maps `/card` to the root, checks the body length only for READ and LIST, and starts a retry with a line end; every app rebuilds with it. The firmware (`tinytang_bl616.bin`, 1,067,168 bytes, SHA-256 `f31957e730c8731d74d4cbcdef29c3a948fbc6c636e8b2ca6a2968f4f8c6d9c2`, identity `44353b6-dirty.131fec9`) was installed with TinyTang's `tools/tinytang_flash.py`, which reported `OK committing` and the loader's reset. The board was power-cycled into 2-wire mode with `/home/vash/Desktop/reboot_in 2_wire.py`, which the user provided this cycle, and `platform` and `crash` then reported the new identity and no reset kept. Retrained the same way and handed over, `card_test` (ELF SHA-256 `d874569d3ee53e8759af6747b29827537b82ffd7051a2cfd3af27081a66f3f48`) ran three times under ae350run with the desk layer on, each identically: `/card` and `/card/data/Data` listed with stat of each entry, `H3bitmap.lod` 105,724,954 bytes, its table CRC-32 `11a88b4a`, its first and last entries `d6fa06dd` and `933cfb62` and its first MiB `8f25ebe5`, all equal to MiSTer-VCMI's `work/h3-extract` copy. The first MiB took 4,368 ms from the card (240 KB/s) and 121 ms from the cache, with 33 requests, no retry, no overflow reported, the ENOENT and EINVAL refusals right, `TinyVCMI CARD OK, 0 wrong` and `EXIT 0`. The card's `bl616-firmware.bin`, which the desktop's Software Update installs and which held a 699,008-byte older build, was replaced with the same image over the console, and read back with `tangget` equal by SHA-256. TinyTang's `tinytang_card_firmware.py` writes only to a card mounted on the host, so it was not used. PROT-004 was revised in place, and PROT-005 (the service's contract and these measurements) and PROT-006 (the receive loss and its guard) were added to `.ai/core-reference.md`. `docs/vcmi-port-plan.md` records the file layer as built and the asset delivery as decided, and the README states the new capability. Reading the loader found that ae350run serves only addresses below `0x42000000` (`AE350_SDRAM_END`, TinyNES's 32 MiB), which the engine will exceed. The board is left in 2-wire mode with TinyVCMI's image loaded, the A25 at its boot ROM's `LOAD` and the desk layer on. The user did not test this cycle on the board. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the revised and new records against the reference schema with every YAML block parsing and 115 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 47 of 100 entries.

#### Next Steps:

Push TinyTang `44353b6` with this cycle's TinyVCMI commit. Then the approved plan continues: copy VCMI's `config` and `Mods` to the card's `root/media/vcmi`; raise ae350run's `AE350_SDRAM_END` toward the DDR3's 1 GiB in TinyTang, so that a program and its reply buffers may lie above 32 MiB; then the 10 Mbaud link (register `0x1C` and a programmable divisor, watching the overflow count ae350run now prints), the threaded libstdc++, the libraries and VCMI. The write layer for config and saves remains to be built beside the read-only card layer. The fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- README.md
- docs/vcmi-port-plan.md
- firmware/rt/card.c
- tools/tang_ae350run.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 48 COMMIT Unreleased 2026-11-28T07:09:02-07:00

#### Coming From:

Unreleased 5214756

#### Purpose:

Finish cycle 2 of the approved plan by putting VCMI's own config and Mods on the card beside the game data, and lift the 32 MiB limit entry 47 found in ae350run so that a TinyVCMI program as large as the engine can run from the card.

#### Outcome:

The card now holds everything the engine reads, and ae350run runs a TinyVCMI program anywhere in the DDR3. MiSTer-VCMI's `scripts/bundle.sh` puts VCMI's `config` and `Mods` in the same `data` folder as `Data`, `Maps` and `Mp3`, so they went to `/root/media/vcmi/data/config` and `data/Mods`. They were taken from `work/vcmi-src` at the pin `6901839`, clean and identical to MiSTer's install. The new `tools/tang_put_tree.py` drives TinyTang's console through `tools/tinytang_sync.py`'s `Console`, makes each directory one level at a time, puts every file, reads every file back with `tangget` and compares it byte for byte, and prints one SHA-256 over the sorted path and digest list. `config` (204 files, 1,278,144 bytes, 167 s, tree `c1c5dbf33e3421061cf00ef0189b29f774f8a7b3f37a3751ca54701896faf47c`) and `Mods` (388 files, 7,427,039 bytes, 405 s, tree `2d4571113a486de60327428ca38287f10e06b0940d3fa994b758244d3e04a895`) read back equal in full; the folder was not listed before the copy, so whether either was already there is not known. In TinyTang `c46548b`, `ae350_link_t` gains an `end`, 0 keeping `AE350_SDRAM_END` (`0x42000000`) for every existing caller, `ae350_elf_parse_within` parses against a given end, and `ae350_run` parses against the new `AE350_DDR3_END` (`0x7fff0000`, the window TinyVCMI's boot ROM accepts) and then, when the boot ROM names itself, holds the program and every image of the run to that core's memory, the DDR3 for TinyVCMI and the 32 MiB SDRAM for the rest. `ae350_send_image` had also accepted an address past the end, its length check wrapping, which it now refuses. `tb_ae350_load` checks both windows and that start; two planted faults failed 3 and 1 checks; TinyTang's host gate passed 57 of 57. The new `firmware/apps/big_test` carries 34 MiB of initialised data (`pad.S`), so its image is 35,705,216 bytes ending at `0x4221f480` with `card.c`'s reply buffer at `0x4220f100`; it checks every pad word and reads `H3bitmap.lod`'s table through that buffer. Under `44353b6` ae350run refused it with `not inside the AE350's SDRAM`. The firmware (`tinytang_bl616.bin`, 1,067,168 bytes, SHA-256 `6f8b955bef1ced1ccbbaae714e7e573a96f9bd0bafef46b5a69c79977d5f6a39`, identity `c46548b-dirty.131fec9`) was installed with `tools/tinytang_flash.py` and the board power-cycled into 2-wire mode with the relay script; `platform` and `crash` reported the new identity and no reset kept. Seed 8 of `build/ae350/e1` was tangloaded, trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, and handed over with a clean 60 s soak. `big_test` then ran to `TinyVCMI BIG OK, 0 wrong` and `EXIT 0`: 0 of 8,912,896 pad words wrong and the table CRC-32 `11a88b4a`. Before the send, ae350run spends about 10 s reading the 35.7 MB file for its CRC while the boot ROM repeats its `LOAD` banner each second. `card_test` passed again unchanged (33 requests, no retry, 240 KB/s). The card's `bl616-firmware.bin` was replaced with the same image over the console and read back with `tangget` equal by SHA-256. PROT-004 and PROT-005 were revised in place with revision notes, and `docs/vcmi-port-plan.md` records the card's contents and the window. The board is left in 2-wire mode with TinyVCMI's image loaded, the A25 at its boot ROM's `LOAD` and the desk layer on. The user did not test this cycle on the board. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the two revised records against the reference schema with every YAML block parsing and 115 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 48 of 100 entries.

#### Next Steps:

The approved plan's next cycle is the link at speed: a programmable divisor in `exts_uart` and register `0x1C` so that TinyTang runs the link at 5 or 10 Mbaud, measured against the receive overflow count ae350run now prints (PROT-006), since every program load and card read is bound by today's 187 to 240 KB/s. Then the threaded libstdc++, the libraries and VCMI, the engine's write layer for config and saves beside the read-only card layer. The fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- docs/vcmi-port-plan.md
- firmware/apps/big_test/Makefile
- firmware/apps/big_test/main.c
- firmware/apps/big_test/pad.S
- tools/tang_put_tree.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 49 COMMIT Unreleased 2026-11-28T07:27:36-07:00

#### Coming From:

Unreleased e944126

#### Purpose:

Give the AE350 runtime the C++ threads VCMI needs, the threaded libstdc++ that is the first of the software cycles the user chose to do before the link at speed.

#### Outcome:

C++ threads now run on the A25. The user chose to defer the link at speed (option A of the proposal after entry 48: an ae350run-level rate switch, a divisor register in `exts_uart`, and a DDR3 image rebuild) until after the software cycles (option C), because no game core negotiates a faster link today, TinyVCMI's fabric has no frame parser, and any fabric change reopens the placement qualification. The xPack toolchain was configured `--disable-threads --disable-tls`, so its libstdc++ has no `std::thread`, `std::mutex` or `std::condition_variable`, and libgcc's emulated TLS keeps one copy of every `thread_local`. VCMI uses `thread_local` in 9 files, among them per-thread AI callback pointers, plus `shared_mutex`, `condition_variable`, `recursive_mutex`, `call_once`, `promise` and `sleep_for`. The new `tools/build_toolchain_threads.sh` builds GCC 15.2.0 from its tarball, SHA-256 `438fd996826b0c82485a29da03a72d71d6e3541a83ec702df4271f6fe025d24e`, whose GNU signature by Richard Biener's RSA key `7F74F97C103468EE5D750B583AB00996FC26A641` verified good against ftp.gnu.org's keyring. It configures `--enable-threads=posix --disable-tls` for `rv32imc_zicsr_zifencei/ilp32` alone, with the xPack's binutils, against a private copy of the xPack's newlib 4.5.0.20241231 whose `sys/features.h` gains a marked block of POSIX thread and clock options, and builds the compiler, libgcc and libstdc++ into `build/toolchain/gcc-posix` in about 4 minutes. A second marked change, a case for bare-metal `elf` in libstdc++'s generated `configure`, enables `nanosleep`, `sched_yield` and the monotonic and real-time clocks, which libstdc++ cannot link-test in a cross build; without it `this_thread::yield()` compiled to nothing, which the first board run showed as `shared_mutex` readers that never overlapped. The new `firmware/rt/pthread.c` with `thread_switch.S` is a cooperative scheduler: threads on 1 MiB DDR3 stacks, switched at every wait by saving `ra`, `sp` and `s0`..`s11`. On top of it sit mutexes (plain, recursive, error-checking, timed), condition variables with FIFO waiters, reader-writer locks preferring writers, keys whose destructors run newest first so libgcc's emutls storage outlives `thread_local` destructors, a `pthread_once` that a throwing routine leaves unrun, and `clock_gettime`, `clock_nanosleep`, `nanosleep`, `usleep`, `sleep` and `sysconf` on the cycle counter. Handles hold pointers, and newlib's static initializers are allocated on first use. `firmware/rt/rt.mk` gains `RT_THREADS := 1`, which compiles with the threaded GCC, links `pthread.c` and `thread_switch.S`, and builds the runtime's C with `-fexceptions`. The first board run also found that `rt.mk` linked the runtime's objects ahead of `crtbegin.o`, whose `__EH_FRAME_BEGIN__` starts the frame table the unwinder registers, so the first exception through `pthread_once` called `terminate`; `crtbegin.o` now comes first for every program. `firmware/rt/link.ld` keeps the threaded crtbegin's `.tm_clone_table` in `.data`. The new `firmware/apps/thread_test` (ELF 184 KB of text) ran on seed 8 of `build/ae350/e1` under TinyTang `c46548b`, trained and handed over in entry 48, to `TinyVCMI THREADS OK, 0 wrong` and `EXIT 0` twice. It passed eight threads joined, 3,000 mutex increments with no overlap while yielding inside the lock, a 1,000-item two-consumer queue, `recursive_mutex` to depth 6, `shared_mutex` with four readers together and an exclusive writer, `thread_local` fresh in each thread with three destructors at exit, `call_once` run again after a throw, a future, `sleep_for` 50 ms in 50.00 ms and `wait_for` 20 ms in 20.01 ms, independent exceptions in two threads, and 1,000 create-join rounds in 3.4 ms with 16,000 bytes in use before and after; `hardware_concurrency()` returns 0, which VCMI never calls. Every app rebuilds, and `card_test`, `atomic_test` and `sdl_test` (`G1 PASS`, 57.1 ms and 3.12 ms a frame), built by the xPack toolchain with the new link order, passed again on the board. `THIRD_PARTY.md` records the toolchain under the GCC Runtime Library Exception, `docs/vcmi-port-plan.md` marks the threads item built, and TOOL-076 was added to `.ai/core-reference.md`. The board is left in 2-wire mode with TinyVCMI's image loaded, the A25 at its boot ROM's `LOAD` and the desk layer on. The user did not test this cycle on the board. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the new record against the reference schema with every YAML block parsing and 116 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 49 of 100 entries.

#### Next Steps:

The libraries VCMI links, built with the threaded toolchain for `rv32imc`: Boost 1.90's filesystem, locale (or its one use replaced), date_time (likewise), program_options and asio headers, zlib, minizip-ng, oneTBB and libsquish, with SDL2, SDL2_ttf and SDL2_image rebuilt by that toolchain so everything shares one sysroot; then VCMI itself compiled and linked, with its main moved onto a thread with a large DDR3 stack since crt0's is 64 KiB of block RAM. After the engine runs, the link at speed (option A). The fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/thread_test/Makefile
- firmware/apps/thread_test/main.cpp
- firmware/rt/link.ld
- firmware/rt/pthread.c
- firmware/rt/rt.mk
- firmware/rt/thread_switch.S
- tools/build_toolchain_threads.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 50 COMMIT Unreleased 2026-11-28T07:43:34-07:00

#### Coming From:

Unreleased b93650b

#### Purpose:

Build the libraries VCMI 1.7.5 links for the AE350 with the threaded toolchain and prove them on the board, the second of the software cycles the user chose before the link at speed.

#### Outcome:

Every library VCMI needs besides SDL now builds for the AE350 and works on the board. The new `tools/build_vcmi_deps.sh` builds zlib 1.3.1, libsquish 1.15, minizip-ng 4.0.10, Boost 1.90.0 and oneTBB 2022.3.0 as static libraries into `build/deps/prefix`, through the new CMake toolchain file `tools/cmake/ae350-threads.cmake` for the threaded GCC of entry 49; it uses MiSTer-VCMI's versions and options, and every tarball's SHA-256 is pinned, each taken from a fresh upstream download equal to MiSTer's own copy. Getting there took a set of supplements, most of them shared with the engine build to come. Newlib for riscv lacks `lstat`, `utime`, `statvfs`, `posix_memalign` (declared but absent from `libc.a`), semaphores and `dlfcn`, so the new `firmware/rt/posix.c` provides `lstat` (as `stat`), `utime` and `statvfs` (`EROFS` and `ENOSYS`, the card being read-only), `dlopen` and its kin (nothing loads), and `__stack_chk_guard` with a `__stack_chk_fail` that reports `TinyVCMI STACK SMASHED`, all linked into every program. `firmware/rt/pthread.c` gains POSIX semaphores, and `firmware/rt/include` gains `dlfcn.h`, `semaphore.h`, a `sys/utime.h`, a `sys/statvfs.h` and a `sys/stat.h` that wraps newlib's with `lstat`. A bare-metal compiler defines no OS macro, so Boost selected no platform and Boost.Container took its Win32 branch. The new `firmware/rt/include/tinyvcmi_target.h`, force-included by the toolchain file and by `rt.mk` with `RT_THREADS`, defines `TINYVCMI_AE350` and points Boost at `tinyvcmi_boost_platform.hpp`, which is Boost's own generic-unix detection. Without the A extension GCC reports the atomics only sometimes lock-free and Boost.Atomic refused the target; both now define them always lock-free, which is true on this one hart because `atomic.c` masks interrupts, and which changes no generated code. Boost is built without Locale, whose only VCMI use is converting the game's Windows code-page text and which would bring Boost.Thread. Boost.Container's dlmalloc is built with `HAVE_MMAP=0`, and Boost.Filesystem's compile-only `fdopendir` check is set absent. Every library's headers are installed for VCMI's header-only uses. oneTBB is patched in four places by the new `firmware/deps/onetbb-2022.3.0-ae350.patch`, to accept `TINYVCMI_AE350` where it names its OS, turn resumable tasks off and use `memalign`; it is built without IPO or PIC, and `firmware/rt/link.ld` now places a `.got`, which no image currently has. Everything builds from scratch in 13.5 s. The new `firmware/apps/deps_test` (932 KB of text), built with `RT_THREADS`, ran on seed 8 of `build/ae350/e1` under TinyTang `c46548b` to `TinyVCMI DEPS OK, 0 wrong` and `EXIT 0`. It round-tripped 64 KiB through zlib and a 20,000-byte entry through an in-memory zip, and produced libsquish's DXT1 block `50d1301f55ffaa00` as the same code built for the host does. Boost.Filesystem listed `/card/data/Data`, 7 files and 273,733,593 bytes, the host copy's total. It also parsed options, did date arithmetic, and ran oneTBB's `parallel_for`, `parallel_reduce`, `task_group`, `task_arena`, `global_control` and four concurrent containers with `max_concurrency` 1 in 25.4 ms. The first run's two failures were the test's own: a guessed DXT1 error bound, and one `error_code` shared between the iterator and the calls inside the loop. `sdl_test` built with `RT_THREADS` passed `G1` with entry 43's frame times, so the SDL libraries built by the xPack toolchain need no rebuild, and `thread_test` and `card_test` passed again with the new runtime; every app rebuilds. `THIRD_PARTY.md` records the five libraries, their licences and the oneTBB patch, `docs/vcmi-port-plan.md` records them as built with the choices they leave the engine build, and TOOL-077 was added to `.ai/core-reference.md`. The board is left in 2-wire mode with TinyVCMI's image loaded, the A25 at its boot ROM's `LOAD` and the desk layer on. The user did not test this cycle on the board. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the new record against the reference schema with every YAML block parsing and 117 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 50 of 100 entries.

#### Next Steps:

Build VCMI 1.7.5 itself at `6901839` with MiSTer's option set through `tools/cmake/ae350-threads.cmake`, against `build/deps/prefix` and the SDL libraries in `build/sdl`. Expect to port four things. `locale` leaves `BOOST_COMPONENTS` and `TextOperations` gets a table converter for the CP1250 to CP1252 text. `boost::asio::io_context` is replaced by a loop on the cooperative scheduler, single-player needing no sockets. VCMI's platform detection (`Global.h`) and its file locations are pointed at `/card/data` with an in-RAM writable area. And `main` runs on a thread with a large DDR3 stack. Link it into one image with `rt.mk` and count its size against ae350run's DDR3 window before the first board run. After the engine runs, the link at speed. The fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/deps_test/Makefile
- firmware/apps/deps_test/main.cpp
- firmware/deps/onetbb-2022.3.0-ae350.patch
- firmware/rt/include/dlfcn.h
- firmware/rt/include/semaphore.h
- firmware/rt/include/sys/stat.h
- firmware/rt/include/sys/statvfs.h
- firmware/rt/include/sys/utime.h
- firmware/rt/include/tinyvcmi_boost_platform.hpp
- firmware/rt/include/tinyvcmi_target.h
- firmware/rt/link.ld
- firmware/rt/posix.c
- firmware/rt/pthread.c
- firmware/rt/rt.mk
- tools/build_vcmi_deps.sh
- tools/cmake/ae350-threads.cmake

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 51 COMMIT Unreleased 2026-11-28T12:12:10-07:00

#### Coming From:

Unreleased b86197d

#### Purpose:

Build VCMI 1.7.5 itself for the AE350 with MiSTer's option set, link it into one program with the runtime and run it on the board, the last of the software cycles the user chose before the link at speed.

#### Outcome:

VCMI 1.7.5 runs on the A25 and draws its main menu on HDMI, which the user saw. The new `tools/build_vcmi.sh` clones VCMI at tag `1.7.5`, checks commit `6901839`, applies `firmware/vcmi/vcmi-1.7.5-ae350.patch` and builds the engine, client, in-process server and five AIs as static archives with MiSTer-VCMI's options; `firmware/apps/vcmi` links them with the runtime into an 881 MB ELF whose loadable image is 17.6 MB of text and 0.3 MB of data ending at `0x41184c10`, with no AMO, LR or SC. The first compile failed 599 sources, nearly all because GCC gives newlib targets `int32_t` as `long` where VCMI assumes `int` as on glibc; `tools/build_toolchain_threads.sh` now patches `newlib-stdint.h` so the threaded GCC, libgcc and libstdc++ use `int` (newlib's C library links unchanged, the two being the same size and calling convention), and the libraries of entry 50 were rebuilt with it. The patch gives VCMI the AE350 as a platform, reads the game, `config` and `Mods` from `/card/data` and writes to `/ram`, keeps the server in-process, initialises SDL video alone, renames the client's `main` for `firmware/apps/vcmi/main.cpp` to call on a 16 MiB thread, and replaces Boost.Locale with `firmware/vcmi/tinyvcmi_text.h`, whose tables for CP1250 to CP1254 and CP1257 `tools/gen_codepages.py` generates and which equals Python's codecs on every byte, and Boost.Asio with `firmware/vcmi/tinyvcmi_network.cpp`, an event loop carrying VCMI's internal connection and timers. The runtime gained `/ram`, an in-memory tree (`firmware/rt/ramfs.c`, sharing `firmware/rt/files.h` with the card layer), which passed 64 host checks under AddressSanitizer and UBSan in `tests/host/run.sh` with seven planted faults each failing, and `mkdir`, `rmdir`, `unlink`, `rename`, `ftruncate`, `truncate`, `fsync`, `getcwd`, `readlink`, `flockfile` and `_times`; SDL now compiles its dummy joystick, haptic and sensor drivers, SDL2_mixer 2.8.1 is built with WAV only, Boost's platform header declares `gettimeofday`, `link.ld` places Boost's `.debug_gdb_scripts`, and `tools/tang_ae350run.py` sends an ELF without debug sections (23 MB), after the whole ELF timed out the console and the board had to be power-cycled. On seed 8 of `build/ae350/e1`, trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, under TinyTang `c46548b` in 2-wire mode, `thread_test`, `deps_test` and `card_test` passed with the new toolchain and runtime. The first VCMI run loaded its filesystem and mods from the card and stopped at `SDL not built with timer support`. The second, with video-only SDL, spun in the middle of the trap handler just after creating its renderer, the stall report showing nothing pending in the DDR3 path and a fetch at `0x4008f9f8` mid-handler; `firmware/apps/trap_probe` showed the handler reports an `ebreak` correctly, so this was a wild jump, and with `firmware/rt/pthread.c`'s default thread stack raised from 1 MiB to Linux's 8 MiB and a guard checked at every yield VCMI ran past it, no guard firing. It initialised its library in 626.8 s and everything in 726.9 s, and the user saw a flickering main menu: the texture lies over the shown page, so each frame's `SDL_RenderClear` blanked it. MiSTer-VCMI's `patches/0003-software-renderer-draw-into-texture.patch` (GPL-3.0, the user's project), applied unchanged, removed that; on the next run (729.5 s) the user reported the background perfect and only the five menu buttons flickering, which is VCMI's `CMenuScreen::show` repainting the whole menu every frame into the page being shown. Music fails to open, audio being deferred. TOOL-078 was added to `.ai/core-reference.md` and TOOL-076 revised in place; `THIRD_PARTY.md` records SDL2_mixer, VCMI and the MiSTer-VCMI patch, and `docs/vcmi-port-plan.md` and the README record the engine. The board is left in 2-wire mode with VCMI's menu on HDMI and ae350run returned to the shell after 300 s without output. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the new and revised records against the reference schema with every YAML block parsing and 118 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 51 of 100 entries.

#### Next Steps:

Remove the menu's flicker by the user's choice between two pages flipped at vertical blank with each frame's composed screen copied into the back page, correct for every screen at about 140 ms a frame at today's copy cost, and patching VCMI to repaint only what changes, which keeps the speed but leaves other screens to find; measure the frame time either way. Then input, decoding TinyTang's mouse and keyboard frames into SDL events in the `tinyvcmi` driver, so the menu can be used and a map started; then the 12-minute load, whose content handler takes 10.5 minutes and should be profiled before the link at speed (option A), which shortens only the two-minute image load. Saves are lost at power-off until `/ram` is written back to the card. The fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- README.md
- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/trap_probe/Makefile
- firmware/apps/trap_probe/main.c
- firmware/apps/vcmi/Makefile
- firmware/apps/vcmi/main.cpp
- firmware/rt/card.c
- firmware/rt/files.h
- firmware/rt/include/tinyvcmi_boost_platform.hpp
- firmware/rt/link.ld
- firmware/rt/posix.c
- firmware/rt/pthread.c
- firmware/rt/ramfs.c
- firmware/rt/rt.mk
- firmware/rt/syscalls.c
- firmware/vcmi/tinyvcmi_codepages.h
- firmware/vcmi/tinyvcmi_network.cpp
- firmware/vcmi/tinyvcmi_text.h
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tests/host/include/dirent.h
- tests/host/ramfs_test.c
- tests/host/run.sh
- tools/build_sdl2.sh
- tools/build_sdl2_addons.sh
- tools/build_toolchain_threads.sh
- tools/build_vcmi.sh
- tools/cmake/ae350-threads.cmake
- tools/gen_codepages.py
- tools/tang_ae350run.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---

## 52 COMMIT Unreleased 2026-11-28T16:07:32-07:00

#### Coming From:

Unreleased 53380e1

#### Purpose:

Profile VCMI on the A25 to learn whether the AE350 can run the game well, and put the A25's floating-point unit to work, as the user asked before double buffering.

#### Outcome:

The A25 can run VCMI's game logic; what holds the game back is card I/O and drawing, not the CPU's arithmetic. The new `firmware/apps/cpu_probe` showed the A25's FPU works (F and D, bit-equal to soft-float, 2.4 to 31.6 times faster), the hard macro's PLMT timer at `0xE6000000` counts at 75 MHz and raises interrupts the A25 takes (AE350-005 revised), and its performance counters count. On that timer the new sampling profiler (`firmware/rt/profile.c`, `profile_entry.S`, `tv_profile.h`) counts each interrupted pc and ra at 1 kHz and writes them in paced windows with the card layer's per-operation counts and the SDL driver's frame count; `tools/profile_report.py` reads them against the ELF and link map. `firmware/apps/profile_test` measured a 70/30 split as 69.3/30.7 with every sample delivered, after a first version lost bytes from unpaced dumps. `firmware/apps/vcmi` now takes `VCMI_ARGS`, `PROFILE_HZ` and `PROFILE_MS`. A soft-float run spent 86.4% of its first 843 s, the load and a minute of menu, waiting on the card, 11.3% in SDL drawing, 0.01% in soft-float, and the menu 98.8% in SDL's colour-key blits; startup reads about 106 MB in 64 KiB READs of about 300 ms each. The threaded toolchain was rebuilt for `rv32imfdc` with the `ilp32` convention, as were the libraries and VCMI (`-fno-math-errno`), and `rt.mk` builds threaded programs so (`RT_FPU`). The first FPU run trapped on an illegal `fdiv.d`, its rounding mode reserved. `fpu_thread_test` and the probe found an A25 fault (AE350-013): an `fscsr`, `fsrm` or `fsflags` fed by a register loaded one or two instructions before writes the load's address instead, and the runtime's new thread switch did exactly that. It now loads `fcsr` twelve instructions before writing it; `crt0` turns the FPU on and clears `fcsr`, which survives into the next program; and the new `tools/fcsr_hazard_scan.py`, run by `rt.mk` at every FPU link, found that pair nowhere else in VCMI's image. The next run sat on the map's loading screen: the `tinyvcmi` driver's present never waited, so VCMI's main loop, with vsync on by default, presented about 4,200 frames a second and, the threads being cooperative, starved the server thread building the game. The present now waits for the next vertical blank, yielding, and gives up after 50 ms, which none of 600 `sdl_test` frames or VCMI's presents did. A profiled `sdl_test` that exited without stopping the profiler left the timer armed, and the boot ROM then reported every tick as a fatal trap, so `tv_rt_reboot` disables interrupts and parks the timer and `crt0` clears `mie`. With those, VCMI started `Arrogance` with four Nullkiller2 players in spectator mode (MiSTer-VCMI's spectator patches 0001 and 0002 applied unchanged and credited). The AI's first turns were 95% card wait, about 120 MB more read from `H3sprite.lod`, while Nullkiller2, FuzzyLite and BattleAI together took under 0.2%; Nullkiller2's first-turn analysis took 4,492 ms, within MiSTer's 4 to 8 s. The battle screen then held 16.0 fps, 75% of it SDL blitting and 57% `Blit1to4`. That battle's result window waited for a click, so the adventure map in motion was not measured. TOOL-079 and AE350-013 were added to `.ai/core-reference.md`, AE350-005 and TOOL-076 revised in place. `docs/vcmi-port-plan.md` gains the measurements and gets back the heading `## What the AE350 runtime needs`, which entry 51's edit had replaced by mistake. `THIRD_PARTY.md` credits the spectator patches, and the README describes the profiler. On seed 8 of `build/ae350/e1` under TinyTang `c46548b`, `deps_test`, `card_test`, `thread_test`, `fpu_thread_test` and `sdl_test` passed with the final runtime. The board is left in 2-wire mode with the A25 at its boot ROM's `LOAD` after `cpu_probe`. The user watched the runs on HDMI and did not test this cycle. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the new and revised records against the reference schema with every YAML block parsing and 120 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 52 of 100 entries.

#### Next Steps:

Present the measurements to the user and agree the next cycle. Card I/O is the first-order cost: per-file read accounting in `card.c`, a card cache far larger than its 4 MiB in the 950 MB free, reading less at startup, and the link at 5 Mbaud as TinyMaps runs it. Drawing is the second: double buffering, which the user chose for the button flicker, and cheaper blits, for example 8-bit images converted to 32 bits once rather than at every blit. Measure the adventure map in motion with `--spectate-skip-battle-result` or with input. Entry 51's menu flicker, the fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read, the static columns and entry 29's waiting items stand.

#### Files Modified:

- README.md
- THIRD_PARTY.md
- docs/vcmi-port-plan.md
- firmware/apps/cpu_probe/Makefile
- firmware/apps/cpu_probe/fpu_hw.c
- firmware/apps/cpu_probe/fpu_kernels.c
- firmware/apps/cpu_probe/main.c
- firmware/apps/cpu_probe/probe.S
- firmware/apps/fpu_thread_test/Makefile
- firmware/apps/fpu_thread_test/main.c
- firmware/apps/profile_test/Makefile
- firmware/apps/profile_test/main.c
- firmware/apps/sdl_test/main.c
- firmware/apps/vcmi/Makefile
- firmware/apps/vcmi/main.cpp
- firmware/rt/card.c
- firmware/rt/crt0.S
- firmware/rt/include/tv_card.h
- firmware/rt/include/tv_profile.h
- firmware/rt/profile.c
- firmware/rt/profile_entry.S
- firmware/rt/pthread.c
- firmware/rt/rt.mk
- firmware/rt/thread_switch.S
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/build_toolchain_threads.sh
- tools/build_vcmi_deps.sh
- tools/cmake/ae350-threads.cmake
- tools/fcsr_hazard_scan.py
- tools/profile_report.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 53 COMMIT Unreleased 2026-11-28T17:11:19-07:00

#### Coming From:

Unreleased 289eeb1

#### Purpose:

Cut VCMI's card I/O, the first-order cost entry 52 measured, by the user's choice of the SD-card work first.

#### Outcome:

VCMI now starts in 2.5 minutes instead of 12, and its AI turns no longer wait on the card. `firmware/rt/card.c` keyed its 4 MiB cache by each open and sent a `STAT` at every open, and VCMI opens `H3sprite.lod` thousands of times, so its blocks were fetched again at every open. The card layer now keeps one entry per path, with its `STAT` answer kept (a missing file included, a failed exchange not) and a stable id under which its 64 KiB blocks stay cached across opens, up to 384 MiB through a hash index, the least recently used taken when full. It counts opens, block hits and misses and bytes per path, which the profiler prints after each window as `TVF` lines, and `tools/profile_report.py` lists the files fetched and the cache's totals. `card_test` passed with it and with a two-block cache that evicts on almost every read. On `Arrogance` the same start and first turns fetched 28 MB instead of 253 MB. `H3sprite.lod` took 13.6 MB in 208 block misses against 9,104 hits, and every translation of VCMI's mod, about 2 MB, is read though only English is used. VCMI initialised in 152.6 to 155.5 s against 734 s and Nullkiller2's first analysis took 258 ms against 4,492 ms. A `READ` still costs about 280 ms whatever its length. The first battle stalled again: a battle frame takes about 60 ms, so present found its vertical blank already passed and never yielded, starving the server and AI threads. Present now yields once every frame. Three spectator faults followed in VCMI itself, the spectator having no player. The map renderer read a battle's null attacking hero, and the quest-log shortcut dereferenced the spectator's null player state; both are guarded in the patch. The battle window, which the user saw close and reopen at every creature's turn, once drew a stack queue whose battle had been freed; it is not fixed, and runs skip battles with `--spectate-skip-battle`. With that, four Nullkiller2 players played day 1 and went on into day 2 without a fault, about a minute a turn and two and a half minutes for red's second. In those turns the card took 5.8% of samples and the AI 2.6%. The rest was the client drawing the heroes' moves at about 2 fps: `memcpy` from `SDL_BlitCopy` took 22.8%, 8-bit blits about 12%, and VCMI's bonus system and sprite decoding through zlib much of what remained. Drawing is now the first cost. The user watched a battle, judged its frame rate good, and saw it flicker. With the board at a black frame, red speckle showed that the frame buffer did not hold. It is red only, the byte DDR3 lane 2 carries, and lane 2 had the narrowest read window, 43 taps, in that session's training. It comes and goes with power cycles, so it is a lead on the open static-columns fault and was not pursued. TOOL-080 was added to `.ai/core-reference.md` and PROT-005 revised in place, and `docs/vcmi-port-plan.md` records the result. The board is left in 2-wire mode, still running the spectated game on day 2. The user did not test this cycle. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the new and revised records against the reference schema with every YAML block parsing and 121 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 53 of 100 entries.

#### Next Steps:

Drawing is the cost now. Start with the map view's rendering, the `memcpy` of its cache to the screen and its per-tile blits, where MiSTer-VCMI's patches 0004 and 0005 are proven on the same release. Add the double buffering the user chose for the flicker, and 8-bit images converted to 32 bits once rather than at every blit. Then measure the AI's turns and the adventure map again. Fix the battle window that reopens at every creature's turn, which also freed a stack queue while it was drawn. The link at 5 Mbaud and fewer requests remain for loading. The red speckle (lane 2 or the HDMI red channel), entry 51's menu flicker, the fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read and entry 29's waiting items stand.

#### Files Modified:

- docs/vcmi-port-plan.md
- firmware/rt/card.c
- firmware/rt/include/tv_card.h
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/profile_report.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 54 COMMIT Unreleased 2026-11-28T17:52:18-07:00

#### Coming From:

Unreleased 089b964

#### Purpose:

Give VCMI the user's keyboard and mouse so that the user can drive it, the first part of the approved cycle that also holds entry 53's drawing work, stopped by the user for an agent handoff.

#### Outcome:

The keyboard and mouse now reach a program on the A25, but VCMI built with them hung before its menu, and the cycle stopped there. TinyTang's input frames (INPUT-002) cannot reach a program under ae350run, because the desk sends them only while it holds the link and ae350run holds it then, so TinyTang c448406, pushed to aquasock/TinyTang, keeps the desk task's input as a record, movement and wheel summed since the last take and the buttons and boot keyboard report as they are, and its card file service answers a new `INPUT` request with it in 16 bytes without echoing the line (PROT-005 revised). `tb_tang_fpga_uart` checks the reply, the clamp and the unechoed line, two planted faults each failed it, and TinyTang's `run_all.sh` passed 57 of 57. The image, SHA-256 23097ca9aedcde5fbc519042c7520682149f2684d977832608763b9c7da71f68, was installed with `tinytang_flash.py`, and after a power cycle into 2-wire mode `platform` reported `c448406-dirty.131fec9`, the dirt being the uncommitted `third_party/tinydesk` edits. On the A25, `tv_card_input` in `firmware/rt/card.c` sends the request and the profiler's header line ends with an `input=` count. `firmware/apps/input_probe`, run on the board, answered all 100 timed requests at 2.00 ms each on average, against 10.6 ms for a `STAT`, and with the K06 BLE keyboard connected as `blecombo` it reported the pointer's movement and the keys pressed as the user used them; no button or wheel change was seen. The SDL driver's `PumpEvents` now asks at most every 20 ms, moves a pointer it keeps clamped to the screen, sends buttons, wheel, modifiers and keys as SDL events from the differences between reports, repeats the newest held key after 400 ms every 60 ms, and types US-layout text when text input is on. VCMI's patch makes the TinyVCMI platform use VCMI's software cursor, since the driver has none. `tools/build_sdl2.sh` gives the driver the runtime's headers. SDL, VCMI and the program built, `vcmi.elf` with `VCMI_ARGS=--nointro` and no profiler, with no load-to-FP-CSR hazard. On the board it reached SDL's `VideoInit` and `Created renderer software`, where entry 51's run went on to its menu, and then printed nothing for 300 s until ae350run left it; no `INPUT` request arrived in that time either, since each would have reset the silence count, so it is stuck outside the event pump, and ae350run's run report counted one overflow of UART1's receive FIFO. The cause was not found; a profiled build was about to be run when the user stopped the cycle. Of the drawing work, only a measurement was made: `firmware/apps/copy_probe` showed a whole 1280x720 32-bit frame costs 124.1 ms to copy from the heap to a page, 140.3 ms page to page and 27.7 ms to fill, so double buffering by whole-frame copies is ruled out. The board is left in 2-wire mode under TinyTang c448406 with the A25 still in the hung VCMI and the K06 connected. The user did not test VCMI. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the revised PROT-005 against the reference schema with every YAML block parsing and 121 unique record IDs, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 54 of 100 entries.

#### Next Steps:

Find where VCMI hangs after `Created renderer software`: run the same program built with `PROFILE_HZ=1000 PROFILE_MS=20000` after a power cycle, core load, training and handover, and read the stuck PCs with `tools/profile_report.py`. The suspects are the new pieces on that path: the software cursor's first texture and draw, the first `PumpEvents` call's focus and motion events, and VCMI's `while (SDL_PollEvent)` drain, which runs the pump at every call. Once VCMI reaches its menu, have the user drive it, check clicks and the wheel, which the probe did not see, and tune the pointer's speed. Then resume the drawing work: MiSTer-VCMI's patches 0004 and 0005 for the map view, flicker removed by redrawing less or by flipping two pages rather than by copying frames, and 8-bit images converted once. The battle window that reopens at every creature's turn, the link at 5 Mbaud, fewer card requests, the red speckle, entry 51's menu flicker, the fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read and entry 29's waiting items stand.

#### Files Modified:

- firmware/apps/copy_probe/Makefile
- firmware/apps/copy_probe/main.c
- firmware/apps/input_probe/Makefile
- firmware/apps/input_probe/main.c
- firmware/rt/card.c
- firmware/rt/include/tv_card.h
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: FAIL
- User Test: NOT RUN

---
## 55 COMMIT Unreleased 2026-11-28T21:13:52-07:00

#### Coming From:

Unreleased 5beb5a2

#### Purpose:

Raise the core link from 2 Mbaud to cut the wall-clock cost of every VCMI debugging iteration, and settle what rate the `bus_clk` this image runs at can actually carry.

#### Outcome:

The link now runs at 5 Mbaud, and the measurement behind it changes what the rate is worth rather than delivering the speed-up the cycle was opened for. `fpga/ae350_ddr3/ae350_sys.sv` sets `UART_DIV2` to 30, which is 2 * 75 MHz / 5 Mbaud and is the only rate that is uniform as well as exact: 30 is even, so `DIV_LO` and `DIV_HI` are both 15 and every bit is the same length, where 2 Mbaud's 75 alternates 37 and 38. 10 Mbaud was tried first, at `UART_DIV2` 15, and is excluded by a transport rule that TinyVCMI's own reference did not hold: the core's bus clock must be at least EIGHT times the baud (PROT-007, added this cycle from Tang-PSX's TCTL records as harvested into TinyNES's PSX-006), so at the 75.01 MHz `bus_clk` this image is constrained to, 5 Mbaud is 15x and 10 Mbaud is 7.5x against a floor of 8, and 10 Mbaud would need `bus_clk` at or above 80 MHz. Two sweeps were built with `tools/ae350_ddr3_sweep.sh`: `build/ae350/u1` at 10 Mbaud closed 5 of 12 seeds (1, 3, 6, 9 and 10; `pclk` the dominant failure), and `build/ae350/u2` at 5 Mbaud closed 1 of 8, seed 2, at `pclk` 101.96, `bus_clk` 86.60, `core.rx.clk` 63.20 and `pix_clk` 93.63 MHz, with the boundary check still 469 `DFFN` and 18 `DFFNS` and all 306 DDR3 tables equal on every seed of both. On the board, `build/ae350/u2/s2` (`ctrl.fs` SHA-256 `59128d46...c10101c4`) trained `error 0`, lanes `1111`, 422 trials, write alignment `d 1 b 2` and 7 CALIB pulses a lane, and ran 17 passes of the memory test with no lane error on any lane, so the DDR3 side is indifferent to the link rate. `card_test` measured the wire win: `H3bitmap.lod`'s first MiB took 2167 ms, 483 KB/s, against 240 KB/s at 2 Mbaud (PROT-005), through 31 requests with no retry and every CRC right. VCMI's startup then went the other way, and that is this cycle's finding: on the same ELF, 5 Mbaud gave `Initialization` 24,828 ms against 8,986 and `Data loading` 11,412 against 9,655 at 2 Mbaud, with 5 `ae350run: a file request arrived damaged` lines in the run. 5 Mbaud halves the BL616's receive-FIFO slack, from about 160 us at 2 Mbaud to 80, so the byte loss PROT-006 describes returns more often, and each damaged request costs up to 12 s of `REPLY_WAIT` timeouts before the runtime's three tries are spent. The rate is therefore qualified for bulk transfer and is NOT yet a win for VCMI's many-small-request load. Two corrections this cycle also made: the ordering `tangload` imposes, since it programs over the link and calls `link_slow()`, so UART1 is at 2 Mbaud after any load and `fpgabaud -raw 5000000` must follow the load rather than precede it, which is what made the first 5 Mbaud and 10 Mbaud attempts appear to produce garbage; and SDR-001, revised from INFERRED to VERIFIED because TinyGBA's `sdram_gba.v` selects the module's second die from `cpu_addr[25]` and that project records 64 MiB verified on the board, so the 32 MiB ceiling belongs to TinyNES's controller and not to the board. The board is left in 2-wire mode with `tinyvcmi.bin`, the 2 Mbaud image, loaded and training clean, the boot ROM waiting for a program; the 5 Mbaud image is on the card as `tinyvcmi5.bin` and the 10 Mbaud one as `tinyvcmi10.bin`, neither being the default. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged, validated PROT-007 and the SDR-001 revision against the reference schema and checked that their routing lines and fast-index entries agree, and validated this entry's six sections, ordering, prose, Status values, numbering and the active log's 55 of 100 entries.

#### Next Steps:

The 5 Mbaud rate is built and proven on the wire but must not be made the default until the byte loss it amplifies is fixed, because at present it makes VCMI's startup slower rather than faster: the immediate work is to find why a request is damaged at 5 Mbaud when 2 Mbaud lost none under the same `44353b6` firmware, whether that is the desk layer's critical section against a halved FIFO margin (PROT-006), the A25's reply burst outrunning the BL616, or the `STAT`-then-`READ` pattern, and to re-run the 5 Mbaud VCMI startup once it is closed; a cheaper mitigation worth testing beside it is shortening `REPLY_WAIT` from 4 s so a damaged request costs a retry rather than 12 s. Until then `tinyvcmi.bin` at 2 Mbaud stays the default and 5 Mbaud is an option for bulk transfers only. The VCMI input fault is where the session stood when this cycle opened and is untouched: with the keyboard and mouse proven to reach the A25 (motion deltas and key codes verified by `firmware/apps/input_probe`), VCMI draws its menu but the pointer does not move, buttons do nothing, and no input reaches the engine, while the same session also showed the intermittent `ddr3_arb` `c_err` stall (entry 31's lost read) once at the entry-54 point and then passed it twice, so entry 54's `Deployment: FAIL` should be read as that fabric fault and not as an input defect. Also still open: the scenario-setup freeze, which printed no `STALL` line and so is a software hang and a different fault; the battle window that reopens at every creature's turn; the 30 KiB average card read against a 64 KiB `TV_CARD_READ_MAX`; the red speckle; entry 51's menu flicker; the fence decision (AE350-012); read path stages 3 and 4; the static columns; and entry 29's waiting items. A fabric copy engine, raised in entry 42 and named again this session as the only way a second memory channel could pay, is worth a milestone in its own right but is not on the critical path while card I/O dominates.

#### Files Modified:

- fpga/ae350_ddr3/ae350_sys.sv

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 56 COMMIT Unreleased 2026-11-28T23:13:00-07:00

#### Coming From:

Unreleased ef517bc

#### Purpose:

Make the link at 5 Mbaud carry VCMI's file and input requests without loss, after a handoff from an agent that ran out of context mid-cycle, and get the user driving VCMI with the keyboard and mouse.

#### Outcome:

The user drove VCMI on HDMI with the mouse and keyboard, started a scenario and played on the adventure map, reporting that everything worked, that the map looks right and the frame rate good while the hero stands still, and that it lags while drawing a moving hero, the open drawing and double-buffering work. The cause was lost request lines, not the engine. After entry 55's commit an unlogged agent session, recovered from `build/runs`, had run VCMI at 5 Mbaud, where its first `FILE INPUT` request arrived damaged, and had written a probe of VCMI's request pattern, which lost 5 of 805 requests to UART1 receive-FIFO overflows on the BL616. It then tried three BL616 changes, reading the FIFO register directly, interrupting at one byte instead of eight and the handler in TCM, flashed as `c448406-dirty.862255e`; each made it worse, 14 to 29 overflows with no run completing, so the receive interrupt is stalled by other BL616 work and the handler's own cost is not the cause. That experiment is kept as `build/runs/e56/tinytang-isr-experiment.patch` and reverted, and TinyTang was rebuilt clean byte for byte to entry 54's image (SHA-256 `23097ca9aedcde5fbc519042c7520682149f2684d977832608763b9c7da71f68`), installed with `tinytang_flash.py`, and after a relay power cycle into 2-wire mode `platform` reported `c448406-dirty.131fec9` with no reset kept. Entry 55's Next Steps names `44353b6` as the firmware of its 2 Mbaud comparison where the board ran `c448406`, and its reading of the input fault as an engine-side defect is superseded here. The probe is now `firmware/apps/transport_probe`; under the clean firmware it lost 6 of 806 requests with 6 overflows counted. `firmware/common/uart.c` now starts each byte a runtime program sends at least `TV_UART_PACE_NS` after the last, which `firmware/rt/rt.mk` sets to 10 us for every runtime program, so the BL616's 32-byte FIFO covers a 320 us stall instead of 64 us; the boot ROM, built without it, is unchanged, and throughput is not affected since bulk data flows from the BL616. Paced, three probe runs completed 800 requests each with no retry and no overflow. The image was `build/ae350/u2/s2` (`ctrl.bin` SHA-256 `0b9b4534bf58d779a707e714f8fbe31da8384631ba15dd6cd118ea17cc99249c`, the card's `tinyvcmi5.bin`), which trained `error 0`, lanes `1111`, 422 trials, `d 1 b 2`, 7 CALIB pulses a lane, and ran 49 passes of the memory test and a 30 s soak at hand-over with no lane error. Bringing it up showed the order a 5 Mbaud image needs: the training check and hand-over answer at 2 Mbaud, and UART1 is moved with `fpgabaud -raw 5000000` only after hand-over, after which the boot ROM's banner arrives clean. `tools/ddr3_write_probe.py` had failed every time with `no reply to command 0x01`, which was its first request typed into the shell before `fpgapipe` opened, a fixed 0.6 s wait having been too short; it now waits for the pipe's banner. The new `tools/tang_vcmi_up.sh` performs the whole bring-up but has not yet been run on the board. VCMI relinked with the pacing (`vcmi.elf` SHA-256 `89889e47fda39ec796b030c7185f9463bfcfa4376ae739d37612d9c960395c6e`, `--nointro`, no profiler) logged `Initialization` 8,999 ms and `Data loading` 7,444 ms against 24,828 and 11,412 unpaced at 5 Mbaud and 8,986 and 9,655 at 2 Mbaud, `Initializing VCMI_Lib` 58.1 s and the whole start 101.2 s against 128 to 136 s unpaced, with no damaged request in the run. PROT-004 and PROT-006 were revised in place with revision notes, and the README and `docs/vcmi-port-plan.md` record the milestone. The board is left in 2-wire mode running the user's VCMI game, the card's `tinyvcmi.bin` still the 2 Mbaud seed 8 of `build/ae350/e1`. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the revised records with every YAML block parsing and 122 unique record IDs and their fast-index lines agreeing, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 56 of 100 entries.

#### Next Steps:

Drawing is the cost now that the game is playable: the adventure map while a hero moves, where MiSTer-VCMI's patches 0004 and 0005 for the map view are proven on the same release, flicker removed by redrawing less or by flipping two pages rather than by whole-frame copies, which entry 54 measured at 124 to 140 ms, and 8-bit images converted to 32 bits once rather than at every blit; profile a moving hero first. Run `tools/tang_vcmi_up.sh` on the board, and with the user's agreement make the 5 Mbaud image the card's default `tinyvcmi.bin`. The user may also want this hardware-proven milestone released as v0.2.0 under `.ai/core.md`'s Versioning rules. The battle window that reopens at every creature's turn, the scenario-setup freeze, sound, saves kept only in `/ram`, the 30 KiB average card read, what stalls the BL616's receive interrupt, the red speckle, the fence decision (AE350-012), read path stages 3 and 4, entry 36's closure and video-liveness findings, entry 31's lost DDR3 read and entry 29's waiting items stand.

#### Files Modified:

- README.md
- docs/vcmi-port-plan.md
- firmware/apps/transport_probe/Makefile
- firmware/apps/transport_probe/main.c
- firmware/common/uart.c
- firmware/rt/rt.mk
- tools/ddr3_write_probe.py
- tools/tang_vcmi_up.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 57 VERSION v0.2.0 2026-11-28T23:16:00-07:00

#### Coming From:

Unreleased 7dbe787

#### Purpose:

Release TinyVCMI 0.2.0, VCMI playable on the AE350, at the user's direction and on the terms v0.1.0 used because `.ai/core.md`'s Releasing section is still empty.

#### Outcome:

Version 0.2.0 marks the second milestone, the user's acceptance in entry 56: VCMI 1.7.5 with its in-process server and AIs runs on the GW5AST-138's hard AE350 from the open-flow DDR3 of v0.1.0, draws at 1280x720 on HDMI through SDL2 from a frame buffer in that DDR3, reads the Heroes III data from the SD card through TinyTang's card file service, starts in about 100 s over the link at 5 Mbaud and is played with the Bluetooth mouse and keyboard, the user having driven its menus and played a scenario on the adventure map. It is a MINOR increment under `.ai/core.md`'s Versioning rules, a hardware-proven milestone adding meaningful capability. The release is the annotated git tag `v0.2.0` on the commit carrying this entry, pushed to aquasock/TinyVCMI, and a GitHub release of the same name whose notes state what is proven, how it is run and its limits, and whose assets are the AE350 image that ran it, `build/ae350/u2/s2` (`pclk` 101.96, `bus_clk` 86.60, `core.rx.clk` 63.20 and `pix_clk` 93.63 MHz, entry 55), as `tinyvcmi-ae350-v0.2.0.fs` (SHA-256 `59128d4668a6a0203db2e786e397b6f812b43bfbadc28f91815793e4c10101c4`) and in TinyTang's packing as `tinyvcmi-ae350-v0.2.0.bin` (`0b9b4534bf58d779a707e714f8fbe31da8384631ba15dd6cd118ea17cc99249c`, the card's `tinyvcmi5.bin`), with their `SHA256SUMS`. The VCMI program is not shipped as a binary, since it links VCMI, Boost, SDL2 and other libraries whose source would have to accompany it; it is built from the tagged sources with the repository's scripts, and no Heroes III data is distributed. The README gains the user's screenshot of the adventure map on HDMI as `docs/images/vcmi-adventure-map-v0.2.0.png` (SHA-256 `ab1557c325ae1b24298ca491a6e9579b9e1911e2e771c8b7fe4e6d7f939369d4`), at the user's request, and a section on the milestone, and `THIRD_PARTY.md` records that the screenshot shows Heroes III art from the user's own copy, not covered by this repository's licence. Nothing was rebuilt or loaded; the board stays in 2-wire mode running the user's VCMI game. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 57 of 100 entries.

#### Next Steps:

Entry 56's next steps stand: drawing a moving hero first, profiled before any change, then the map view's patches, flicker and blits; running `tools/tang_vcmi_up.sh` on the board and, with the user's agreement, making the 5 Mbaud image the card's default `tinyvcmi.bin`. The user may still fill `.ai/core.md`'s Releasing section from what v0.1.0 and v0.2.0 did.

#### Files Modified:

- README.md
- THIRD_PARTY.md
- docs/images/vcmi-adventure-map-v0.2.0.png

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: PASS

---

## 58 COMMIT Unreleased 2026-11-29T01:22:00-07:00

#### Coming From:

Unreleased 3525a24

#### Purpose:

Hand the project to the next agent at the user's direction, recording that active work moved to TinyExult after v0.2.0 and the board and card state that move left.

#### Outcome:

After the v0.2.0 release the user directed active work to the new repository aquasock/TinyExult, which ports Exult, the Ultima VII engine, on this project's base: TinyExult's commit `c59b359` opened it with a reference library imported from this one's at `3525a24` (its PROV-002), and its `04dce10` imported this repository's tree at `3525a24` without the VCMI engine port, built Exult v1.12.1 for the AE350 and ran it on the board on TinyVCMI v0.2.0's image. Nothing in this repository changed after `3525a24`. Two things here are as they were left: the user agreed that 5 Mbaud is the default link rate, but the card's `/root/cores/console138k/tinyvcmi.bin` is still the 2 Mbaud image (seed 8 of `build/ae350/e1`), the 5 Mbaud image that ran v0.2.0 being `tinyvcmi5.bin` (`build/ae350/u2/s2`), which `tools/tang_vcmi_up.sh` loads by default, so the swap of the default file was not made; and TinyTang is `c448406-dirty.131fec9`, the other agent's interrupt experiment having been reverted in entry 56. Entry 31's DDR3 read fault recurred in TinyExult's session on this image: after about ten relay power cycles within an hour, a test program's read-back of the frame page with the raster on stopped with the STALL report at `0x7f0020c0`, and the next run stopped with a STALL report on the program's first access to `0x40000000`, while Exult's runs each had program memory overwritten with its first clear's colour, which TinyExult's EXULT-002 holds to be consistent with that fault but unproven. The board is left in 2-wire mode with the A25 stalled. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 58 of 100 entries.

#### Next Steps:

Work continues in TinyExult, whose log carries its plan; this repository's open items stand for when it is revived or a fix is carried back: entry 31's DDR3 read fault, now the first suspect for TinyExult's failure, the map-view drawing work and flicker of entry 56, the card's default `tinyvcmi.bin` to be replaced with the 5 Mbaud image with the user's agreement, and the items entry 56 lists.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 59 COMMIT Unreleased 2026-11-30T16:49:28-07:00

#### Coming From:

Unreleased 4677d65

#### Purpose:

Move this project's toolchain paths out of `/home/vash` and into the shared `Tang-Build/toolchain` the sibling projects now use, at the operator's direction that nothing TinyTang builds from a home directory.

#### Outcome:

TinyVCMI's scripts now resolve every toolchain from `/run/media/vash/GIT/Tang-Build/toolchain`, verified with the environment cleared: `TANG_TOOLS` resolves, `nextpnr-himbaechel` 0.11.1-78-g16237b0f runs, and the Gowin IDE and `pydeps` directories are present. `tools/openflow_env.sh` is now the same file TinyExult uses, which is possible because it derives the toolchain root from its own location rather than naming a project, so the two repositories read one copy of the logic; it gains `TANG_TOOLS` and `GOWINHOME` exports beside the overrides it already had, and its `nextpnr_arcs` default follows the shared directory. Eleven further files that named `/home/vash/tools/gowin-1.9.11.03` now take `GOWINHOME` and fall back to `$TANG_TOOLS/gowin-1.9.11.03`, failing with a message when neither resolves, which is a stricter behaviour than the previous silent default; `tools/nextpnr_arcs.sh` takes `$OSS_CAD_SUITE` for its interpreter and `$tang_tools` for its fork and output, and `tools/fs_site_diff.py` resolves `pydeps` the same way. All shell scripts parse and all touched Python compiles. The paths under `.ai/` that name `/home/vash` were left untouched: they are settled records of what was measured where, and rewriting them would falsify this project's history rather than migrate anything. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, checked this entry's six sections and their canonical order, prose in Outcome and Next Steps, allowed Status values, and that the log holds 59 of the 100 entries the ring buffer allows, numbered 1 to 59 with `13` and `57` taken by VERSION records.

#### Next Steps:

The remaining siblings still name `/home/vash`: Tang-Phosphor, TinyTang, Tang-PSX, TinyMaps, Tiny89, TinyPhosphor and MiSTer-DCSS, and only once all of them are migrated can `/home/vash/tools` and `/home/vash/oss-cad-suite` be deleted, which is what completes the operator's directive. This repository's own build outputs under `build/` are unaffected and no build or board work was done this cycle, so VCMI's outstanding engineering items are unchanged.

#### Files Modified:

- tools/build_ddr3_ctrl_variant.sh
- tools/dqs_port_probe.py
- tools/fs_site_diff.py
- tools/nextpnr_arcs.sh
- tools/openflow_env.sh
- tools/run_ddrdll_oracle.sh
- tools/sim_ddr3_mpr.sh
- tools/sim_ddr3_phy_bringup.sh
- tools/sim_ddr3_write.sh
- tools/vendor_memsync_trace.py
- tools/vendor_read_cal_trace.py
- tools/vendor_read_gate_trace.py

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 60 COMMIT Unreleased 2026-11-30T17:05:47-07:00

#### Coming From:

Unreleased 32762ad

#### Purpose:

Repair the toolchain references that entry 59 missed, which named the cross compiler as `$(HOME)` or `~` and so broke when `/home/vash/tools` was deleted.

#### Outcome:

Entry 59 searched for `/home/vash` and not for `$(HOME)` or `~`, so `firmware/rt/rt.mk` still named `$(HOME)/tools/xpack-riscv-none-elf-gcc-15.2.0-1/bin` and four scripts plus two Python tools still reached the deleted toolchain, leaving every firmware build broken after the deletion. `rt.mk` now takes `TANG_TOOLS ?= $(abspath $(ROOT)/../Tang-Build/toolchain)` and `RISCV_BIN` from it; `tools/build_sdl2.sh` and `tools/build_sdl2_addons.sh` take the cross prefix from `$tang_tools`, which they already had because they source `openflow_env.sh`; `tools/build_toolchain_threads.sh` and `tools/build_vcmi_deps.sh` gained the derivation they lacked, the latter because it never sourced the environment file; and `tools/fcsr_hazard_scan.py`, `tools/profile_report.py` and `tools/tang_ae350run.py` take `RISCV_OBJDUMP`, `RISCV_NM` and `RISCV_OBJCOPY` from the environment and otherwise derive the shared path, with the `Path` import `tang_ae350run.py` needed added and the tool run to confirm it loads. The make side was checked by asking a real application for its compiler, which came back as the shared `riscv-none-elf-gcc`, and the shell side by evaluating each derivation to a directory that holds the binary. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, checked this entry's six sections and their canonical order, prose in Outcome and Next Steps, allowed Status values, and that the log holds 60 of the 100 entries the ring buffer allows.

#### Next Steps:

Five repositories in this ecosystem remain broken by the same deletion and are reported for the operator's decision rather than migrated here: TinyNES, TinyGBC, TinyGBA, TinySNES and TinyPhosphor, thirty-eight files between them. No build or board work was done this cycle, so VCMI's outstanding engineering items are unchanged.

#### Files Modified:

- firmware/rt/rt.mk
- tools/build_sdl2.sh
- tools/build_sdl2_addons.sh
- tools/build_toolchain_threads.sh
- tools/build_vcmi_deps.sh
- tools/fcsr_hazard_scan.py
- tools/profile_report.py
- tools/tang_ae350run.py

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 61 COMMIT Unreleased 2026-11-30T21:02:22-07:00

#### Coming From:

Unreleased b4970e9

#### Purpose:

Carry what TinyExult established back into this project's reference library, so work here resumes with the sibling project's findings rather than rediscovering them.

#### Outcome:

Five records were added to `.ai/core-reference.md`, each citing the TinyExult commit and record it came from, and this repository's reference now holds 126 records with every one in the fast index and every routed record present: DDR3-006 identifies entry 31's read fault as `fpga/ddr3_ctrl/ctrl_glue.v`'s hand-over, where command `0x3C 0x50` switches `sel_x` at once while `ddr3_bist`'s reads are still inside `ddr3_ctl`, so `ddr3_arb` pops tags it never pushed and its pointers stay out of step; the fault is harmless while only the CPU reads, which is why `ddr3_test` passed 1022 MiB on such loads, and fatal once the video fetcher reads too, each client then receiving the other's words. TinyExult's copy of the same file drains those reads before switching, proved by a hand-over-in-a-read-pass case in its simulation whose `MUT_HAND` mutant fails, and a diff of the two files shows exactly that block as the difference — so the fix is available and this repository's copy does not have it. TOOL-081 records that `SDL_GetTicks64` here returns microseconds where SDL counts milliseconds, read from this repository's own file, which TinyExult measured running Exult ten times too fast before correcting it, with the consequence for VCMI stated as unknown rather than assumed. TOOL-082 records placement reuse: a netlist whose cells carry an earlier build's `NEXTPNR_BEL` starts placement almost solved, 13 s against 1,381 s and byte-identical when nothing changed, with a patched placer for the partially bound clusters a stale placement produces; reuse was adopted in TinyExult and its limits — routing still follows the seed, and one reused seed in three failed placement — are recorded with it. TOOL-083 records that a clock on general routing fails on some placements and that the reported hold count predicts nothing, so TinyExult accepts an image only when every clock closes and a board gate passes; this repository has none of those checks, and the record says what they catch that a timing report cannot. VIDEO-004 records the 8-bit indexed page whose scaling and colouring the fabric does, the architecture behind TinyExult's threefold speed-up, together with its three traps: the block RAMs must be launched from falling-edge registers with `no_rw_check`, a single-buffered page can tear, and the engine's own scaler has to be bypassed. Nothing was ported, built or loaded: this cycle is the reference library only, and each record says what it has not confirmed here rather than implying it has. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the reference with every YAML block parsing, all 126 record IDs unique and inside a YAML block, and the fast index and the routing table covering exactly the same set, and checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 61 of 100 entries.

#### Next Steps:

Work resumes here, and the first item is DDR3-006: carry TinyExult's hand-over drain, with the simulation gate and a sweep before an image is trusted, which also settles whether entry 31's fault is what has been limiting this port. Entry 58's remainder stands: the card's default `tinyvcmi.bin` is still the 2 Mbaud image while 5 Mbaud is the agreed default, and the map-view drawing and flicker of entry 56 are unchanged. TOOL-082's placement reuse would shorten every sweep and is worth adopting before a cycle that needs many seeds; TOOL-081's tick unit and TOOL-083's board gate each want their own cycle, since both change what every program or every image is measured against. VIDEO-004 is the largest and least certain: it is a fabric change plus an engine present, and whether VCMI's drawing model survives an indexed surface is not known.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 62 COMMIT Unreleased 2026-11-30T23:10:44-07:00

#### Coming From:

Unreleased 92921e0

#### Purpose:

Port TinyExult's DDR3 hand-over drain, the fix for entry 31's read fault that entry 61's reference work identified, and hand the project on with its evidence.

#### Outcome:

The drain is ported, the simulation gate proves it, and an image exists that closes every clock, but none of it has run on the board. `fpga/ddr3_ctrl/ctrl_glue.v` now takes TinyExult's fix: command `0x3C 0x50` sets `hand_req` instead of `cpu_own`, which holds `ddr3_bist` in reset through its own `rst` term, counts the reads `ddr3_ctl` took from the test against the words it returned in `b_open`, and switches `sel_x` only when none is left, with the terms registered first so `cmd_ready` reaches two flops and not the counter's adder. `fpga/ddr3_ctrl/tb_ctrl.v` gained the `TB_HAND_READ` block that hands over mid-read-pass with three of the test's reads still in the controller, and `tools/sim_ddr3_ctrl.sh` gained two cases: `hand`, which passes with every word right, and `hand_mut`, the old immediate switch under `MUT_HAND`, which is required to fail and does — `ddr3_arb.v:207: a word returned with no read open`, the same assertion behind entry 31's STALL report. Every other case in that script still passes, including the six timing and mask mutants. The sweep's first attempt failed for an unrelated reason worth recording: `firmware/boot/Makefile` still named `$(HOME)/tools/xpack-riscv-none-elf-gcc-15.2.0-1/bin`, which entry 60's sweep of `$HOME` references missed, so the boot ROM could not build; it now derives `TANG_TOOLS` from `ROOT` as `firmware/rt/rt.mk` already does. Timing is the open question and the evidence is mixed rather than bad. An A/B was built to separate the drain from the seed lottery: `build/ae350/h0` swept seeds 1 to 8 with `ctrl_glue.v` reverted to `HEAD` and is identical to `build/ae350/u2`, the sweep that shipped v0.2.0, on all eight seeds and to the hundredth of a megahertz, so that sweep is a valid baseline and the port did not disturb it. `build/ae350/h1` then swept 16 seeds with the drain: seeds 1 to 8 closed no clock set, while seeds 9, 13 and 16 closed every one. Seed 13 is the best — `pclk` 105.51, `bus_clk` 75.79, `pix_clk` 101.19, `mclk` 761.03 and `core.rx.clk` 60.23 MHz, every clock passing, three hold violations, `ctrl.fs` `5691ab33...754683` and `ctrl.bin` `0d340b0a...83d40c6` — and the DDR3 I/O tables equal the vendor's. So the drain costs netlist shape but not margin where it matters: neither `b_open` nor `hand_req` appears in the critical path of either failing clock, which are `soc.line_stall` in `ae350_sys.sv:498` and `core.fc`, both untouched by this cycle. Adding 48 lines moved ABC's global optimisation by 807 cells downward (85,613 to 84,806) and the new placement simply draws different seeds; with one seed in eight passing at baseline, drawing none in eight is a 34 per cent event, so the first batch proved nothing and the second found three. `.ai/core.md` was not changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated the reference with every YAML block parsing and all 126 record IDs unique, checked this entry's six sections, ordering, prose, Status values, numbering and the active log's 62 of 100 entries.

#### Next Steps:

This is a handoff. The next agent should put `build/ae350/h1/s13/ctrl.bin` on the card and run it, which is the first time the drain has been on the board anywhere: `tools/tang_vcmi_up.sh` loads an image, checks DDR3 training and hands over, then `tools/tang_ae350run.py build/firmware/apps/vcmi/vcmi.elf` runs VCMI. What to look for is entry 31's fault, which the drain exists to remove — a program's memory overwritten by frame-buffer content, a STALL report, or a read that never returns — and in the ordinary case VCMI reaching its menu and drawing the adventure map, where TOOL-079 and VCMI-004 already record what frames cost. The image is screened only by its timing report, not by a board gate, so the picture and the audio are unverified; TinyExult's `tools/board_gate.sh`, `tools/vid8_check.py` and `tools/audio_check.py` are the tools TOOL-083 records and this repository has none of them. Two further items are ready to act on and were deferred as their own cycles: TOOL-082's placement reuse, which would take a seed sweep from forty minutes to about five and would have made this cycle's 24 seeds affordable, and TOOL-081's tick unit. Entry 58's remainder stands: the card's default `tinyvcmi.bin` is still the 2 Mbaud image while 5 Mbaud is the agreed default. `tools/tang_vcmi_up.sh` still soaks the memory test for 30 s and hands over with it running; with the drain in hardware that is harmless but now pointless, and it was left alone deliberately rather than changed in the same cycle as the RTL it exercises. The board is in 2-wire mode and free.

#### Files Modified:

- firmware/boot/Makefile
- fpga/ddr3_ctrl/ctrl_glue.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/sim_ddr3_ctrl.sh

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 63 COMMIT Unreleased 2026-12-01T07:29:04-07:00

#### Coming From:

Unreleased 98725ca

#### Purpose:

Put the hand-over drain that entry 62 ported on the board for the first time, and establish whether it removes entry 31's read fault while VCMI runs on it.

#### Outcome:

The drain ran on the board and VCMI ran on it, with no trace of entry 31's fault; what the picture shows is a placement defect in the video path, and two of entry 62's statements are corrected here. `build/ae350/h1/s13/ctrl.bin` (`0d340b0a…3d40c6`, its `ctrl.fs` `5691ab33…754683` checking as all 306 DDR3 tables equal) was put on the card and brought up by hand in the order `tools/tang_vcmi_up.sh` intends -- tangload, `fpgabaud -raw 2000000` for the pre-hand-over diagnostics, the training check, the hand-over, then `fpgabaud -raw 5000000` -- and on two separate cold boots it trained identically: `training: done, error 0, lanes locked 1111, 422 trials; write alignment d 1 b 2`, followed by a hand-over with 25 and then 26 memory-test passes and `lane errors [0, 0, 0, 0]`; `h1/s9`, trained beside it, reports the per-lane detail s13's line only summarises, 7 CALIB pulses on every lane with passing windows of 52, 57, 45 and 49 taps. VCMI then initialized in 102348 ms, and the four sessions on drain images agree within 0.9 s (101480, 101733, 102348 and 102405 ms), so the drain costs nothing measurable, and it reached its main menu, read `H3bitmap.lod` and took input, with no `STALL`, no `NOBOOT` and no `BAD TRAP` in any run, the memory never overwritten and no read failing to return. The picture is a separate matter: the menu draws its correct art and colours and holds beyond the two minutes at which `h1/s9` degraded, but carries thin vertical lines that v0.2.0's accepted `docs/images/vcmi-adventure-map-v0.2.0.png` does not have, while `h1/s9` trained identically and then smeared into stripes after about two minutes. Both follow `pix_clk` hold violations into the video line buffer -- s9 at a worst skew of -3.14 ns with 12 violations in `soc.vid_late`, s13 at -1.05 ns with all three into `vpix.even_mem.0.1.CLKA`, against u2/s2's -0.96 ns and a clean picture -- and `fpga/ae350_ddr3/video_ddr3.v` infers `even_mem`/`odd_mem` from `posedge pix_clk` registers with no `no_rw_check` anywhere in `fpga/`, which is the condition VIDEO-004 records for exactly this artifact. Two corrections belong here: entry 62's Deployment: NOT RUN is superseded, this being the drain's first board run; and a reading made in conversation that h1's seeds 13 and 16 failed to train was wrong, an artifact of the gate below, s13 having trained on the first poll of a cold boot. `tools/tang_vcmi_up.sh` is itself defective and misreported `h1/s9` as untrained: it samples the training state about 0.1 s after requesting hand-over and fails anything not already `done`, then exits before `fpgabaud -raw 5000000`, which leaves the AE350's boot ROM to time out with no program offered; s9 trains perfectly and the script called it a failure, so the board was brought up by hand. The script was left unchanged deliberately, being a gate rather than the RTL it screens. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, prose in Outcome and Next Steps, allowed Status values, and that the active log holds 63 of the 100 entries the ring buffer allows, numbered 1 to 63 with `13` and `57` taken by VERSION records.

#### Next Steps:

The next cycle is the video line buffer, because it is the one defect seed roulette cannot fix: `even_mem` and `odd_mem` should be written from falling-edge registers with `no_rw_check`, as VIDEO-004 requires, with a simulation bench that fails on a rising-edge launch before a sweep trusts any image, since TOOL-083 records no seed in 36 that both closed every clock and had zero hold violations. `tools/tang_vcmi_up.sh`'s training gate needs its own small cycle, sampling until the state is terminal rather than once, so that any image it screens is judged on what it trained to. `h1`'s seed lottery stands as measured -- s13 trains and draws, s9 trains and smears, s16 loses lane 3 -- and the remaining closed-clock seeds were never retested to completion. Entry 31's fault is not yet under the load that provokes it: the menu leaves the CPU idle over a static frame buffer, whereas a moving hero has the video fetcher and the A25 reading at once, so a scenario must be played on a drain image before the fault can be called gone, and that test should wait for a clean picture rather than being run on one known to misaddress its line buffer.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: PASS
- User Test: PASS

---

## 64 COMMIT Unreleased 2026-12-01T09:47:12-07:00

#### Coming From:

Unreleased eee6f3d

#### Purpose:

Adopt TinyExult's placement reuse and then carry its video line-buffer launch fix here, because the vertical lines entry 63 recorded are the hold race that fix removes.

#### Outcome:

Both landed, and `build/ae350/n1/s6/ctrl.bin` (`feef57a3…6efb93d76`) is on the board with the picture the operator called correct, no distortion beyond the flicker this port has always shown. The tooling came first, as the operator chose: `tools/reuse_place.py` is TinyExult's, unchanged but for its docstring, and its bel-family filter was checked against this repository's own routed design, which carries exactly the six families the placer owns; `tools/ae350_ddr3_sweep.sh` gained `REUSE_FROM`, resolved before its `cd` because a relative path was read from inside the output directory and refused on the first attempt, and it requires a nextpnr built with `tools/nextpnr_reuse.patch` before it will run. Measured: an unchanged netlist reproduced seed 13's placement at 0.9912 coverage, placement falling from 1448.58 s to 3.67 s in a 5m22s seed, which is TOOL-082's claim reproduced here; and the case TOOL-082 left untested — reuse onto a netlist whose RTL changed — was then measured when the video fix renamed the cells around the RAMs, reaching only 0.7800 coverage, which `reuse_place.py` refused against `--min-fraction 0.95`, so a changed netlist is not a reuse case and the guard stops the sweep rather than measuring a half-stale placement. The fix itself is `fpga/ae350_ddr3/video_ddr3.v`: every input of the two line buffers — write enable, write address, write data and read address, 71 bits — now reaches them through an instantiated `DFFN` on the falling edge (`vid_negff`), and both memories carry `(* no_rw_check *)`, which is VIDEO-005's rule and TOOL-051's requirement that a falling-edge register be a `DFFN` straight from the clock and not an `always @(negedge)` that synth_gowin can fold a rising-edge cell behind a LUT into. `tools/sim_ae350_ddr3.sh` gained `skew`, which clocks the RAMs 1 ns late through `VID_RAM_SKEW` and passes, and `poslaunch`, the old rising-edge launch under the same skew, which fails at 10 pixel errors; the base bench and the pre-existing tag, pair, disparity and load mutants are unchanged. The build gate is now fatal rather than advisory, on the operator's approval, after it cost a cycle: `build/ae350/v1` was accepted with `bus_clk` 100.72 and `mclk` 1242.24 from `nextpnr-mathieufro`, which carries no `genfix/chipdb.bba`, and the same RTL rebuilt against `nextpnr-tinyvcmi-arcs` reported `bus_clk` 69.88, a failure — the 1242.24 MHz figure being what TinyExult's entry 11 identified as an unpatched-nextpnr artifact, so v1's timing was fiction and it was never deployed. Because the fix changes the netlist, seed 13's own placement was gone and a sweep was needed: 8 seeds in `build/ae350/n1` against the patched chipdb, of which 5 closed every clock (1, 2, 4, 5 and 6) and 3 failed on `bus_clk` or `pclk` (3, 7 and 8). Seed 6 was chosen because it is the first placement seen in either project to both close every clock and report zero hold violations of any kind — the combination TOOL-083 records that no seed of TinyExult's 36 managed, now reachable because the negff removes the race that produced those violations. On the board it trained `error 0, lanes locked 1111, 422 trials, write alignment d 1 b 2` on the first poll of a cold boot, handed over with 25 memory-test passes and `lane errors [0, 0, 0, 0]`, and VCMI initialized in 102480 ms and reached its menu with no `STALL`, no `NOBOOT` and no `BAD TRAP`. Entry 63's open question about load is also answered: on the pre-fix image the operator started a scenario and finished a battle, the log showing `BattleAI` opened and `Music/LoseCombat` reached, with no `STALL`, `NOBOOT` or `BAD TRAP` in that session either, so the hand-over drain holds under the load entry 31's fault needed. TOOL-082 and TOOL-083 were revised with these measurements and VIDEO-005 was added, the reference now holding 127 records, all parsed, unique, and in the fast index. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, validated every YAML block in the reference, and checked this entry's six sections and their canonical order, prose in Outcome and Next Steps, allowed Status values, and that the active log holds 64 of the 100 entries the ring buffer allows.

#### Next Steps:

The card's default `/root/cores/console138k/tinyvcmi.bin` is still the 2 Mbaud image that entry 58 left, while 5 Mbaud is the agreed default and `build/ae350/n1/s6` is the image that drew correctly; replacing it wants the operator's agreement and a name, the board being in 2-wire mode and free. The picture's remaining flicker is the map view's patches and blits that entry 56 listed, and it is now the first visual fault in the port that is not a hold race, so it wants profiling before any change. `tools/tang_vcmi_up.sh`'s training gate still samples once and misreports an image that trains a moment late, which cost this project two wrong readings of seeds 13 and 16 before entry 63 corrected them, and it should sample until the state is terminal. This repository still has no `board_gate.sh`, `vid8_check.py` or `audio_check.py`, so a seed here is accepted on its timing report and the operator's eye rather than by the gate TOOL-083 describes, and seed 6's picture was judged that way. `nextpnr-mathieufro` remains the default `NEXTPNR_HIMBAECHEL` in `tools/openflow_env.sh` and is now refused by the sweep rather than quietly used, so a default worth fixing is a one-line change to that file and was left out of this cycle. TOOL-081's tick unit, TOOL-083's audio side, and the map-view drawing cost of entry 56 all stand open.

#### Files Modified:

- fpga/ae350_ddr3/video_ddr3.v
- tools/ae350_ddr3_sweep.sh
- tools/reuse_place.py
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 65 COMMIT Unreleased 2026-12-01T10:52:49-07:00

#### Coming From:

Unreleased 7e59b65

#### Purpose:

Replace the card's default image with the line-buffer build entry 64 proved, and remove the picture's flicker by making the display double-buffered with a dirty-rectangle copy instead of drawing into the page the raster shows.

#### Outcome:

The card's default is `build/ae350/n1/s6/ctrl.bin` (`feef57a3…6efb93d76`), the previous 2 Mbaud image kept beside it as `tinyvcmi-2mb-prev.bin`, and the flicker is profiled, fixed and measured away. The profile came first, from 240-frame captures off `/dev/video0` analysed by the new `tools/profile_flicker.py`: the main menu changed 6.15 per cent of the frame about every 316 ms, the runs inside it 194 to 230 pixels wide, and one capture caught the fault exactly — the top three buttons erased with the background showing and CREDITS and QUIT still drawn — so the fault was a part-drawn update and not a tear, which is what entry 42 accepted and what `docs/vcmi-port-plan.md` describes. The fix is two frame-buffer pages with the dirty rectangle carried across: `TinyVCMI_UpdateWindowFramebuffer` now shows the page just drawn, waits for the flip to be taken, copies only the rectangle onto the other page while that page is off screen, and shows that one for the interval the next frame draws in; because the two pages hold the same picture the second flip is invisible, and because the drawing page is never the one on screen a part-drawn update cannot be seen. VCMI still draws into page 0 and never re-locks its texture, so the surface aliasing in `sdl2-tinyvcmi-zerocopy.patch` and VCMI's own cached surface in `vcmi-1.7.5-ae350.patch` are untouched, which is why this shape was chosen over flipping the page VCMI draws into. The rectangle is collected in SDL, since `SW_RenderPresent` reports the whole window: `firmware/sdl/sdl2-tinyvcmi-doublebuffer.patch` marks the destination at `SW_QueueFillRects`, `SW_QueueCopy`, `SW_QueueCopyEx` and `SW_QueueDrawPoints`, marks the whole surface on a clear, and exposes it as `SDL_TinyVCMIDirtyRect`; the patch is checked to apply to a fresh SDL2-2.32.10 tree behind the zerocopy patch and `tools/build_sdl2.sh` now applies it. Measured on the board: consecutive captured frames of the settled menu changed 0.000 per cent over 238 pairs against 2.32 per cent mean and 46 pairs over 3 per cent before, with 239 of 240 frames confirmed to be the real picture rather than the capture card's "No Video" screen; and `firmware/apps/sdl_test` reports `TinyVCMI G1 PASS` with `shown page checked on 180 frames, 0 wrong` and `600 frames, 0 wrong` — the raster's page holds the right picture after every present while the box moves, which is the proof that the display is live and not merely frozen — with present at 89 us a frame, so the second page costs nothing measurable. VCMI reached `Initialization of VCMI (together): 101906 ms` and ran 25 minutes on the new driver with no `STALL`, `NOBOOT` or `BAD TRAP`. Two things went wrong and are recorded rather than hidden: a first capture sequence returned 400 frames of the capture card's "No Video" screen, whose 70 per cent "change" was the card dropping out and not the board, so every capture in this cycle was re-validated by detecting that screen before its numbers were used; and relinking VCMI exposed a toolchain defect, `build/toolchain/gcc-posix` having been configured `--with-as=/home/vash/tools/xpack-riscv-none-elf-gcc-15.2.0-1/bin/riscv-none-elf-as`, which no longer exists, so gcc silently fell back to the host `/usr/bin/as` and could not assemble RISC-V at all — the link was made through `-B` wrappers, and that toolchain needs rebuilding against `Tang-Build`'s shared copy before any firmware can be rebuilt from a clean tree. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, prose in Outcome and Next Steps, allowed Status values, and that the active log holds 65 of the 100 entries the ring buffer allows.

#### Next Steps:

The flicker fix's own cost on VCMI is unmeasured: `sdl_test`'s own workload presents in 89 us, but VCMI clears the screen every frame and a clear marks the whole surface dirty, so its copy may be the full 3.7 MB, which entry 54 measured at about 124 ms; the operator's eye on the menu, for both flicker and pace, settles it, and if the pace has suffered the next step is to carry several rectangles rather than one bounding box, or to have VCMI skip the clear under opaque screens. `build/toolchain/gcc-posix` must be rebuilt against `Tang-Build/toolchain`'s binutils, since its hard-coded `/home/vash` assembler path makes `make` fall back to a host assembler that cannot assemble RISC-V; until then a firmware rebuild needs the `-B` workaround and no script in the repository says so. `tools/tang_vcmi_up.sh` still samples the training state once, and would have misreported this cycle's brings-up as it misreported entry 63's. This repository still has no `board_gate.sh`, `vid8_check.py` or `audio_check.py`, and the capture card proved unreliable enough here that a picture check built on it would need the "No Video" detector `tools/profile_flicker.py` now carries. `nextpnr-mathieufro` remains the default in `tools/openflow_env.sh` and is refused by the sweep rather than used. TOOL-081's tick unit, TOOL-083's audio side, and the map-view drawing cost of entry 56 all stand open.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-doublebuffer.patch
- tools/build_sdl2.sh
- tools/profile_flicker.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 66 COMMIT Unreleased 2026-12-01T12:08:20-07:00

#### Coming From:

Unreleased 080eb55

#### Purpose:

Correct the pace cost that entry 65's double buffer added, by recording the dirty rectangle where VCMI's drawing actually lands, and hand the cycle on with the picture accepted.

#### Outcome:

The picture is accepted and the pace cost is mostly gone: the operator reports no graphical faults on the menu and a general improvement, the adventure map at low frame rate but correct, and a scenario playing faster than the menu, with a trailing mouse cursor as the one visible fault left. Entry 65 marked the dirty rectangle in SDL's renderer command queue, which was wrong twice over, and both mistakes were caught by the operator's eye rather than by any check here. First, `SW_QueueCopy` marks when a command is queued, before the run-time skip of the zero-copy patch decides the copy is a no-op, so every VCMI frame marked the whole screen and paid a full 3.7 MB DDR3 copy — the pace regression the operator reported. A guard that reproduced the skip's condition was written and deployed, and it produced a black screen but for the cursor: VCMI never draws through the renderer at all, it blits into its screen surface, so the present copy was the only thing carrying a frame to the other page and suppressing it carried nothing. That build was reverted within the cycle. The correction is that the rectangle is taken at the surface entry points instead: `firmware/sdl/sdl2-tinyvcmi-dirtyblit.patch` marks the destination at the end of `SDL_UpperBlit` and in `SDL_FillRect`, and the driver registers the window surface with `SDL_TinyVCMIWatchSurface`. The second mistake was in that registration: the first version compared `dst` with the window surface, and VCMI's screen surface is a different `SDL_Surface` made over the same memory by `SDL_CreateRGBSurfaceFrom(texturePixels, ...)`, so every one of VCMI's blits was discarded and the picture returned to black but for the cursor, which reaches the surface through the renderer. The watch is now by pixels rather than by surface, which is what identifies the frame either surface writes to; the present copy is still guarded, since with the blit marked its work is already recorded. `firmware/sdl/SDL_tinyvcmivideo.c` also seeds both pages at the first present, so the interval on the second page shows the first frame rather than what that page held, and registers the window surface inside the present, since SDL creates it after the framebuffer call that hands out the pixels. All three SDL patches are checked to apply to a fresh SDL2-2.32.10 tree and to reproduce the build tree byte for byte, and `tools/build_sdl2.sh` applies them in order. Open and not explained: the mouse cursor trails, several cursor images left along its path, which the operator saw on the scenario screen and which the previous single-buffered driver did not show; this entry does not name its cause. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, prose in Outcome and Next Steps, allowed Status values, and that the active log holds 66 of the 100 entries the ring buffer allows.

#### Next Steps:

The trailing cursor is the first item: the cursor is drawn by VCMI into the screen surface after `presentScreenTexture` and before `SDL_RenderPresent`, so it should be marked and carried like any other blit, and either its drawing or its erase of the previous position takes a path the mark does not reach, which reading `CursorHandler::render` from `firmware/vcmi/vcmi-1.7.5-ae350.patch` and its upstream source will settle. The pace wants measuring rather than judging: entry 65's `tools/profile_flicker.py` and VCMI's own present cost can both be recorded now that the rectangle is the drawn region, so that the menu's low frame rate and the scenario's better one have numbers beside them. `build/toolchain/gcc-posix` still carries `/home/vash` as its assembler path and every firmware rebuild in this cycle needed the `-B` wrapper in `/tmp`, which no script in the repository documents. `tools/tang_vcmi_up.sh` still samples the training state once. This repository still has no `board_gate.sh`, `vid8_check.py` or `audio_check.py`, and the capture card showed its "No Video" screen often enough in entry 65 that a picture check would need the detector `tools/profile_flicker.py` carries. `nextpnr-mathieufro` remains the default in `tools/openflow_env.sh` and is refused by the sweep rather than used. TOOL-081's tick unit, TOOL-083's audio side, and the map-view drawing cost of entry 56 all stand open.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-doublebuffer.patch
- firmware/sdl/sdl2-tinyvcmi-dirtyblit.patch
- tools/build_sdl2.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 67 COMMIT Unreleased 2026-12-01T13:16:43-07:00

#### Coming From:

Unreleased 90261f1

#### Purpose:

Take the double buffer's frame copy off the adventure map by alternating which page the program draws into, and measure what that is worth with the sampling profiler.

#### Outcome:

The copy is skipped when a frame repaints the screen and the map gained 6.1 to 7.4 fps, while the menu rose from 4.5 to 7.0 as a side effect, and the operator reports both pictures correct. The change is that `TinyVCMI_UpdateWindowFramebuffer` no longer always draws into page 0 and copies: `SDL_TinyVCMIRebase` points every surface made over the page's memory at the page the next frame will use, the window surface included (SDL makes that one itself, so the rebase does not reach it and the driver sets its pixels directly), and the driver alternates. When the previous frame left nothing for the other page to hold -- its dirty rectangle covering 99 per cent of the window -- the other page is simply handed to the next frame and the copy is skipped, because that content is about to be overwritten; otherwise the changed rectangle is copied as before, which is what keeps a partial redraw correct. A page that was handed out over older content is marked stale, and if the next frame does not repaint everything, the pixels it left alone are put right from the page before it, so the two designs -- copy always, or alternate -- cannot show a frame older than the one before. `firmware/sdl/sdl2-tinyvcmi-dirtyblit.patch` gained the alias registry that makes the rebase possible, so surfaces are registered in `SDL_CreateRGBSurfaceFrom` and `SDL_CreateRGBSurfaceWithFormatFrom` and unregistered in `SDL_FreeSurface`; VCMI's screen surface is one of the former and is therefore covered. Both SDL patches were regenerated from a fresh SDL2-2.32.10 tree carrying only the zero-copy patch, and all three are checked to apply in order and to reproduce the build tree byte for byte: the first attempt at regenerating them diffed against a tree that already had the previous patch applied, which produced a patch that would not apply, and it was caught by that check rather than by a build. Measured with the profiler at 1 kHz: the menu went from 45 to 70 frames a 10 s window (4.5 to 7.0 fps) and the adventure map from 61 to 74 (6.1 to 7.4), and the map's share of CPU in `TINYVCMI_UpdateWindowFramebuffer`'s copy fell from 69.5 per cent to 43.3 per cent, which is 58.5 ms a frame against AE350-010's 135 ms for a whole 1280x720 page. The skip cannot do better than that and the record says why: the map repaints its view and not its side panel and status bars, and what a frame does not repaint still has to be carried across or the other page would show an older picture, at 881.8 cycles a 32-byte line. Three measurements change what the next cycle should be. The menu is now 56.8 per cent `BlitNtoNKey` and 26.9 per cent `memcpy` with the framebuffer work at 0.5 per cent, so it is bounded by the engine's own 32-bit blitting. The scenario setup screen, which the operator finds full speed at 30 fps, spends 61 per cent in `check_guard` and 15 per cent in `tv_thread_switch` -- `pthread.c`'s stack-overflow guard scans 64 words on every yield from `wait_until`'s timeout poll -- so its cost is the cooperative scheduler idling, not drawing. Cache-bypassing the copy was considered and refused on the evidence before any build: AE350-010 measures a 32-byte copy at 881.8 cycles cached against 1,020.0 with the D-cache off, and the A25 has no memory-attribute register and makes `cbo.clean`, `cbo.flush` and `cbo.inval` illegal, so there is no faster copy to be had. `tools/profile_hotspots.py` is new: it resolves the profiler's `TVP` histograms against the ELF, demangling C++ names, and reports the share per function and per caller, which is how the copy was attributed to the driver and the map's other `memcpy` to `SDL_BlitCopy`. Two defects are recorded. The `-B` wrapper around the threaded toolchain was needed again, `build/toolchain/gcc-posix` still naming a deleted `/home/vash` assembler path. And `tools/profile_hotspots.py`'s first version truncated demangled C++ signatures, so the first reading showed `const` and `char)` as separate entries; it was corrected and the figures above come from the corrected run. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, prose in Outcome and Next Steps, allowed Status values, and that the active log holds 67 of the 100 entries the ring buffer allows.

#### Next Steps:

The next cycle on the picture is the 8-bit indexed page, VIDEO-004's design, because it is the only lever left that moves both slow screens: at 0.92 MB a frame the copy falls to about a third of what it costs now and the engine stops blitting 32-bit, which is 83 per cent of the menu's time. It is a fabric change plus an engine present, and whether VCMI's drawing model survives an indexed surface is still unknown. The scheduler's idle cost is a smaller cycle of its own and now measured: `check_guard` scanning 64 words on every yield is 61 per cent of the scenario setup screen, and amortising the scan -- a diagnostic choice, recorded as a detection delay and not as a limit of the part -- would hand that CPU back to the server and AI threads that share the one core. The mouse trail remains unexplained on every screen and was not investigated in this cycle; the cursor is drawn after `presentScreenTexture` and before the present, so either its draw or its erase takes a path the dirty mark does not see, and reading `CursorHandler::render` is where to start. The shipped program must be rebuilt with `PROFILE_HZ=0`, since the binary this cycle measured was built with the profiler at 1 kHz and carries its overhead. `build/toolchain/gcc-posix` still needs rebuilding against `Tang-Build`, and every firmware rebuild here still needs the wrapper. `tools/tang_vcmi_up.sh` still samples the training state once. This repository still has no `board_gate.sh`, `vid8_check.py` or `audio_check.py`. `nextpnr-mathieufro` remains the default in `tools/openflow_env.sh` and is refused by the sweep rather than used. TOOL-081's tick unit, TOOL-083's audio side, and the map-view drawing cost of entry 56 all stand open.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-dirtyblit.patch
- tools/profile_hotspots.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 68 COMMIT Unreleased 2026-12-01T17:01:35-07:00

#### Coming From:

Unreleased 66c52c5

#### Purpose:

Repair the build and measurement baseline that entries 65 to 67 recorded as broken, so that a plain firmware rebuild needs no undocumented workaround, the bring-up gate judges an image on what it trained to, and the shipped program carries no profiler overhead.

#### Outcome:

Four baseline defects are fixed and each was proved on the host or the board. `tools/build_toolchain_threads.sh` now reconfigures when the build recorded an assembler other than the shared one, because the GCC driver records `--with-as` and `--with-ld` by absolute path and this one still named `/home/vash/tools/xpack-riscv-none-elf-gcc-15.2.0-1/bin/riscv-none-elf-as` after the toolchain moved to `/run/media/vash/GIT/Tang-Build/toolchain`; rebuilt from its cached 15.2.0 tarball the driver now names the shared `riscv-none-elf-as`, contains no `/home/vash` path at all, still reports `Thread model: posix` and `_GLIBCXX_HAS_GTHREADS 1`, and a plain `make -C firmware/apps/thread_test` compiles, assembles and links to a 3,147,280-byte ELF with no `-B` wrapper, which removes the per-rebuild workaround entries 65 to 67 all needed. `tools/ddr3_write_probe.py` gained `ctrl --wait-train SECONDS`, which samples the training until it is `done` or has failed rather than once, and `tools/tang_vcmi_up.sh` uses it with `TRAIN_WATCH` (default 10 s) and now also watches the memory test for those seconds, since a single sample taken just after a load read two correct images as untrained (entry 63) and a check taken in the test's first instant is not a sample; the same script's default image was `tinyvcmi5.bin`, which is byte for byte `build/ae350/u2/s2`, the v0.2.0 image entry 63 recorded drawing thin vertical lines, and it now defaults to the card's `tinyvcmi.bin`, which is `build/ae350/n1/s6` (4,780,726 bytes) and carries entry 64's line-buffer fix. `tools/openflow_env.sh` now defaults `NEXTPNR_HIMBAECHEL` to `nextpnr-reuse`, the only build carrying both the patched chipdb (`ec0b7e93...`, TOOL-065 and TOOL-070) and `tools/nextpnr_reuse.patch`, where the old default `nextpnr-mathieufro` had neither and a sweep would have refused it. `firmware/apps/vcmi` was rebuilt with `PROFILE_HZ=0` on the new toolchain, 17,505,834 bytes of text and 335,564 of data with a new options stamp and no AMO, LR or SC. Deployed, the card's `tinyvcmi.bin` trained `error 0`, lanes `1111`, 422 trials, write alignment `d 1 b 2` and 7 CALIB pulses a lane, and over ten seconds the test ran 8 passes with 311,215,244 words checked and lane errors `[0, 0, 0, 0]`; the rebuilt VCMI then initialised in 98,783 ms, its library in 56,554 ms and its message handler in 9,227 ms, reached its main menu with no `STALL` and no `BAD TRAP`, and the user reported the menu up, with pace and flicker not reported. No RTL changed this cycle, so the RTL simulation gates were not re-run as evidence about unchanged logic; the deterministic generated-file check `tools/ddr3_write.py --check` passed on all three variants instead. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its four eligible paths in Files Modified, its Status values, its sequential number 68, and that the active log holds 68 of the 100 entries the ring buffer allows.

#### Next Steps:

The pacing that entry 67 measured with the sampler at 1 kHz should now be read again on this quiet build, so the menu and adventure-map frame rates can be recorded against a program that carries no profiler, and the user's eye on flicker and on the trailing mouse cursor is still the judge of the picture; the mouse trail remains unexplained and reading `CursorHandler::render` in `firmware/vcmi/vcmi-1.7.5-ae350.patch` is where to start. The next large cycle is VIDEO-004's 8-bit indexed page, the only remaining lever that moves both slow screens, now that the build and the gate can be trusted; the scheduler's idle cost, where `check_guard`'s 64-word scan is 61 per cent of the scenario setup screen, is the smaller cycle beside it. This repository still has no `board_gate.sh`, `vid8_check.py` or `audio_check.py`, so a seed is accepted on its timing report and the operator's eye rather than by TOOL-083's gate, and TOOL-081's tick unit, TOOL-083's audio side and the map-view drawing cost of entry 56 all stand open.

#### Files Modified:

- tools/build_toolchain_threads.sh
- tools/ddr3_write_probe.py
- tools/openflow_env.sh
- tools/tang_vcmi_up.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---

## 69 COMMIT Unreleased 2026-12-01T17:52:56-07:00

#### Coming From:

Unreleased 6ce2ab2

#### Purpose:

Build the 8-bit indexed video mode of VIDEO-004 into the fabric, so the A25 can write one byte a pixel into a small page that the fabric scales and colours, which is the lever the operator chose for raising the adventure map's frame rate.

#### Outcome:

The video unit now has an 8-bit indexed mode, simulated and synthesised, but nothing is deployed and the engine does not use it yet, so the port's picture and frame rate are unchanged. `fpga/ae350_ddr3/exts_video.sv` gains CTRL bits 1 and 2 and a PAL register at 0x18, each crossing to the pixel clock by a toggle as BASE does, STATUS bit 2 reporting a PAL still crossing, and the ID becoming "TVV2"; the mode and scale are latched at the first blank line with BASE, so a frame never mixes two of them. `fpga/ae350_ddr3/video_ddr3.v` takes those three inputs, and its writer becomes two stages: stage 1 takes a 32-bit pixel pair as before or, in the 8-bit mode, one byte, and stage 2 has that byte's colour from a new 256-entry palette in block RAM, which is read one clock behind stage 1's index so the colour is ready when stage 2 writes the line buffer. A line in the 8-bit mode is ten DDR3 words for a 320x180 page shown at 4x or twenty for 640x360 shown at 2x, the source line being the visible line's y over 4 or over 2, and each byte written into the line buffer as two pairs at 4x or one at 2x, so horizontal scaling is the writer's, the line buffers still hold a whole 1280-pixel line, and the video's share of the DDR3 falls with the fetch. `vid_fetch` takes the line's word count as `req_len` instead of its fixed 160, `tools/ddr3_write.py` wires the six new ports into `fpga/ae350_ddr3/top.v`, `ae350_sys.sv` carries them to it, and `firmware/include/tinyvcmi.h` names the registers, the ID and the page sizes. The evidence is simulation and synthesis only. `fpga/ae350_ddr3/tb_video.v` now checks five frames and 4,608,000 pixels across three 32-bit pages, the 4x source and the 2x source, comparing every pixel of the last two against its palette colour with CPU traffic beside it, and passes with 16,588,800 TMDS symbols decoded and LATE 1 before the first frame and 1 after; the two new mutants, `MUT_ROW8` asking for source line y / 8 at 4x and `MUT_ROW2` for y / 4 at 2x, each fail it at 10 pixel errors, and both are added to `tools/sim_ae350_ddr3.sh`, whose other four mutants and `tools/sim_ddr3_ctrl.sh` with its `req_len`-carrying bench still pass. `tools/ddr3_write.py --check` reports all three variants current, and the AE350 top synthesises with no error to 196 RAM16SDP4, so the three memories map to block RAM as before. What is not done is why this is not a completed cycle: the engine's present still writes 32-bit pixels, so an 8-bit page would hold the low bytes of a 32-bit image rather than palette indexes, and no image was built or loaded, because building one costs a placement sweep and would ship a mode nothing selects. Measurement behind the target: the operator's 4.2-second capture of the adventure map shows the screen presenting at exactly 10 per second on a 100 and 200 ms cadence with under 1 per cent of the frame changing per update, so the cost is not the pixels drawn but the 880-tile recomposite `MapViewCache::render` does while the map moves, which at AE350-006's measured 59.6 cycles per pixel for an 8-bit expand is about 72 ms of a 100 ms frame; the same expansion done once, into a 640x360 page, is about 18 ms. Entry 68's Outcome says the RTL gates were not re-run because no RTL changed, which this cycle makes stale rather than wrong: `tools/sim_ddr3_ctrl.sh` and `tests/host/run.sh` were run after it and passed 12 benches each with every mutant failing. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its eight eligible paths, its Status values, its sequential number 69, and that the active log holds 69 of the 100 entries the ring buffer allows.

#### Next Steps:

The next piece is the engine's present: the 8-bit mode needs a path that turns the screen's 32-bit pixels into palette indexes once per frame instead of nothing, which means a fixed palette chosen from VCMI's own art, a conversion of the dirty rectangle's pixels to indexes into a 640x360 page, and a choice between keeping the two-page flip and writing the byte page direct; until that exists the mode is unreachable and the map stays at 10 per second. Only then does an image get built, by one seed through `tools/ae350_ddr3_sweep.sh` with `REUSE_FROM` naming `build/ae350/n1/s6`, and it is accepted on closing every clock with zero hold violations and on the operator's eye, since this mode adds a block RAM and a wider writer to the paths the pixel clock already strains. MiSTer-VCMI's patches 0004 and 0005 in `/run/media/vash/GIT/MiSTer-VCMI/patches` were read this cycle and their context matches `build/vcmi/src/client/mapView/MapViewCache.cpp` exactly, so 0004's batching of adjacent tile blits into runs is available as a cheap companion change, while 0005's full-frame reuse would replace a 32-bit copy measured at 145 ms a screen with the recomposite it removes and is not obviously a win here. The mouse trail and the label flicker of entries 66 and 67 remain unexplained and would be caught by the same unmarked-dirty-rectangle instrument that entry 66 proposed.

#### Files Modified:

- firmware/include/tinyvcmi.h
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/tb_video.v
- fpga/ae350_ddr3/top.v
- fpga/ae350_ddr3/video_ddr3.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/ddr3_write.py
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 70 COMMIT Unreleased 2026-12-01T19:21:16-07:00

#### Coming From:

Unreleased 0ee0b34

#### Purpose:

Measure whether a MiSTer-Noodles-class copy engine can supply the adventure map's frames from the 256-bit DDR3 port, since the operator's capture shows the port's cost is drawing rather than the CPU and the engine is this project's own code.

#### Outcome:

A copy and fill engine on the DDR3's 256-bit port is correct and fast enough, measured in simulation, and nothing is committed to the board yet. `fpga/ae350_ddr3/blit_stream.v` issues reads to `ddr3_arb`'s client port with 32 outstanding, writes each returned word ahead of asking for the next, and holds a request until the port takes it; it comes from MiSTer-Noodles' design and its DDR-003 record, and `fpga/ae350_ddr3/tb_blit_stream.v` drives it against a model of that port. The measurements, every one of them with 0 bad words out of the whole destination compared word for word: a 115,200-word 1280x720 copy runs in 230,447 clocks at a 44-clock read latency, 4.00 pixels a clock and 400 Mpx/s, 2.3 ms a frame; a fill of the same size is 4097 clocks, 8.00 pixels a clock; and with the port refusing requests one clock in two, one in three and one in four the copy runs at 2.00, 2.67 and 3.00 pixels a clock, 200 to 300 Mpx/s and 3.1 to 4.6 ms a frame, still 0 bad. For comparison MiSTer-Noodles measures 80.1 to 81.2 Mpx/s for uncapped blits on its 64-bit port, so this port carries two to five times the traffic and the 30 fps target is not in question. Four defects were found and fixed by the bench rather than by reasoning, and one of them was a wrong design claim of this cycle's own: a one-entry skid for returned words looked sufficient because `ddr3_arb` returns read data in request order, but the port is shared with the video fetcher and the CPU, and with the port refused one clock in two the engine hung because a returned word had nowhere to land and was lost. The returns therefore go into a FIFO, and it must be as deep as the reads allowed in flight, because `room` is tested when a read is offered and its word arrives later: sized at four against 32 it stalled at one refusal in three, and at 32 it passes every case. The other three were the read address being offered from the registered `issued` during the cycle that read was accepted, so word 0 was fetched twice and every write after it slid by one; a write being offered from the FIFO head in the same cycle the head was popped, which wrote word 0 twice; and `words` being 16 bits, which wrapped on a frame's 115,200. The engine synthesises for GW5AST-138 under `synth_gowin` with 0 errors, 1,723 cells and 128 `RAM16SDP4`. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its two eligible paths, its Status values, its sequential number 70, and that the active log holds 70 of the 100 entries the ring buffer allows.

#### Next Steps:

The engine is a spike that answers a throughput question; it is not yet a blitter. Before it can drive VCMI's drawing it needs the operations the engine of MiSTer-Noodles already has and this one does not: colour-key, the two blends, and a descriptor batch, which is where `rtl/blit_copy64.sv` and `sprite_batch.sv` in `/run/media/vash/GIT/MiSTer-Noodles` should be ported rather than rewritten, together with their keyed and scalar half-word writes, which need the byte-mask read-modify-write path `ddr3_arb` already carries. Then it must be wired beside the video fetcher into that arbiter, which is the real contention test the model here only approximates: the 200 to 300 Mpx/s under refusal is a model's figure, not the board's, and the arbiter's own behaviour when a blitter reads and writes continuously against scanout is unmeasured. The SDL side is `MiSTer-GemRB`'s `sdl-renderer/noodles/SDL_render_noodles.c`, 3,357 lines, which is the drop-in renderer backend VCMI would use in place of the software one. Audio is deferred at the operator's direction and TinyVCMI still has none; TinyExult's `i2s_out.sv` is the proven starting point when it is taken up. The 8-bit indexed mode of entry 69 stays in the fabric but is not VCMI's path, because VCMI's screen and the map's tile blits are 32-bit copies and a 32-bit-to-8-bit present would add work rather than remove it.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/tb_blit_stream.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 71 COMMIT Unreleased 2026-12-01T19:30:25-07:00

#### Coming From:

Unreleased 5a67b5d

#### Purpose:

Add the colour-key operation to the port engine, since the adventure map's measured drawing is a 32-bit copy and a colour-keyed tile blit and only the copy was implemented.

#### Outcome:

The engine now does colour-key as well as copy and fill, and on this port the operation costs nothing beyond the copy: `ddr3_ctl` takes a write mask in which bit *k* suppresses byte *k*, so a pixel equal to the key is left untouched by setting its four mask bits, and no destination read is needed at all. That is simpler than MiSTer-Noodles' engine, which retires keyed pixels as ordered half-word writes against a 64-bit port. The comparison is on RGB only, as Noodles' `docs/BLITTER.md` requires, because the X lane carries alpha and including it would stop opaque and transparent copies of one colour from matching. Measured with every destination word compared: `key 4096 words` is 32,768 pixels in 8,199 clocks, 4.00 px/clk, 0 bad, with 12,288 pixels actually keyed out; under a port refusing one request in two it is 2.00 px/clk and one in three 2.66, both 0 bad; the copy and fill results of entry 70 are unchanged and still 0 bad. The engine synthesises for GW5AST-138 with 0 errors and 2,151 cells, up from 1,723 for the extra mask logic. The bench earned its keep three more times and each fault was in the test rather than the engine: its model regenerated the source pattern instead of reading the array, so a source the test had set up specially was invisible; its destination overlapped the source once the model began reading memory, so a frame-sized copy overwrote words it had not fetched; and it ignored the write mask, without which a keyed pixel looked written and a broken colour-key passed. A fourth fault was the engine's, and the mask's polarity was inverted twice before the header in `ddr3_ctl.v` settled it: a mask bit of 1 suppresses a byte and 0 writes it, so a plain write is an all-zero mask, where the first version sent all ones and wrote nothing. The colour-key test is also made non-vacuous: it counts the keyed pixels and fails if there are none, which it did on the first attempt because the pattern never produced a pixel equal to the key, and a `MUT_NOKEY` mutant that ignores the key is confirmed to fail it at 12,288 bad words. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its two eligible paths, its Status values, its sequential number 71, and that the active log holds 71 of the 100 entries the ring buffer allows.

#### Next Steps:

The blends and the descriptor batch are what remains of the engine before it can stand in for the whole SDL software renderer: `rtl/blit_blend.sv` and `sprite_batch.sv` in `/run/media/vash/GIT/MiSTer-Noodles` are the sources, and a blend is the first operation here that needs to read the destination, which is a read-modify-write the write mask cannot supply by itself. After that the engine goes beside the video fetcher into `ddr3_arb`, and only then is the contention figure a board measurement rather than a model's: the arbiter's behaviour when a blitter reads and writes continuously against scanout is the one thing simulation here cannot answer, and it is the next thing that could still say no. The SDL side is `MiSTer-GemRB`'s `SDL_render_noodles.c`, 3,357 lines, to be ported once the engine can express what VCMI's renderer asks for. Audio remains deferred at the operator's direction and TinyVCMI still has none.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/tb_blit_stream.v

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 72 COMMIT Unreleased 2026-12-01T19:44:34-07:00

#### Coming From:

Unreleased 7e1f8fa

#### Purpose:

Put the port engine on the same arbiter as the screen, so the contention figure that all its earlier numbers rest on is the hardware arbiter's answer rather than a model's.

#### Outcome:

The blitter is now a client of `ddr3_arb` and keeps 175 Mpx/s while the screen and the CPU use the same port, with the picture it writes correct. `fpga/ae350_ddr3/ddr3_arb.v` gains a third client, `b_`, beside the video's `v_` and the CPU's `c_`, arbitrated as MiSTer-Noodles arbitrates its own: the video's one-entry slot still wins unconditionally, because a starved scanout is a torn line, and the CPU and the blitter then alternate through a round-robin register so neither can starve the other. The read tag widened from one bit to two, 01 the video, 10 the CPU and 11 the blitter, and the in-flight counts and the `b_err` flag follow it; the diagnostic word gained `x_blt` and `b_err`. `tools/ddr3_write.py` wires the new port into `fpga/ae350_ddr3/top.v` and `--check` reports all three variants current, and `tb_video.v` and `fpga/ddr3_ctrl/tb_ctrl.v` tie the client off. The measurement is `fpga/ae350_ddr3/tb_blit_arb.v`: the real `ddr3_arb` and the real `blit_stream.v`, with the arbiter's own controller side taking a request every second clock and returning reads 44 clocks later, the video asking for a line's 160 words every 2,222 clocks as the raster needs them, and the CPU posting a write every seven clocks and a read in four. A 1280x720 copy of 115,200 words took 527,040 clocks, 5.27 ms, 174.9 Mpx/s, 189.7 frames a second if a frame were one such copy, with 0 bad words out of the whole destination, 49,412 CPU writes and 16,471 reads accepted meanwhile and no error flag set on any of the three clients. That is 2.2 times MiSTer-Noodles' 80 Mpx/s on a 64-bit port, and it is the number that matters: the model's 400 Mpx/s with the port free and 200 to 300 under refusal become 175 beside a live scanout. The arbiter change is regression-tested rather than assumed: `tools/sim_ddr3_ctrl.sh` passes with every mutant failing, including the hand-over mutant, and `tb_video.v` passes with every pixel of five frames and 16,588,800 TMDS symbols correct, 857,066 CPU writes and 855,940 reads beside them and LATE unchanged. The bench again found its own faults before the design's: its controller model dropped writes so the array never held the frame, its destination was past the end of the array, and its CPU traffic overlapped the blitter's destination, which left one bad word that looked like an engine fault and was the bench's. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its six eligible paths, its Status values, its sequential number 72, and that the active log holds 72 of the 100 entries the ring buffer allows.

#### Next Steps:

The arbiter now has the third client but nothing drives it yet: the engine is instantiated in the bench and not in `top.v`, and its descriptor has to come from somewhere, which is the command ring and the register interface that MiSTer-Noodles' `link_ring.sv` and `cmdq.sv` provide and this project has not. That interface is the next piece, together with the blends (`rtl/blit_blend.sv` there) that are the first operation needing a destination read; colour-key, copy and fill are done. After the interface, the SDL side is `MiSTer-GemRB`'s `SDL_render_noodles.c`, 3,357 lines, and only then can the adventure map be measured on the board with the engine drawing it, which is what the 30 fps claim finally rests on. The remaining risk has moved: it is no longer throughput, which is now measured beside real scanout, but whether a coherent placement exists with a blitter added to the AE350 image, since the image already fails to close on most seeds and the engine adds 2,151 cells and a second client's routing to the port. Audio stays deferred at the operator's direction.

#### Files Modified:

- fpga/ae350_ddr3/ddr3_arb.v
- fpga/ae350_ddr3/tb_blit_arb.v
- fpga/ae350_ddr3/tb_video.v
- fpga/ae350_ddr3/top.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/ddr3_write.py

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 73 COMMIT Unreleased 2026-12-01T22:19:08-07:00

#### Coming From:

Unreleased b75049a

#### Purpose:

Find whether any placement closes with the blitter added to the AE350 image, since the engine's throughput is measured and the placement lottery is the remaining obstacle to it ever running on the board.

#### Outcome:

No placement closes: three sweeps of eight seeds each, twenty-four placements, and none meets `pclk` at 100 MHz, though the best of them reached 92.32 MHz. The baseline it is compared against is `build/ae350/n1/s6`, the card's image, which closes `pclk` at 100.98 MHz with `bus_clk` 75.27, `pix_clk` 101.40 and `core.rx.clk` 59.94 all passing, so the engine and its third arbiter client cost about nine MHz of closure on this design. The engine is real in the netlist rather than optimised away, at 87,976 cells and 38,282 registers with `blit_stream` present, and it is given a descriptor by new registers in `exts_video.sv` at 0xe801001c through 0xe8010038, which is also the first piece of the interface a program needs. Three defects were found and fixed between the sweeps, each one mine and each found by reading the routed critical path rather than by guessing: a round-robin register between the CPU and the blitter sat at the head of the request-selection mux, which was replaced with static priority and bought about eight MHz; a 32-bit `issued - ret` subtraction gated 25 address and 256 data clock enables and carried 3.5 ns of route in a 12.07 ns path, which became a five-bit in-flight counter; and the raw `b_valid` crossed the die into the chain that decides `c_ready` and so the CPU's address-register enable, which is now taken through a one-entry skid. A fourth defect was latent rather than slow: `ddr3_arb`'s `dbg` was declared 27 bits while its concatenation had grown to 30, so `b_err` was truncated away and `tb_blit_arb.v` read a neighbouring bit as `c_err` and reported a phantom fault, which is now 30 bits. The returned-word FIFO also went from 32 deep to 8: at 256 bits an entry, 32 was 8,192 flops of the design's 38,282, and measured throughput against the real arbiter was identical at 8, 16 and 32, 174.9 Mpx/s, because the port is the bottleneck rather than the latency. Everything the engine does still passes: copy, fill and colour-key are pixel-exact in `tb_blit_stream.v`, including a full 115,200-word frame and 12,288 keyed pixels, and `tb_blit_arb.v` holds 174.9 Mpx/s with 0 bad words beside scanout and CPU traffic with all three arbiter flags clear, while `tools/sim_ddr3_ctrl.sh` passes with every mutant failing. The sweeps' build directories were removed after their results were recorded because the disk filled to 100 per cent and the last sweep could not finish all eight seeds, which is why four of its seeds report no result. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its eight eligible paths, its Status values, its sequential number 73, and that the active log holds 73 of the 100 entries the ring buffer allows.

#### Next Steps:

Closure is now the only thing between the engine and the board, and there are three ways at it, none of them a sure thing. The cheapest is more seeds: the design has closed on as few as one seed in thirty-two before, and the best of these twenty-four was 92.32 MHz, so a wider sweep may yet find one, at about thirty-five minutes a round with eight in parallel. The second is to make the engine smaller, which is where the remaining fat is: its 256-bit write data and 32-bit mask registers sit beside the arbiter's own, the 2,048-flop FIFO could be halved again while throughput stays port-bound, and the copy walks one word a cycle where a burst of eight would need fewer comparison and selection levels. The third is to accept that a blitter on this die cannot share this image's `pclk` and to give it its own clock domain, which costs a crossing and is a larger change than either. The disk is at 100 per cent of 938 GB and needs the operator's attention before another sweep runs; `build/` is excluded from the repository, so nothing here is lost from the record beyond the routed JSONs, whose per-seed clocks are kept in `build/sweep-summary`. Audio stays deferred at the operator's direction.

#### Files Modified:

- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/ddr3_arb.v
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/tb_blit_arb.v
- fpga/ae350_ddr3/tb_video.v
- fpga/ae350_ddr3/top.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/ae350_ddr3_sweep.sh
- tools/ddr3_write.py

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 74 COMMIT Unreleased 2026-12-01T23:16:36-07:00

#### Coming From:

Unreleased 46bdecb

#### Purpose:

Shrink the engine and try eight more placements, on the reading of entry 73 that the blitter costs about nine MHz of `pclk` closure and that a smaller engine would raise the odds of a seed that closes.

#### Outcome:

Neither shrink helped and no seed closes, so this narrows the problem rather than solving it. Two changes went in, both justified by measurement: `ddr3_arb` now registers only the blitter's valid bit, because the payload needs no copy while the blitter holds its request until it sees `b_ready`, which removes 314 flops that entry 73 had added for nothing; and the returned-word FIFO dropped from eight to four entries, which against the free-port model does cost throughput, 400 to 333 Mpx/s, but against the real arbiter costs almost none, 174.9 to 174.6 Mpx/s, the port being the bottleneck. The engine still passes everything: copy, fill and colour-key are pixel-exact in `tb_blit_stream.v` including a full 115,200-word frame and 12,288 keyed pixels, and `tb_blit_arb.v` passes with 0 bad words and all three arbiter flags clear. Eight fresh seeds then gave `pclk` at 75.90, 78.86, 81.65, 81.84, 84.72, 84.77, 85.19 and 85.35 MHz, none closing, and `bus_clk` failed on two of the eight. That is no better than the 92.32 MHz best of entry 73 and worse than its 85 to 92 spread, and the flop count barely moved, 38,282 to 38,281, so the shrink did not reach the registers that matter. Reading the best seed's critical path says why: it runs from `v_slot` through the idling register into the blitter's write-enable chain and back across 3.25 ns of route to the arbiter's blitter address register enable, 11.72 ns in all, which is control fan-out between two blocks that are now far apart rather than logic depth. Taken with the four successive attempts of entry 73, each of which moved the path to a new place without moving the closure, the evidence now points away from micro-optimisation: `pclk` in this image is limited by the placing and routing of a design that was already near its limit, and adding a second high-traffic client to the arbiter cannot be paid for by removing a few hundred flops. The disk problem of entry 73 is gone: the operator cleared the build directories of TinyGBA, TinyVCMI, TinySNES and Tang-PSX, 436 GB in all, and the sweep ran to all eight seeds. That also removed the routed JSONs and nextpnr logs of entries 70 to 73, so their critical paths can no longer be re-read; their per-seed clocks are in those entries and in the commits, and this entry's are in `build/ae350/bl5`. The boot ROM's `build/firmware/boot/boot.hex` is likewise regenerated rather than kept, by `make -C firmware/boot BUILD=$PWD/build/firmware/boot`. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its two eligible paths, its Status values, its sequential number 74, and that the active log holds 74 of the 100 entries the ring buffer allows.

#### Next Steps:

The remaining choice is between giving up the shared clock and giving up the third client, and the operator should pick. Giving the blitter its own clock domain is the option the evidence favours: the engine already runs on `pclk` and drives `ddr3_arb`'s client port, so a domain of its own needs a request/return crossing into that port rather than a redesign, and it takes 2,151 cells of blitter logic out of the `pclk` cone that has been failing for four sweeps. The alternative is to stop sharing `ddr3_arb` at all and have the blitter hold its own slice of time on the controller, which is a change to `ctrl_glue` rather than to the arbiter. Either is a larger cycle than another seed sweep, and neither should be started without the operator's decision because they pull in different directions. What does not change: the engine's function and its 175 Mpx/s beside live scanout are measured and reproducible, so the work is not at risk, only the image that would carry it. Audio stays deferred at the operator's direction.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/ddr3_arb.v

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 75 COMMIT Unreleased 2026-12-01T23:24:33-07:00

#### Coming From:

Unreleased fb9b358

#### Purpose:

Give the blitter its own clock domain, the option the operator chose after entry 74 showed that no placement closes with the engine in the pclk cone.

#### Outcome:

The clock side is built and the crossing is not correct, so the work is set aside rather than committed: the tree is back at `fb9b358` and the attempt is kept in a named git stash, `WIP: blitter own clock domain (CDC not yet correct)`, which is the only copy. What was built and is sound: `tools/ddr3_write.py` gains `BLIT_PLL`, an instance on the spare PLL_R[2] site and the 50 MHz board oscillator giving 125 MHz by an integer divisor, MDIV 25 over ODIV0 8, placed by `top.cst` and constrained in `open.sdc` at 8.0 ns, with an assertion that the two divisors are present. `ddr3_arb` gained the crossing as ports, `bclk` with `b_req`, `b_we`, `b_addr`, `b_wdata` and `b_wmask` on the blitter's side and `b_ack`, `b_ret` and `b_rdata` back, and `blit_stream`'s port changed to match; both files lint clean, and the engine itself passes every test it passed before, so the arithmetic, the FIFO and the ops are not in question. What does not work is the handshake. Three protocols were tried and all three failed in simulation in ways that are now understood: a toggle with a still payload let the blitter's counters run away because `d_ack` was read as a level and every cycle looked accepted; a level handshake then deadlocked because the blitter held `d_valid` until it saw the acknowledgement fall, while the arbiter held the acknowledgement until it saw `d_valid` fall; and after the blitter was made to drop `d_valid` in the cycle it was taken, the request path worked and the reply path did not, with 31 words returned tagged to the blitter and only one delivered across the pclk-to-bclk direction, so a whole 1280x720 copy finished in 3.7 ms and wrote almost nothing correct. That last measurement is the useful one: it says the return crossing, not the request crossing, is where the remaining fault lies, and that the request path as it stands can sustain well over the 175 Mpx/s the single-clock design reached. Nothing was synthesised, placed or deployed, and no sweep was run. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, that Files Modified is `None.` because nothing was committed, its Status values, its sequential number 75, and that the active log holds 75 of the 100 entries the ring buffer allows.

#### Next Steps:

Recover the attempt with `git stash pop` and fix the return path first, since it is now the only part known to be wrong: the arbiter toggles `br_tog` once per blitter word returned and the bclk side pulses `b_ret` on each edge, but only one pulse of thirty-one arrived, so the fault is either in the toggle's sampling or in the way `br_tog` is written inside the same always block that resets it. A four-entry asynchronous FIFO with Gray pointers, as `ahb_ddr3` already uses for its own crossing, is the form to prefer over a handshake for the returns, because returns are a stream and not a single handshaken event; the request path can keep the four-phase handshake that now works. Once both directions carry data, `tb_blit_arb.v` is the gate and it already reports bad words, so it will say whether the copy is exact before anything is placed. Then the closure question of entry 74 is answered by a sweep of eight seeds in the same way, and the engine leaves the pclk cone as this cycle intended. Audio remains deferred at the operator's direction.

#### Files Modified:

None.

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 76 COMMIT Unreleased 2026-12-02T00:47:45-07:00

#### Coming From:

Unreleased 3747cb9

#### Purpose:

Make the blitter's clock crossing work, so that the engine leaves the pclk cone that closes at 100.98 MHz without it and stopped at 92.32 MHz with it (entries 73 and 74).

#### Outcome:

The crossing works, and finding out why it kept failing turned up two real faults in the engine that neither bench could see. The crossing is now two Gray-pointer queues, one each way, using `xfifo_w` and `xfifo_r` from `ahb_ddr3.v` rather than anything new: requests go in with `b_push` and back off with `b_full` on the blitter's 125 MHz `bclk`, words come back on `b_rvalid` with the head of the return queue on `b_rdata`. Entry 75 recorded three handshake protocols failing; all three are now explained, and each failed for a different reason. A toggle read as a level let the blitter's counters run away. A four-phase handshake deadlocked, each side waiting for the other to lower its signal. With the blitter made to drop its request on acknowledgement, the acknowledgement level outlived the request, so a request presented again in the next clock counted as accepted twice, and four reads went in while one reached the controller. A queue has no such window, and it also removes the round trip, so a request can be offered every clock. Two bugs in the queue's own use were caught by its built-in checks rather than by reasoning: `full` is registered and lags the pointer by a clock, so a producer that pushes in the clock it samples that flag overran the queue, fixed by exposing the LEAD-aware `room` and qualifying the push with it; and `blit_stream`'s in-flight bound did not count the read being taken in the same clock, so five reads went out against a bound of four and the return queue, which that bound is what sizes, overflowed. The second is a fault in the engine, not in the crossing. The larger find is the address unit. The DDR3 port is addressed in 256-bit words, not bytes: `video_ddr3.v` reads a 1280-pixel line as 160 words at plus one each, and the framebuffer's `0x7f000000` in the A25's view is word `0x1f80000`, which is exactly the reset value `base_line`. `blit_stream` scaled its word index by 32 as though the port took byte addresses, and both benches modelled the same wrong convention, so the engine and its models agreed with each other and both were wrong. Against the real port a 1280x720 copy would have walked the framebuffer at 32 times the intended stride and left the page after about 3,600 words. `exts_video`'s descriptor registers had the same fault in a worse form: `BLIT_DST` and `BLIT_SRC` took `hwdata[24:0]` raw, and `0x7f000000` needs 31 bits, so a program writing the framebuffer address would have put the blitter at word 0. Both now shift like BASE does, `hwdata[29:5]`. The engine adds its running index directly. The benches are corrected to the port's real convention, and the correction is checked by mutation rather than asserted: putting the 32-times scaling back makes `tb_blit_stream` report 111,600 bad words of 115,200 on the full frame, the same "wrote almost nothing correct" signature entry 75 measured through the broken crossing. On timing, the first placement sweep of the queue-fed design made pclk worse, not better, at 70.53, 71.00 and 74.01 MHz on three seeds, and the critical path was not the crossing at all but `arb.tag` through the three counts' decrement chain, because the 314-bit queue RAM read fed `x_we` and through it `push`, which writes a tag and decrements a count. A one-entry holding register now sits between the queue's RAM and the arbiter's mux, which is the shape entry 74's skid had when the engine was still in the pclk cone, and it keeps the queue's freedom from the round trip. Two more bugs appeared in that register and were fixed before placing it again: clearing it when the mux would grant it rather than when the request register could actually take it lost requests outright, and refilling it only in the clock after it emptied halved the accepted rate. Sweep bl7 was started on the corrected design and had not finished a seed when this entry was written, and its synthesis predates the address fix, so whatever clocks it reports describe a design that would not copy correctly on the board; they answer the closure question and nothing else. Verified on the current tree: `tb_blit_arb` against the real arbiter with scanout and CPU traffic passes at 139.9 Mpx/s, 6.59 ms a frame, 0 bad words and all three error flags clear; `tb_blit_stream` passes all eight runs with 0 bad; `sim_ddr3_ctrl.sh` is 12 PASS and 0 FAIL; `tools/ddr3_write.py --check` reports every generated source current, including the new `blit_pll` at PLL_R[2], its `top.cst` placement and the 8.0 ns `blit_clk` constraint; `exts_video` elaborates in Yosys. Nothing is deployed and nothing was run on the board. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its Status values, its sequential number 76, and that the active log holds 76 of the 100 entries the ring buffer allows.

#### Next Steps:

The engine is now correct and measured but nothing uses it: `firmware/sdl/SDL_tinyvcmivideo.c` still presents by `SDL_memcpy` across cacheable pages, rectangle by rectangle in `copy_rect` and `copy_complement`, which is the A25 doing the work the blitter was built to take. Wiring `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN`, the constants this cycle added to `firmware/include/tinyvcmi.h`, into those two functions is the step that turns 139.9 Mpx/s into frame rate, and it is the first thing to measure afterwards rather than assume: a 1280x720 copy is 115,200 words, which is 3.6 us at that rate, against the milliseconds the A25 spends on the same copy. The cache is the hazard to get right, because the blitter reads and writes the DDR3 directly and knows nothing of the D-cache, so a dirty page must be written back before a blit reads it and a blitted destination must be invalidated before the A25 reads it; the SDL path currently calls `tv_dcache_wbinval` once per present and that is not sufficient once the copy moves out of the CPU. Do the sweep once per real change and not per edit, since a sweep costs about forty minutes and its answer is only about closure. When a seed finally closes pclk, the timing question of entries 73, 74 and this one is answered and the board measurement of the map can follow. Audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/include/tinyvcmi.h
- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/ddr3_arb.v
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/open.sdc
- fpga/ae350_ddr3/tb_blit_arb.v
- fpga/ae350_ddr3/tb_blit_stream.v
- fpga/ae350_ddr3/tb_video.v
- fpga/ae350_ddr3/top.cst
- fpga/ae350_ddr3/top.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/ddr3_write.py
- tools/sim_ae350_ddr3.sh
- tools/sim_ddr3_ctrl.sh

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---

## 77 COMMIT Unreleased 2026-12-02T11:51:12-07:00

#### Coming From:

Unreleased bf0fe8e

#### Purpose:

Answer the pclk closure question that the blitter's separate clock domain was chosen to settle (entries 74 to 76), and repair what that work exposed.

#### Outcome:

The clock domain was the wrong lever, and two real defects had been hiding behind it. First, `blit_clk` was emitted as a plain wire in the generated `fpga/ae350_ddr3/top.v`, so `synth_gowin` dropped the net's name, `open.sdc`'s 8.0 ns constraint matched nothing, and `tools/ddr3_pin_seed.sh` refused every seed of the first sweep with "a constraint matched nothing"; the 125 MHz domain had therefore never been timed in any build, and entries 75 and 76's blitter-domain figures were measured unconstrained. `tools/ddr3_write.py` now emits `(* keep *) wire blit_clk` beside the keep that pclk and pix_clk already carry, and a netlist check confirmed the name survives synthesis. With the constraint finally binding, the eight seeds of `build/ae350/bl8` closed nothing, best pclk 71.66 MHz against entry 73's 92.32 on the single-clock design, and blit_clk reached 125 MHz on no seed, its best path 11.47 ns from `blit.d_push` into the arbiter and carrying 1.85 ns of clock skew on `blit_clk` itself because `blit_pll` sits at PLL_R[2], whose CLKOUT0 does not reach the global clock network (TOOL-075). The operator chose to revert the domain, so `ddr3_arb` and `blit_stream` return to the `b_valid` and `b_ready` handshake while keeping entry 76's two substantive fixes, the port's 256-bit word addressing and the in-flight count that includes the read offered in the same clock, and the PLL, its placement, its constraint and the crossing benches went with the domain. After the revert `build/ae350/bl9` gave 90.00 MHz at best, back to entry 73's level, and on seven of its eight seeds the critical path was route-dominated, 3.15 ns of logic against 8.19 to 10.55 ns of routing, running from `xport.cmd_valid` into the arbiter while `arb` held 701 sites spread over a 13,500-site box. `tools/ae350_place.py` now constrains `arb`, `xport` and `perf` into one region beside the AE350, which they reach only through asynchronous queues, and `build/ae350/bl10` produced the first image in this project to close every clock with the blitter present, seed 2 at pclk 105.63, bus_clk 80.09, pix_clk 102.92, mclk 454.13 and core.rx.clk 60.99 MHz with zero hold violations and all 306 DDR3 pad-set tables equal to the vendor reference. The board then found the second defect. Seed 2 trained exactly as qualified, error 0, lanes 1111, 422 trials and d 1 b 2, and handed over, but `video_test` read the video ID as 00000000; entry 76 had added the blitter's eight registers to `fpga/ae350_ddr3/exts_video.sv` as 4'd8 to 4'd15 while leaving the register enum declared `localparam [2:0]`, so they truncated mod 8 and aliased the video's own, BLIT_DST onto CTRL, BLIT_KEY onto ID and BLIT_CNT onto NONE, which would have let a program writing the blitter's destination set the video's enable, mode8 and scale2. The width is now four bits, the symptom reproduced on `build/ae350/bl9`'s image as well as on seed 2, and it is invisible to the benches because `tb_video.v` models BASE and PAL writes directly and never instantiates `exts_video`. Widening the enum changed the netlist enough that `build/ae350/bl11` closed nothing, best pclk 88.95 MHz with five seeds also missing bus_clk, so a second seed sample of `build/ae350/bl12` was started and was still placing when this entry was written. Verified on the committed tree: `tools/sim_ddr3_ctrl.sh` 12 PASS and 0 FAIL and `tools/sim_ae350_ddr3.sh` 21 PASS and 0 FAIL, both exit 0; the boundary check reports 469 DFFN and 18 DFFNS on the CLKDIV with no LUT driving a clock; and `tools/ddr3_write.py --check` reports all three source sets current. `tools/ddr3_write.py --vendor --ctrl` rebuilt the vendor reference at `build/ddr3_ctrl/vendor/impl/pnr/probe.fs`, which is not committed, and its absence had made `ddr3_image_check.py` report "image differs from the vendor reference" when no reference file existed at all. Entry 76's next step stands unchanged, because nothing in firmware yet drives TV_BLIT_. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its Status values, its sequential number 77, and that the active log holds 77 of the 100 entries the ring buffer allows.

#### Next Steps:

Finish the second seed sample of `build/ae350/bl12` and report its clocks before any further timing claim, since bl11's eight seeds are one sample and the spread on identical source has already ranged from 63 to 105 MHz. Whatever it shows, the video register file needs a bench of its own, because the truncation that cost this cycle's board test exists only in `exts_video`'s decode and no simulation instantiates that module; a testbench that writes and reads every offset from 0x00 to 0x38 and checks that BLIT_DST does not disturb CTRL would have caught it and would catch the next one. Once a seed closes the corrected netlist, take it to the board and check DDR3 training from a cold start before trusting it, because the two closing-seed claims so far are both invalidated, one by the aliased registers and one by the enum fix that came after it. The blitter still has no caller: wiring TV_BLIT_DST, TV_BLIT_SRC and TV_BLIT_LEN into `SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement` is what turns its measured 139.9 Mpx/s into frame time, and the D-cache order that move requires, a flush before the blit rather than after the copy, has to be got right in the same change. Audio remains deferred at the operator's direction.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/ddr3_arb.v
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/open.sdc
- fpga/ae350_ddr3/tb_blit_arb.v
- fpga/ae350_ddr3/tb_blit_stream.v
- fpga/ae350_ddr3/tb_video.v
- fpga/ae350_ddr3/top.cst
- fpga/ae350_ddr3/top.v
- fpga/ddr3_ctrl/tb_ctrl.v
- tools/ae350_place.py
- tools/ddr3_write.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---

## 78 COMMIT Unreleased 2026-12-02T18:26:41-07:00

#### Coming From:

Unreleased 76a13ca

#### Purpose:

Two changes aimed at the two clocks that were blocking closure after entry 77, each chosen from a measured critical path rather than from a guess, and then handed on with the work unfinished.

#### Outcome:

Both changes worked and neither closed `pclk`, which is now the only failing clock and is a logic problem inside one block. The first is in `fpga/ae350_ddr3/blit_stream.v`. Entry 76's in-flight bound computes `room` with a six-bit add and a compare, and that result gated the clock enables of the offer registers inside the `if (free_now)` it qualifies, so the whole chain sat on the measured path from `arb.v_slot` to `b_addr[9].CE` at 6.20 ns of logic against 4.97 ns of routing over ten LUT levels on seed 12 of `build/ae350/bl12`. `d_addr` and then `d_we` are now loaded whenever `free_now`, outside the `room` test, because neither is sampled unless `d_valid` and `d_ready` meet in the same clock: `d_addr` belongs to the request offered that clock, and `d_we` is read only inside `ddr3_arb`'s load at line 146, so a stale value while `d_valid` is low is don't-care. Splitting it was necessary rather than careless, since doing `d_addr` alone simply moved the path to `blit.d_we.CE`. Measured across eight seeds, `build/ae350/bl14` took `pclk` from a mean of 84.02 to 90.89 MHz and its best from 89.49 to 94.14, and the engine is unchanged in behaviour and speed: `tb_blit_stream` passes all eight runs with 0 bad, including the full 115,200-word frame and 12,288 keyed pixels, the `THROTTLE` 2, 3 and 5 by `LAT_INIT` 0 and 12 matrix passes all 48 runs, and `tb_blit_arb` still reports 174.6 Mpx/s with 0 bad and all three arbiter flags clear. The second is in `tools/ae350_place.py`. The AE350 macro is fixed at X159 Y0 and the EXTS window's handshake is combinational through it, EXTS_HREADYIN in and EXTS_HSEL out, but the three slaves' hready registers and their combiner had been scattered to X126 to 144 Y12 to 28, which put `soc.video_regs.hready` to `soc.regs.hready` at 3.77 ns of logic against 8.01 to 10.39 ns of routing and failed `bus_clk` on two seeds of eight at 73.44 and 70.67 MHz. The 25 handshake cells now take a region of their own at X150 to 180 Y0 to 26 beside the macro, taken out of the soc group first so no cell holds two constraints, and block RAMs are excluded by type so the soc region keeps its RAMs on rows 9, 27 and 45. `build/ae350/bl15` then passed `bus_clk` on all eight seeds, worst 78.84 MHz against 75.01 needed, and its `pclk` came out at a mean of 90.32 and a best of 93.69, indistinguishable from bl14, which is itself the useful result: moving 25 cells across the die did nothing to `pclk`, so that path is not a block-to-block span. Verified on the committed tree: `tools/sim_ddr3_ctrl.sh` 12 PASS and 0 FAIL and `tools/sim_ae350_ddr3.sh` 21 PASS and 0 FAIL, both exit 0, with zero hold violations and all 306 DDR3 pad-set tables equal to the vendor reference on every seed of both sweeps. Two things were learned about reading these sweeps and are recorded because they cost time: a seed still in the router reports meaningless clocks, so bl15 seeds 5 and 7 read 46.87 and 56.96 MHz mid-route and finished at 88.36 and 91.35, and no seed should be quoted before it reports program finished; and the eight-seed spread on an unchanged netlist is now small enough, 87.4 to 93.7, that a change worth less than about 3 MHz of mean cannot be distinguished from placement. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its two eligible paths, its Status values, its sequential number 78, and that the active log holds 78 of the 100 entries the ring buffer allows.

#### Next Steps:

The next agent inherits one failing clock and a diagnosis, not a blank page. `pclk` needs about ten per cent and the path to fix is `arb.dbg` into `arb.v_dec`'s clock enable, 4.04 ns of logic against 6.58 ns of routing over eight hops on seed 1 of `build/ae350/bl14`: the 32-bit tag select indexed by `t_r`, through `ret_owner`, into the video client's decrement enable, which is the same 32-bit select entry 36's comment already flagged. The candidate fix is to register `ret_owner` so the tag read and the enable separate, and it must be gated on `tools/sim_ddr3_ctrl.sh`, which carries the hand-over mutant, and on `tb_blit_arb`'s throughput figure, because a register there changes when a returned word is attributed and DDR3-006 records that getting this wrong hands the CPU the video's words. Do not reach for another placement region first: bl15 shows placement no longer moves `pclk` at all. When a seed does close, the board gate is still owed, because the two closing-seed claims so far were both invalidated, bl10 seed 2 by the aliased video registers and the bl11 and bl12 netlists by the enum fix that followed. Note that `build/ae350/bl10`, `bl13` through `bl15` are on disk and uncommitted and can be deleted; the closing numbers are in this entry and in entry 77. The blitter still has no caller, so nothing in firmware drives TV_BLIT_ and its 174.6 Mpx/s buys no frame time yet; wiring it into `SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement` remains open, and so does the D-cache order that move needs. Audio remains deferred at the operator's direction.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- tools/ae350_place.py

#### Status:

- Build: PASS
- Deployment: NOT RUN
- User Test: NOT RUN

---
## 79 COMMIT Unreleased 2026-12-02T21:06:00-07:00

#### Coming From:

Unreleased 6467a89

#### Purpose:

Take the last `pclk` path entry 78 named, the tag select behind `ret_owner`, out of the client enables by making the returning word's owner a register, and measure what that buys across eight seeds.

#### Outcome:

The path was broken up but nothing closed, and the register I added in its place became the new worst path, so this cycle reports a structural improvement it cannot yet cash. `fpga/ae350_ddr3/ddr3_arb.v` no longer reads `tag[2*t_r +: 2]` combinationally into the three `*_rvalid` data inputs and the three `*_dec` enables; the owner is held in `ret_owner`, loaded one cycle ahead from a lookahead index `t_r_nx = t_r + x_rvalid`. That index is exact rather than approximate: since `t_r` advances only on `x_rvalid`, the previous cycle's `t_r` plus (or plus zero) equals this cycle's `t_r`, so reading the array early at that index reads the entry the next returning word will use. One case had to be handled that entry 78's sketch did not cover, where a push lands on the very entry being read, which is the empty queue's first read and every pop-and-push cycle: the array does not hold that entry yet, so `ret_owner_nx` takes its owner from `push_owner` when `push && t_w == t_r_nx`, and without that branch the register would carry the retired entry's owner into the read just queued, which is DDR3-006's fault by another route. Client-visible behaviour is unchanged, with rvalids still rising on the `x_rvalid` cycle and `rdata` still taken straight from `x_rdata`, and the two blitter benches reproduce their pre-change cycle counts exactly: `tb_blit_arb` reports 174.6 Mpx/s over 527,690 clocks with 0 bad words and `b_err`, `c_err` and `v_err` all clear, the same 527,690 as before the change, and `tb_blit_stream` passes all eight workloads with 0 bad. Both gates pass on the committed tree: `tools/sim_ddr3_ctrl.sh` 12 PASS and 0 FAIL including the in-read-pass hand-over case and its `MUT_HAND` mutant, and `tools/sim_ae350_ddr3.sh` 21 PASS and 0 FAIL with every mutant still failing, `MUT_TAG` among them, which is the guard on this change's own attribution. `tools/ddr3_boundary_check.py` reports 469 `DFFN` and 18 `DFFNS` on the CLKDIV with no LUT on a clock, and the netlist is 89,663 cells against bl15's 90,490, with LUT4 down 336 to 46,632 and DFF up 2 to 41,488, because the register collapsed several select-and-compare cones. The sweep `build/ae350/bl16`, seeds 1 to 8, closed no seed: `pclk` came out at 91.37, 91.50, 93.91, 97.17, 86.69, 94.27, 89.63 and 92.31 MHz, mean 92.11 against bl15's 90.32, best 97.17 against 93.69, and `bus_clk` at 80.00, 77.52, 77.47, 73.72, 78.08, 80.04, 83.39 and 83.77, failing once at seed 4 where bl15 passed all eight. Those figures cannot carry a claim: entry 78 fixed the threshold at about 3 MHz of mean, and 1.79 MHz is under it, so the gain is indistinguishable from placement, and seed 4's 97.17 MHz is a best-of-eight rather than a property of the netlist. What the cycle does establish is where the time now is. A `tools/ddr3_sta.py` census of seed 4, taken through a `REUSE_FROM` rebuild that reproduced the placement at 0.9916 coverage, lists 22 failing `pclk` endpoints where entry 78 had one dominant path, with `arb.v_dec` gone from the list, and the new worst is `arb.r_own_DFFRE_Q_1.D` at -1.59 ns on the census's own arcs, whose path runs from `glue.cpu_own` through an `ALU_SUM`/`ALU_COUT` chain that is the `t_r_nx` adder into a 5-bit compare against `t_w`; so the fix traded a 10.6 ns select for an 11.6 ns add-and-compare, and removing the carry is the next move. The census also shows the `bus_clk` failures are not this change's and not the blitter's, all 48 being in `soc`, worst `soc.regs.hold_DFFRE_Q_1.D` at -2.66 ns, which is the STALL report's formatter that entry 36 named and no cycle has fixed, while `soc.regs.hready`, which entry 78's region targeted, does not appear at all. Both gaps are small on nextpnr's own numbers rather than the ten per cent this project had assumed: seed 4's `pclk` is 10.29 ns against 10.00 and its `bus_clk` 13.57 against 13.33, each about 0.3 ns. The census reads about 12 per cent pessimistic against nextpnr, as TOOL-065 predicts, so it was used for which endpoints and not for absolute slack. Nothing was deployed: no seed closed every clock, the board was up in 2-wire mode on `/dev/ttyACM0` as `ffff:5454` and was left untouched, and no image was loaded. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its single eligible path, its Status values, its sequential number 79, and that the active log holds 79 of the 100 entries the ring buffer allows.

#### Next Steps:

Take the adder out of the lookahead, which is the one change the census points at: replace the `t_w == t_r_nx` comparison, whose `t_r_nx` carry chain is now the worst `pclk` endpoint, with two independent compares off registers, `t_w == t_r` and `t_w == t_r + 1`, selected by `x_rvalid`, so no carry feeds the mux, and gate it on `tools/sim_ddr3_ctrl.sh` with its hand-over mutant, `tools/sim_ae350_ddr3.sh` with `MUT_TAG`, and `tb_blit_arb`'s 174.6 Mpx/s and 0 bad, because a change to when a returned word is attributed is exactly what DDR3-006 warns about. The `bus_clk` side is separate and independently worth doing: the STALL report's formatter, `soc.regs.hold` through the 111-character barrel shift, is 48 endpoints and -2.66 ns on the census, it has been the named largest closure lever since entry 36, and registering it is a contained change that does not touch the DDR3 path. Both gaps are about 0.3 ns on nextpnr's numbers, so either could close a seed and the pair together probably closes one, but neither should be assumed to: run one eight-seed sweep per real change and not per edit, since a sweep costs about forty-five minutes and its answer is only about closure. Judge any sweep against entry 78's about-3-MHz threshold rather than against its best seed. Do not reach for another placement region, and do not re-derive the remaining gap from entry 78's ten per cent, which was measured on a different netlist and is now wrong by an order of magnitude. When a seed does close, the board gate is still owed and the two closing-seed claims before entry 78's revert were both invalidated, so it needs a cold-start DDR3 training check before any picture claim. The blitter still has no caller, so wiring `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN` into `SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement`, with the D-cache flush ordered before the blit rather than after the copy, remains what turns 174.6 Mpx/s into frame time. Audio remains deferred at the operator's direction. `build/ae350/bl10`, `bl13` through `bl16` and `bl16sta` are uncommitted and can be deleted.

#### Files Modified:

- fpga/ae350_ddr3/ddr3_arb.v

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---
## 80 COMMIT Unreleased 2026-12-02T22:14:00-07:00

#### Coming From:

Unreleased e754559

#### Purpose:

Remove the adder that entry 79 put in front of the tag select, which its census had shown to be the new worst `pclk` endpoint, by reading both candidate owners at register-only indices and letting `x_rvalid` select between them.

#### Outcome:

The change does exactly what it was asked to locally and nothing for the design, and the sweep it produced is a net loss, so this is committed as a failure carrying a diagnosis rather than as a fix. `fpga/ae350_ddr3/ddr3_arb.v` no longer forms `t_r + x_rvalid` as one signal; it reads `own_lo = tag[2*t_r +: 2]` and `own_hi = tag[2*(t_r + 1) +: 2]` at indices that depend on registers alone, selects between them with `x_rvalid`, and does the same for the push-lands-on-the-read hit test, so `x_rvalid` now drives only two 2:1 selects instead of feeding an adder whose carry chain reached the array mux and the compare. The rewrite is exactly equivalent rather than approximately so, which was checked exhaustively over all 4,096 combinations of `t_r`, `t_w`, `x_rvalid` and `push` against entry 79's form with 0 mismatches. Every gate passes unchanged: `tools/sim_ddr3_ctrl.sh` 12 PASS with the hand-over case and its `MUT_HAND` mutant, `tools/sim_ae350_ddr3.sh` 21 PASS with every mutant still failing, `MUT_TAG` among them, both blitter benches reproducing their cycle counts exactly, `tb_blit_arb` at 174.6 Mpx/s over 527,690 clocks with 0 bad words and all three flags clear, and `tb_blit_stream` 8 of 8 workloads with 0 bad; `tools/ddr3_boundary_check.py` reports 469 `DFFN` and 18 `DFFNS` on the CLKDIV with no LUT on a clock. The sweep `build/ae350/bl17`, seeds 1 to 8, closed no seed and moved backwards on one clock. `pclk` read 95.42, 84.78, 95.17, 88.67, 95.94, 91.14, 92.70 and 91.68 MHz, mean 91.94 against bl16's 92.11 and best 95.94 against 97.17, which is a change of -0.17 MHz on the mean and well inside entry 78's about-3-MHz placement noise. `bus_clk` read 73.27, 73.24, 72.68, 70.40, 78.04, 74.09, 71.52 and 73.13 MHz, mean 73.30 against bl16's 79.25, and it now fails on 7 seeds of 8 where bl16 failed on 1. The local effect is nevertheless the intended one and is measured: on seed 1's census `arb.r_own` has left the failing list and the arbiter's worst endpoint fell from entry 79's -1.59 ns to -0.60 ns, and `pclk`'s worst is now a blitter path, `blit.d_valid` at -1.89 ns, which is the in-flight-bound logic of entries 76 and 78. What the census also shows is two different kinds of failure that the seed spread had been hiding. `pclk`'s failing count is placement diffusion, 18 endpoints on seed 1 against 132 on seed 6 and 300 or more on seed 2, with the worst path moving between `blit`, `arb`, `glue` and `glue.bist` from seed to seed. `bus_clk` is not diffusion at all: every failing seed fails the same five endpoints, `soc.regs.hold_DFFRE_Q[0..4]`, between -1.96 and -2.49 ns, which is the STALL report's formatter that entry 36 named as the largest closure lever and no cycle since has fixed. `ddr3_arb` is on `pclk` and cannot reach `bus_clk`, but the attribution of the 5.95 MHz drop is not settled either way: abc remapped the whole design on a 40-line change, `soc` falling from 7,328 cells to 6,772 and its `MUX2_LUT5` from 584 to 340, which is TOOL-064's point that a small edit moves the mapping everywhere, and separating remap from edit would need a revert-and-sweep A/B at about forty-five minutes that was not run. Nothing was deployed: no seed closed every clock, the board stayed in 2-wire mode as `ffff:5454` on `/dev/ttyACM0` and was not touched. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its single eligible path, its Status values, its sequential number 80, and that the active log holds 80 of the 100 entries the ring buffer allows.

#### Next Steps:

Fix the STALL report's formatter, which is now the only seed-independent blocker in the design and the one thing every sweep since entry 36 has worked around rather than repaired: register `soc.regs.hold` so the 111-character barrel shift inside the report does not sit in one `bus_clk` cycle, which the census measures as five endpoints at -1.96 to -2.49 ns on every failing seed and bl16 measured as forty-eight endpoints at -2.66 ns on seed 4. That is a change in `ae350_sys.sv`, not in the DDR3 path, so it needs the simulation gate and `tools/sim_ae350_ddr3.sh`'s stub bench that already checks the report appears only after a stall, and it should be swept on its own so its effect on `bus_clk` is not mixed with a netlist move elsewhere. Do not expect it to close `pclk`, whose failures are placement diffusion across `blit`, `arb`, `glue` and `glue.bist`, worst now `blit.d_valid` at -1.89 ns; if `bus_clk` does close on most seeds after the formatter, the remaining question becomes whether `pclk` can be reached at all with the blitter on it, which is entry 74's option of giving the engine its own domain and entry 77's answer that a separate domain measured worse. Judge any sweep against entry 78's about-3-MHz threshold and against the failing-endpoint census rather than against a best seed, and prefer the census, since it separates a path from diffusion and nextpnr's per-clock-pair report cannot. The blitter still has no caller, so wiring `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN` into `SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement`, with the D-cache flush ordered before the blit, remains what turns 174.6 Mpx/s into frame time; it is independent of closure and could be done on the last image that closed. Audio remains deferred at the operator's direction. `build/ae350/bl10`, `bl13` through `bl17` and `bl16sta` are uncommitted and can be deleted.

#### Files Modified:

- fpga/ae350_ddr3/ddr3_arb.v

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---
## 81 COMMIT Unreleased 2026-12-02T23:20:00-07:00

#### Coming From:

Unreleased 240b485

#### Purpose:

Fix the boot ROM's NOBOOT and STALL report, which entry 80's census showed to be the one seed-independent blocker in the design, by taking its character select out of the UART's holding register and giving the report a bench it has never had.

#### Outcome:

`bus_clk` now passes on every seed for the first time since the blitter was added, and the report is testable for the first time at all. The character of the 111-character report was a function inside `ae350_sys.sv` that selected one byte from the 109-character text and computed eight hex fields, and it drove `exts_uart`'s holding register directly, so the path carried both the 109-way mux and the route from the report's logic across the die into the UART. It is now `fpga/ae350_ddr3/report_char.sv`, a module whose output is registered in `ae350_sys.sv` by a one-deep stage: the character is computed into `fb_char` and held until the UART takes it, its index advancing only on that take, and a load happens only into an empty stage, which leaves one idle bus clock between characters so that the load never has to read an index the FSM is about to advance. At 111 characters that is 222 bus clocks against a UART that needs 9,600 to send them, so the bubble is invisible, and the character stream is otherwise identical to the combinational version because the FSM's handshake and its snapshot at index 0 are unchanged. The second half of the change is what makes the first half checkable: `ae350_sys.sv` instantiates the AE350's hard macro and no simulation in this project can elaborate it, which is why the report had never been tested and why the census was the only instrument that ever saw it. `fpga/ae350_ddr3/tb_report_char.v` checks all 111 characters of a boot line and of a STALL line against the report text built independently in the bench -- a literal skeleton plus direct nibble extraction, not the barrel shift the module uses -- and then checks the eight hex fields again on values whose digits all differ so a field printed backwards or off by one character cannot pass; two planted faults, the first field's start moved by one and the shift order reversed, fail it at 23 and 175 wrong, so the bench is not vacuous. `tools/sim_ae350_ddr3.sh` gained the case, 22 cases in all with every mutant still failing, and `tools/ae350_ddr3_sweep.sh` reads `report_char.sv` beside `ae350_sys.sv`. The sweep `build/ae350/bl18`, seeds 1 to 8, gives `bus_clk` at 80.55, 75.36, 77.58, 82.25, 84.74, 77.61, 84.15 and 79.23 MHz -- passing on all eight, minimum 75.36 against 75.01, mean 80.18 -- against bl17's seven failures of eight and mean 73.30 and bl16's one failure and mean 79.25, so the regression entry 80 recorded is not merely undone but the clock is the best measured across the three netlists, and no seed now fails it. `pclk` came out at 89.86, 92.32, 90.56, 92.17, 95.79, 97.87, 93.31 and 96.31, mean 93.52 against bl17's 91.94 and bl16's 92.11, best 97.87 against 97.17, which is a gain of 1.4 to 1.6 MHz on the mean and still inside entry 78's about-3-MHz placement threshold, so it is not claimed; no seed closes `pclk` and no image was built or loaded. The census confirms the path moved rather than vanished: the worst `bus_clk` endpoint is no longer `soc.regs.hold` inside the UART but `soc.fb_char`, the new register, at -2.57 ns on seed 6, which is the census's documented pessimism against nextpnr's pass at 77.61 MHz rather than a second fault in the same place. `pclk`'s failures remain placement diffusion, spread over `arb`, `blit`, `core.check`, `glue` and `core` with the worst between -1.37 and -1.67 ns and a different block leading on different seeds. Nothing was committed to the board: it stayed in 2-wire mode as `ffff:5454` on `/dev/ttyACM0` and was not touched. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its five eligible paths, its Status values, its sequential number 81, and that the active log holds 81 of the 100 entries the ring buffer allows.

#### Next Steps:

`pclk` is now the only failing clock and it is diffusion rather than one path, so the next cycle should decide what to do about that rather than fix another endpoint: the census on three seeds shows `arb` leading twice and `blit`, `core.check` and `glue` leading elsewhere, all within 0.3 ns of one another, which is what a design with a dozen paths near the limit looks like and is why eight sweeps have each moved the worst path without closing. Two of entry 74's options are still open and neither has been tried since: giving the blitter its own clock domain, which entry 77 measured as worse when attempted and which `report_char.sv`'s extraction does not affect, and taking the engine off `ddr3_arb` altogether so it holds its own slice of `ctrl_glue`'s time, which is the option no cycle has attempted. A third, cheaper, is to accept `pclk` at whatever a seed gives and stop treating 100 MHz as the gate, since the DDR3 side trained and ran at 97 MHz on previous images and `mclk`, `bus_clk`, `pix_clk` and `core.rx.clk` all pass; that is a decision for the operator, not an engineering result. Whatever is chosen, judge it by the census and by whether `bus_clk` stays clean, since that clock is now the design's most fragile and the report's fix is the only thing holding it. The blitter still has no caller, so wiring `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN` into `SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement`, with the D-cache flush ordered before the blit, remains what turns 174.6 Mpx/s into frame time, and it needs no closure at all if it is done on an image that already closed. Audio remains deferred at the operator's direction. `build/ae350/bl10`, `bl13` through `bl18` and `bl16sta` are uncommitted and can be deleted.

#### Files Modified:

- fpga/ae350_ddr3/report_char.sv
- fpga/ae350_ddr3/tb_report_char.v
- fpga/ae350_ddr3/ae350_sys.sv
- tools/ae350_ddr3_sweep.sh
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---
## 82 COMMIT Unreleased 2026-12-03T00:52:00-07:00

#### Coming From:

Unreleased cef5aa6

#### Purpose:

Break the combinational loop that entry 81's census showed between `ddr3_arb`'s grant and `blit_stream`'s request registers, by capturing the blitter's payload in the arbiter instead of trusting it to hold still.

#### Outcome:

The loop is broken and the design did not get faster, and the measurement says where the remaining time actually is. `fpga/ae350_ddr3/ddr3_arb.v` now registers the blitter's `b_we`, `b_addr`, `b_wdata` and `b_wmask` beside the `b_valid_q` it already kept, capturing them whenever the held request is not being granted, and drives `x_we`, `x_addr`, `x_wdata` and `x_wmask` from those flops rather than from the blitter's ports. Entry 74 had measured this as 314 flops for nothing, on the reasoning that the blitter holds its request until it sees `b_ready`; what that reasoning missed is that `b_ready` is combinationally upstream of the blitter's own payload registers, because `blit_stream` loads them on `!d_valid || d_ready`, so the arbiter's capture flop and the blitter's request registers sat in one combinational cycle through two modules. The capture is exact rather than approximate: `b_valid_q` rises a clock after `b_valid` and the blitter holds the request until it is taken, so what is captured is the request that will be, and the capture is deliberately skipped in the clock a request is granted because the blitter may already be loading the next one there. Behaviour is unchanged and the throughput is untouched: `tb_blit_arb` still reports 174.6 Mpx/s over exactly 527,690 clocks with 0 bad words and `b_err`, `c_err` and `v_err` all clear, `tb_blit_stream` passes all eight workloads with 0 bad, and both gates pass, `tools/sim_ddr3_ctrl.sh` 12 PASS with the hand-over mutant still failing and `tools/sim_ae350_ddr3.sh` 22 PASS with every mutant failing, `MUT_TAG` and `MUT_LOAD` among them. `tools/ddr3_boundary_check.py` reports 469 `DFFN` and 18 `DFFNS` on the CLKDIV with no LUT on a clock, and the netlist grew by 290 flops to 19,280 `DFFRE` and 90,407 cells, which is the 314 the earlier cycle had declined. The sweep `build/ae350/bl19`, seeds 1 to 8, closed no seed and gave `pclk` at 91.07, 96.10, 94.53, 94.89, 90.66, 97.93, 88.11 and 89.45 MHz, mean 92.84 and standard deviation 3.27, against bl18's mean 93.52 and standard deviation 2.68 and bl16's 92.11 and bl17's 91.94, so the mean fell 0.7 MHz and the three netlists are indistinguishable; `bus_clk` passed on all eight at 77.83 to 82.86 MHz, holding the improvement entry 81 made, and `pix_clk`, `core.rx.clk` and `mclk` passed everywhere. What the change did buy is visible in the path itself. On seed 6 the worst `pclk` endpoint before was `arb.b_addr_DFFRE_Q_12.D` at 11.3 ns, running `v_slot` through `arb.dbg[24]` into `blit.d_we`, an ALU carry chain and back across the same band to the arbiter's address register, with 6.3 ns of its time in route. It is now `blit.d_valid_DFFRE_Q.D` at 11.86 ns, running `v_slot` through `arb.x_blt` and `arb.b_valid_q` into `blit.d_we` and a shorter ALU chain, so about 1.5 ns of cross-module route and three ALU levels came out and the path re-formed one hop earlier, on the blitter's own offer enable. The names in what remains, `blit.fq_r_DFFRE_Q_CE_LUT3_F_I1_LUT2_I0_F_ALU_COUT_2`, are the FIFO occupancy arithmetic of entry 76's in-flight bound, which is entirely inside `blit_stream` and cannot be reached from the arbiter's side; that is now the next lever and it is the last one on this loop. Nothing was deployed: no seed closed every clock, the board stayed in 2-wire mode as `ffff:5454` on `/dev/ttyACM0` and was not touched. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its single eligible path, its Status values, its sequential number 82, and that the active log holds 82 of the 100 entries the ring buffer allows.

#### Next Steps:

Two things in that order, and the first is not code. Run a much wider seed sample before touching the RTL again, because the best seed has now read 97.87 and 97.93 MHz on two consecutive netlists and the question of whether the tail reaches 100 with the blitter as it stands is an empirical one that thirty-two placements answer and a ninth eight-seed sweep does not; if a seed closes, the blitter becomes deployable for the first time and everything after it is easier. If no seed closes, the lever the census now names is `blit_stream`'s own occupancy arithmetic, `pipe = inflight + fq_occ`, `pipe_n`, the `room` compare and the `pop`/`have` terms that all reach the offer registers' clock enables: the fix is to keep the pipe total in a register updated by the same increments and decrements that move `inflight` and `fq_occ`, so the compare reads a flop rather than an adder chain, which is the same shape as the `inflight` change entry 76 already made once and the `lfsr_nx` change of entry 29. Gate it on `tb_blit_arb`'s 174.6 Mpx/s and exact 527,690 clock count, since the bound is what sizes the return queue and DDR3-006's family of faults is what a miscounted in-flight bound produces, and on `tb_blit_stream`'s eight workloads with 0 bad. Do not revert this cycle's payload capture while doing that: it removed the cross-module loop and the blitter's `d_valid` path is now fed by a local flop, which is worth keeping even at zero measured gain. Registering the AE350's `soc.fb_char` path, the residual `bus_clk` endpoint at -2.57 ns on the census, is worth one more small cycle if `bus_clk` ever starts failing again, but it passes on every seed today and is not on the critical path. The blitter still has no caller, so wiring `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN` into `SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement`, with the D-cache flush ordered before the blit, remains what turns 174.6 Mpx/s into frame time, and it needs an image that carries the blitter, which no closing image yet does. Audio remains deferred at the operator's direction. `build/ae350/bl10`, `bl13` through `bl19`, `bl16sta`, `bl16r` and `sweep16a`/`sweep16b` are uncommitted and can be deleted.

#### Files Modified:

- fpga/ae350_ddr3/ddr3_arb.v

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---
## 83 COMMIT Unreleased 2026-12-03T03:05:00-07:00

#### Coming From:

Unreleased f21883e

#### Purpose:

Sweep widely enough to find whether any placement closes every clock with the blitter in the design, and put the first such image on the board.

#### Outcome:

A seed closed and the image is on the board drawing correctly, which is the first time any image carrying the blitter has run. The question was settled empirically rather than by another optimisation: thirty-two placements were built in two batches of sixteen from the committed netlist of entry 82, and exactly one of them, seed 31 of `build/ae350/sweep16b`, meets every clock -- `pclk` 100.35 MHz against 100.00, `bus_clk` 78.05 against 75.01, `pix_clk` 88.83 against 74.25, `core.rx.clk` 59.83 against 50.00 and `mclk` 454.13 against 400.00. Over the thirty-two seeds `pclk` has a mean of 94.49, a median of 94.88, a minimum of 88.11, a maximum of 100.79 and a standard deviation of 3.54, with four more seeds inside 2 MHz of closing (`99.92`, `99.38`, `98.24`, `98.08`), so the rate is one in thirty-two and the distribution has a usable tail rather than a hard ceiling; that is consistent with TOOL-072's historical one-in-seventeen for this design before the blitter. The image checked clean on everything the flow can check without the board: `tools/ae350_clock_check.py` exit 0 with `bus_clk` on GB10 at all four AE350 taps and no unmeasured pixel-clock bridge, `tools/ddr3_image_check.py --vendor` reporting all 306 DDR3 tables equal with IOB 102 of 102, IOLOGIC 199 of 199, DQS 4 of 4 and DDRDLL 1 of 1, and `tools/ddr3_boundary_check.py` reporting 469 `DFFN` and 18 `DFFNS` on the CLKDIV with no LUT on a clock. The image is `build/ae350/sweep16b/s31/ctrl.fs`, SHA-256 `9e58889a117bb653596834c844940c12a4a63b3f1195556fc64c18f7983f6c76`, 38,020,408 bytes, and `ctrl.bin` `1d63f5769815f0ed0b0ac3c8059a819d00ca2ab4654305cbef8fa52159696dfd`, 4,748,982 bytes; it was put on the card with `tools/tang_console.py put` as `/root/cores/console138k/tinyvcmi-bl19s31.bin` in 3.6 s and brought up with `tools/tang_vcmi_up.sh tinyvcmi-bl19s31.bin`. The board reported `training: done, error 0, lanes locked 1111, 422 trials; write alignment d 1 b 2; rotations [0, 0, 0, 0]`, then ran the memory test to 25 passes with `lane errors [0, 0, 0, 0]` before the hand-over, and handed the controller and the UART to the AE350 with UART1 moved to 5 Mbaud. `firmware/apps/video_test` then ran over `tools/tang_ae350run.py` to completion: 3,601 frames and 3,601 flips in 60 s with `LATE 0` at every one-second report, `TinyVCMI VIDEO OK` and `TinyVCMI EXIT 0`, and the operator reported the picture perfect by eye. So the blitter's presence costs nothing the design cannot absorb at one placement in thirty-two, the DDR3 path is unaffected by it, and the video path is unaffected by it, which is what this image existed to establish; what it does not do is exercise the blitter, since nothing in firmware writes `TV_BLIT_DST`, `TV_BLIT_SRC` or `TV_BLIT_LEN` yet, so the engine is present in silicon and idle. Two things were left deliberately undone. The working tree carries an uncommitted change to `blit_stream.v` that registers the FIFO occupancy total (`pipe_q`) so the `room` compare reads a flop rather than an adder chain; it is gated already -- a simulation invariant asserting `pipe_q == inflight + fq_occ` every busy cycle never fires, `tb_blit_stream` passes all eight workloads across the THROTTLE 1, 2, 3 and 5 by LAT_INIT 0 and 12 matrix, and `tb_blit_arb` still reports 174.6 Mpx/s over exactly 527,690 clocks with 0 bad -- but it has not been swept, so it belongs to its own cycle and is not part of this image. And the card's default `/root/cores/console138k/tinyvcmi.bin` is untouched: it remains the 2 Mbaud image that entries 58 and 64 left, while `tinyvcmi5.bin` and this cycle's `tinyvcmi-bl19s31.bin` sit beside it, so making the blitter image the default is the operator's call and was not taken here. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its Status values, its sequential number 83, and that the active log holds 83 of the 100 entries the ring buffer allows.

#### Next Steps:

Sweep the occupancy register as its own cycle, because the deployed image closes at one seed in thirty-two and that rate is the difference between a testbed and a lottery: build `blit_stream.v`'s `pipe_q` change at sixteen seeds and judge it against entry 78's about-3-MHz threshold and against the count of seeds that close, not against the best seed, since the whole point is to move the rate rather than one placement's peak. Then the engine needs a caller, which is the only thing standing between 174.6 Mpx/s and frame time: wire `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN` into `firmware/sdl/SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement`, with the D-cache written back before the blit reads and the destination invalidated before the A25 reads it, since the blitter knows nothing of the A25's cache; and do it against this image or another that carries the blitter, which no earlier image does. Expect that change to be measurable on the board with `tools/profile_hotspots.py` against entry 80's recorded drawing cost, and remember the blitter's fill and colour-key are untested outside simulation. `soc.fb_char` remains the residual `bus_clk` endpoint at -2.57 ns on the census and passes on every seed today, so it is worth a small cycle only if `bus_clk` starts failing again. Audio remains deferred at the operator's direction. `build/ae350/bl10`, `bl13` through `bl19`, `bl16sta`, `bl16r`, `sweep16a` and `sweep16b` are uncommitted and can be deleted, except that `sweep16b/s31` is this image and `sweep16b`'s netlist is what the card's `tinyvcmi-bl19s31.bin` was built from.

#### Files Modified:

None.

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 84 COMMIT Unreleased 2026-12-03T03:14:00-07:00

#### Coming From:

Unreleased 83f7f07

#### Purpose:

Replace `blit_stream`'s combinational FIFO occupancy sum with a register, so that the bound which gates every offer register's clock enable reads a flop instead of an adder chain, and record it gated but unswept at the operator's direction.

#### Outcome:

The change is implemented and every gate passes, but it has not been swept, so it carries no measurement and is deliberately not part of the image entry 83 deployed. `fpga/ae350_ddr3/blit_stream.v` computed `pipe = inflight + fq_occ`, then `pipe_n = pipe + this cycle's read`, then compared the result against `DEPTH` for `room`, and that chain reached the clock enables of `d_addr`, `d_we`, `d_valid` and the FIFO pointers. Entry 82's census named it as what remained on the critical path once the cross-module loop was removed -- the worst `pclk` endpoint on seed 6 was `blit.d_valid.D` at 11.86 ns, and the nodes in it were `fq_r_DFFRE_Q_CE_LUT3_F_I1_LUT2_I0_F_ALU_COUT_2`, about 4 ns of carry chain with the comparison after it. `pipe_q` now holds `inflight + fq_occ` and moves by the same increments that already move those two counters, one step per cycle: a cycle's request is either a read, so nothing is popped, or a write, so nothing is taken as a read and `pop` needs the write to be taken, so the two movers cannot act together and the update is never a net of two. `room` is `(pipe_q + read_taken) < DEPTH`, which keeps -- and still enforces -- the rule the older comment records, that the read offered in the current clock counts, whose absence once put five reads in flight against a bound of four and overflowed the return queue. The equivalence is proved rather than argued: a simulation-only invariant asserts `pipe_q == inflight + fq_occ` on every clock while `busy`, and it has never fired, which matters because a miscounted in-flight bound is DDR3-006's family of faults and a bench checking pixels alone would see it as a rare wrong word rather than as a broken invariant. Verification, all on the committed tree: `tb_blit_stream` passes all eight workloads with 0 bad, and separately passes 64 runs with 0 bad across THROTTLE 1, 2, 3 and 5 by LAT_INIT 0 and 12, which is the port-refused matrix; `tb_blit_arb` reports 174.6 Mpx/s over exactly 527,690 clocks with 0 bad and `b_err`, `c_err` and `v_err` clear, byte-identical in cycle count to the design without this change, so throughput is untouched; `tools/sim_ddr3_ctrl.sh` reports 12 PASS and 0 FAIL; and `tools/sim_ae350_ddr3.sh` reports 22 cases with every one at its expected verdict, the bases and the skew case passing and all eighteen mutants failing. What is missing is the seed sweep that would say whether this moves the closure rate, and that is the whole point of the change: entry 83 measured one closing seed in thirty-two, and an interval estimate over sixteen further seeds would either show the rate improving or show it flat inside entry 78's about-3-MHz band, and only the sweep answers that. Nothing was deployed and nothing was built into an image; the board was left on the desktop and untouched by this cycle. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its single eligible path, its Status values, its sequential number 84, and that the active log holds 84 of the 100 entries the ring buffer allows.

#### Next Steps:

Sweep this at sixteen seeds as the next cycle's first act, judging it by the count of seeds that close every clock rather than by the best seed, since closing one in thirty-two is what makes the blitter awkward to work with and moving one placement's peak by two megahertz would not: build it into a netlist, run it beside a repeat of entry 83's thirty-two seeds or a fresh sixteen, and compare the closure count and the `pclk` mean against the 94.49 mean and one-in-thirty-two rate recorded there, with entry 78's about-3-MHz threshold as the test of whether a mean shift is real. If it helps, keep it; if the mean is flat, the remaining lever inside the blitter is the depth of what `room` guards rather than its arithmetic, and the honest alternative is to accept a one-in-thirty-two placement and spend the time on the caller instead. Either way the caller is the next real milestone and is independent of this: `firmware/sdl/SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement` still do the copy with `SDL_memcpy` on the A25, and wiring `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN` into them -- with the D-cache written back before the blit reads the source and the destination invalidated before the A25 reads it, since the engine knows nothing of the cache -- is what turns 174.6 Mpx/s into frame time. Do that against an image that carries the blitter, which the card's `tinyvcmi.bin` now is. Audio remains deferred at the operator's direction. `build/ae350/bl10`, `bl13` through `bl19`, `bl16sta`, `bl16r`, `sweep16a` and `sweep16b` are uncommitted and can be deleted except that `sweep16b/s31` is the deployed image.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v

#### Status:

- Build: FAIL
- Deployment: NOT RUN
- User Test: NOT RUN

---
## 85 COMMIT Unreleased 2026-12-03T03:20:00-07:00

#### Coming From:

Unreleased f8b61f8

#### Purpose:

Make the one image that closes every clock the card's default, clear the experiment images it replaces, and hand the project to the next agent with its state in one place.

#### Outcome:

The card's `/root/cores/console138k/tinyvcmi.bin` is now seed 31 of `build/ae350/sweep16b`, the first image carrying the blitter that closes every clock, and it is the only TinyVCMI image left on the card. The swap was made on the card rather than by re-uploading: the previous default -- `build/ae350/n1/s6`, 4,780,726 bytes, entry 64's line-buffer build as entry 68 records -- was removed with `rm`, `tinyvcmi-bl19s31.bin` was renamed into its place with `mv`, and the result reads 4,748,982 bytes, which is seed 31's `ctrl.bin` size exactly; the bytes themselves were verified when the file was put, `tools/tang_console.py put` printing `1d63f5769815f0ed0b0ac3c8059a819d00ca2ab4654305cbef8fa52159696dfd` against the build's own hash, and a rename does not change them. Nine further experiment images were deleted from the card, `tinyvcmi10.bin`, `tinyvcmi-2mb-prev.bin`, `tinyvcmi5.bin`, `tinyvcmi-bl9s5.bin`, `tinyvcmi-bl10s2.bin`, `tinyvcmi-negff.bin`, `tinyvcmi-drain-s9.bin`, `tinyvcmi-drain-s13.bin` and `tinyvcmi-drain-s16.bin`, so nothing on the card now predates this image except the desktop cores. Those were left alone deliberately: `tinytang.bin`, `tinynes.bin`, `tinygbc.bin`, `tinygba.bin`, `tinysnes.bin`, `tiny89.bin` and the three `tinyphosphor` images are other projects' cores and `tinytang.bin` is the desktop PROT-002 requires for restoring the board, so nothing named `tinytang` was touched. The nineteen `tinyexult*.bin` images were also left, because they belong to a different repository whose own records name them and deleting them would destroy state this project cannot account for; they are reported here rather than removed, and the operator can clear them when working in that repository. The board was rebooted by the operator before this cycle and came up on its desktop, answering core ID `0x54` to `aa 00 01 01`, which is the restore state PROT-002 asks for, so it was left there and not re-loaded; the previous session's image and its bring-up are recorded in entry 83. The tree is clean apart from `.codewhale/`, which is untracked and not this project's. The working state the next agent inherits: `blit_stream.v`'s occupancy register from entry 84 is committed and gated but unswept; `tinyvcmi.bin` is a blitter image; and the blitter still has no caller, so its 174.6 Mpx/s buys no frame time. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled entry was altered, and validated this entry's six sections and their canonical order, its one-sentence Purpose, prose in Outcome and Next Steps, its Status values, its sequential number 85, and that the active log holds 85 of the 100 entries the ring buffer allows.

#### Next Steps:

Start with the sweep entry 84 asks for, since it is cheap and it decides whether the blitter is something this project can work with or a one-in-thirty-two lottery: build the occupancy register at sixteen seeds and compare the closure count and the `pclk` mean against entry 83's one in thirty-two and 94.49 MHz, using entry 78's about-3-MHz band to judge the mean. Then give the engine a caller, which is the milestone that matters: `firmware/sdl/SDL_tinyvcmivideo.c`'s `copy_rect` and `copy_complement` currently `SDL_memcpy` on the A25, and wiring `TV_BLIT_DST`, `TV_BLIT_SRC` and `TV_BLIT_LEN` into them, with the D-cache written back before the blit reads and the destination invalidated before the A25 reads it, is what turns the measured throughput into frame time; measure it with `tools/profile_hotspots.py` against entry 80's recorded drawing cost, and note that the engine's fill and colour-key paths have never run outside simulation. A seed for that work must carry the blitter, which the card's `tinyvcmi.bin` now does, and if a later netlist will not close, `tools/tang_vcmi_up.sh` brings up any named image from the card. Two smaller items stay open: `soc.fb_char` is the residual `bus_clk` endpoint at -2.57 ns on the census and passes on every seed measured, so it wants a small cycle only if `bus_clk` fails again, and the nineteen `tinyexult*.bin` images on the card are for the operator to clear in that repository. Audio remains deferred at the operator's direction. `build/ae350/bl10`, `bl13` through `bl19`, `bl16sta`, `bl16r`, `sweep16a` and `sweep16b` are uncommitted and can be deleted except `sweep16b/s31`, which is the card's `tinyvcmi.bin` and the only copy of the deployed image outside the card.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: PASS
- User Test: N/A

---
## 86 COMMIT Unreleased 2026-12-03T07:12:08-07:00

#### Coming From:

Unreleased 2746c96

#### Purpose:

Give the DDR3 blitter its first caller, so that the page copies `firmware/sdl/SDL_tinyvcmivideo.c` makes on the A25 with `SDL_memcpy` go to the engine entries 70 to 73 built, and measure on the board what that is worth.

#### Outcome:

The engine now draws the driver's page copies and is 2.5 times faster than the A25 at the shape that reaches it, on a firmware-only change that ran on the card's existing seed-31 image. Nothing in `firmware` had ever written `TV_BLIT_*`, so the register protocol was untested and a gate came first: `firmware/apps/blit_test` is that caller, and on the board it copied a whole 1280x720 page with 0 bad words of 115,200, a count of exactly 921,600 pixels, an interior 4,096-word span with nothing disturbed before or after it, the driver's 64-word minimum, and a +4 byte address the fabric must round down, in 18.5 to 23.8 ms against `memcpy`'s 135.5 to 145.7 ms, 7.2 to 7.3 times. It also ran the copy with the raster on, which no earlier measurement had and which entry 72 could only model: 20.4 ms, 0 bad, so the board's engine is about 45 Mpx/s beside a live scanout rather than the bench's 174.6, and entry 72's figure was a model's. The driver then calls it where the copy is one contiguous span in both pages, which is a full-width rectangle or the two spans a complement leaves above and below one, and keeps `SDL_memcpy` for anything short, unaligned or under 2 KiB, since waking the engine for a few lines costs more than it saves. The cache order is what makes it exact: the present writes the D-cache back and invalidates it before its first copy and leaves it empty until the copies are done, so a dirty source line cannot be left for the engine to read and a valid destination line cannot be written back over its work. Measured with `firmware/apps/sdl_test`, comparing two SDL libraries built from the same tree, one with the driver at `HEAD` and one with this change: the test's existing passes repaint the whole window and the driver skips their copy, and its update pass moves a 128-pixel box below the 2 KiB floor, so neither had ever asked the engine for anything and a first A/B showed both at 9548 and 9530 us a frame, identical; the cycle added a band pass, a full-width 180-row band at a fixed place whose colour alternates, which is a partial repaint of the shape VCMI makes. With the engine that pass cost 21.9 ms a frame against the baseline's 54.1 ms, 184 engine calls moved 43,545,600 pixels with none failed, and every sampled pixel of the page the raster was showing was right in all 180 frames and in every other pass of both builds; the renderer, engine and update passes were unchanged at 65.4, 66.6 and 19.6 to 20.0 ms. Two defects the cycle found are in the test rather than in this change, and both were confirmed by running the baseline build on the board: `sdl_test` failed its engine path on any image at all, because it asserted the streaming texture stands at page 0, which was true while the driver was single-buffered in entry 42 and stopped being true when entry 67 made it alternate pages, so the assertion now accepts either page and the pixel check that follows is the real judge; and a moving band left a row of the previous band colour in both builds, which a capture off `/dev/video0` showed as a tear rather than a stale row, so the band was made fixed, which repaints just as partially and does not depend on how the stale-page logic carried two frames of motion. A third fault was this cycle's own: the driver's stall limit was 10 ms against a copy measured at 20 ms, and the first failure disabled the engine for the rest of the run, which is how the band pass reported one failed call and no successful ones; the limit is now 100 ms and a failure is counted in `tv_video_blit_reason` (1 the engine never raised busy, 2 it stayed busy past the limit, 3 it finished short of the count) so a board report names the check instead of hiding it. `firmware/rt/profile.c` prints the driver's calls, pixels and failures beside its frame count. The board was brought up with `tools/tang_vcmi_up.sh` (trained `error 0`, lanes locked 1111, 421 trials, `d 1 b 2`) and every program ran under `tools/tang_ae350run.py`; no bitstream was rebuilt, because the card's `tinyvcmi.bin` already carries the blitter, and no RTL was changed. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, a one-sentence Purpose, prose in Outcome and Next Steps, eligible paths in Files Modified, allowed Status values, and that the log holds 86 of the 100 entries the ring buffer allows.

#### Next Steps:

Run VCMI itself on this driver, which this cycle did not: the 21.9 against 54.1 ms is `sdl_test`'s band workload, and what VCMI's real mix of dirty rectangles gains is unmeasured, since a rectangle narrower than about 256 pixels stays on the A25 and VCMI draws many small blits. Profile it with `tools/profile_hotspots.py` against entry 80's recorded drawing cost and read the `blit=` counters the profiler now prints, so that "the engine is called" and "the frame got faster" are separate observations. The engine's own gap to its bench is worth one cycle on its own: 45 Mpx/s on the board against 174.6 in simulation, at a copy that is 115,200 words and therefore not a start-up effect, which points at the arbiter's behaviour when a blitter reads and writes continuously against scanout rather than at the engine. The first frame after a full repaint still carries a `copy_complement` of two spans, about 2.7 MB, which the engine now moves in about 15 ms but which exists only because the two pages are unaligned at that instant; seeding both pages when the driver hands out the framebuffer would remove it. The `sdl_test` band pass and the moving-band tear it replaced are worth one more cycle if the tear is a display fault rather than a test artifact, since it appeared in both builds and on the operator's capture. The un-swept occupancy register of entry 84 and the closure rate of entry 83 stand where entry 85 left them, and audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/apps/blit_test/Makefile
- firmware/apps/blit_test/main.c
- firmware/apps/sdl_test/main.c
- firmware/include/tinyvcmi.h
- firmware/rt/profile.c
- firmware/sdl/SDL_tinyvcmivideo.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---
## 87 COMMIT Unreleased 2026-12-03T08:41:29-07:00

#### Coming From:

Unreleased 8b666c5

#### Purpose:

Settle why the blitter moves a page at 45 Mpx/s on the board where its bench reported 174.6, and act on what that difference turns out to mean.

#### Outcome:

The bench was wrong and the engine's depth cannot be bought in its present shape, so the tree ends this cycle with the blitter exactly as entry 83 shipped it and two inherited claims corrected. The fault is in `fpga/ae350_ddr3/tb_blit_arb.v`, which models read latency as `reg [5:0] xlat [0:63]` holding `cyc + 44` where `cyc` is an absolute cycle counter: six bits cannot hold that, so the value truncates modulo 64 and the return test fires almost at once, giving the model a read latency of one or two clocks instead of the 44 it prints. With the array widened to 32 bits the bench reports 50.3 Mpx/s at `DEPTH` 4, 98.1 at 8 and 174.6 at 16, where the board measures 45.4, so simulation now agrees with hardware instead of contradicting it by four times. That invalidates two things the log rests on: entry 72's 174.6 Mpx/s, which entries 74, 76, 79, 80, 82 and 85 all quote as the engine's throughput beside scanout, was produced by a model with no read latency and is not a hardware figure; and entries 73 and 74's decision to cut the returned-word FIFO from 32 through 8 to 4, justified by throughput being "identical at 8, 16 and 32, because the port is the bottleneck", was an artifact of that same model, which is why the engine is latency-bound at 45 Mpx/s rather than port-bound. `tb_blit_stream.v` is not affected, its `q_due` being 32 bits, and all eight of its workloads still pass with 0 bad. Acting on the corrected model failed in a way worth recording: `DEPTH` 16 built and swept over sixteen seeds in `build/ae350/bl20` moved `pclk` to a mean of 49.86 MHz, median 50.25, minimum 39.59 and maximum 59.31, against entry 83's mean of 94.49, median 94.88 and maximum 100.79 of which one seed in thirty-two closed -- a loss of 44.6 MHz on the mean with no seed closing and every other clock falling with it, `bus_clk` to 51.26 to 69.36 and `core.rx.clk` to 32.52 to 65.41. The critical path names the cause: it runs from `arb.v_slot` into `blit.fq_d.0.63`, because `fq_d` is a flat register array read as `fq_d[fq_r % FQ]`, so a deep FIFO puts an FQ-way multiplexer and its carry chain directly in front of `d_wdata`; depth 16 is four LUT levels and sixteen registers wide, and it costs more timing than the whole engine did. The depth is therefore 4 again, with the module's comment recording the measurement and the structural fix it implies, and the diff to `blit_stream.v` is comment-only, which the board's state turns on: the card's `tinyvcmi.bin` is still seed 31 of `build/ae350/sweep16b` and still the current image, so nothing was rebuilt or deployed and the operator's instruction to hold the board was met, no program being run on it this cycle. The bench now names `DEPTH` explicitly at 4 so it measures the engine that ships rather than whatever the default becomes, and reports 50.3 Mpx/s with 0 bad words and all three arbiter flags clear. The gates are `tools/sim_ae350_ddr3.sh` 22 PASS and 0 FAIL and `tools/sim_ddr3_ctrl.sh` 12 PASS and 0 FAIL on the committed tree. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, a one-sentence Purpose, prose in Outcome and Next Steps, eligible paths in Files Modified, allowed Status values, and that the log holds 87 of the 100 entries the ring buffer allows.

#### Next Steps:

Give the returned-word FIFO a shape that can be deep, since the depth is what the throughput wants and the shape is the only thing refusing it: a circular buffer written by the write pointer and read out through a registered stage, so a returning word is read out of a flop rather than selected by an FQ-way multiplexer into `d_wdata`, which is the same divide the `inflight` counter and the `ret_owner` register already made on the arbiter side. Take it to `DEPTH` 16 with a sweep of sixteen seeds and judge it against entry 83's mean of 94.49 MHz and its one-in-thirty-two rate rather than against a best seed, since entry 87's message is that a depth change can cost 44 MHz if it is bought in the wrong place. A cheaper intermediate is worth measuring first if the sweep is expensive: `DEPTH` 8 is 98.1 Mpx/s in the corrected model, more than twice what ships, and would cost two LUT levels rather than four. Whatever the depth, the board is the arbiter of this engine from now on and every bench figure for it should be cross-checked against a `firmware/apps/blit_test` run, because the 45.4 against 50.3 agreement is the first time the two have ever matched and it is what exposed the `xlat` truncation; a bench change that moves the simulation number away from the board number is a defect until proved otherwise. VCMI itself remains unrun on the blitter driver of entry 86, because `build/vcmi`, `build/deps` and `build/toolchain` are all absent and running it means rebuilding gcc-posix, Boost, oneTBB, zlib, minizip, the SDL addons and the engine, which is its own cycle. The un-swept occupancy register of entry 84 and the closure rate of entry 85 stand where they were, and audio remains deferred at the operator's direction.

#### Files Modified:

- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/tb_blit_arb.v

#### Status:

- Build: PASS
- Deployment: N/A
- User Test: N/A

---
## 88 COMMIT Unreleased 2026-12-03T11:01:00-07:00

#### Coming From:

Unreleased f437175

#### Purpose:

Find the source of the right-edge shimmer the operator reports on the first two passes of `sdl_test`, which is eight pixels wide and therefore exactly one DDR3 word, and establish whether it is a drawing fault or a video-path one.

#### Outcome:

The frame buffer is correct and the fault appears only while the CPU is busy, which rules out both the blitter and the video path's logic and points at the fetch under contention. The operator's report is a white vertical line on the right edge, present on the renderer and engine passes and absent on the band pass. Measuring a capture showed the line is exactly columns 1272 to 1279, eight pixels, which is one 256-bit word -- word 159, the last of the 160 that make a 1280-pixel line -- so `firmware/apps/sdl_test` gained three checks, none of which existed: `check_top_rows` reads rows 0 to 9 across all eight bars, because `check_shown` samples y=16 and below and had never looked at them; `check_right_edge` reads the last word of every line in the black region against black; and the edge probe draws the last word in alternating colours by line parity, white on even lines and red on odd, on an otherwise black screen, so a stale or wrong word cannot be hidden by capture compression. All three pass on the A25 side: rows 0 to 9 return 0 wrong in both passes, the right-edge word returns 0 wrong in both, and the buffer read back through `TV_VID_BASE` alternates `ffffff` and `ff0000` exactly as written. A capture of that probe, held with the CPU idle, shows the alternation rendered correctly on the board -- white `(255, 246, 240)` on even rows, red `(226, 0, 7)` on odd, eight columns wide -- so the video path fetches and displays the last word right when nothing else is running, and the cycle's first hypothesis, that a late fetch of word 159 is shown because `late` is sampled only at line start, is disproved for the idle case. The probe was then changed to draw half its frames with the CPU storing eight full-height fills over the rest of the screen, repainting only the edge column afterwards, which is the traffic the renderer and engine passes have; with that added, 57 of 57 captured busy frames show the last word white on every row, both the even rows that should be white and the odd ones that should be red, while the buffer itself alternates correctly. So the last word is wrong on the board only when the A25 is writing heavily, and it is wrong in a fixed way rather than flickering -- held white rather than alternating -- which is what a fetch that has not landed looks like when the line buffer still holds the line before. That is consistent with why the band pass looks clean: below the band the screen is a uniform colour, so a carried-over word is the same colour as the correct one and the fault cannot be seen. What is not established is the mechanism inside `video_ddr3.v`: whether the fetch of a line is starved by the CPU's writes long enough for the raster to pass word 159, or whether the last word is lost in the fetch itself under that traffic, and the next cycle should instrument `words_in` against `cy` and `cx` in simulation and on the board rather than infer it. Every other board gate still passes on this image: `firmware/apps/blit_test` reports TinyVCMI BLIT OK with its full page, interior span, 64-word minimum, `+4` alignment and raster-on cases all 0 bad, and `sdl_test`'s own four passes remain pixel-exact in the frame buffer. Nothing in `firmware/sdl` or the RTL changed this cycle, so no bitstream was rebuilt and the card's seed 31 image is untouched. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, a one-sentence Purpose, prose in Outcome and Next Steps, eligible paths in Files Modified, allowed Status values, and that the log holds 88 of the 100 entries the ring buffer allows.

#### Next Steps:

Instrument the fetch rather than infer it, which is the one thing this cycle could not do without a rebuild: add a simulation-only counter to `fpga/ae350_ddr3/video_ddr3.v` that records, per line, the value of `words_in` when the raster reaches column 1272, and drive `tb_video.v` with CPU traffic heavy enough to starve the fetcher, so the question of whether the word is late or lost is answered in simulation before a board cycle is spent on it. If it is late, the fix is to fetch line `ny` a line earlier than `ny` is fetched now, since the fetch is already one line ahead and the margin is evidently thin under a busy CPU; if the word is lost rather than late, the fault is in the fetch's length or the FIFO's handling of the last word and belongs in that block. Either way the probe that found this is worth keeping: the alternating last word on a black screen is the cheapest instrument this project has for a single-word fault, and `check_top_rows` and `check_right_edge` should stay in `sdl_test` for the same reason, since between them they cover the one region of the frame that `check_shown` never sampled. The blitter's own open item is unchanged and independent: `DEPTH` cannot be raised past 4 in `fq_d`'s present shape, which wants a circular buffer with a registered output stage, and VCMI itself still has not run on the entry-86 driver because `build/vcmi`, `build/deps` and `build/toolchain` are all absent. Audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/apps/sdl_test/main.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---
## 89 COMMIT Unreleased 2026-12-03T13:51:07-07:00

#### Coming From:

Unreleased 8f029e7

#### Purpose:

Test entry 88's inference that the right-edge shimmer is caused by CPU contention starving the video fetch, by driving `fpga/ae350_ddr3/tb_video.v` harder than it has ever been driven.

#### Outcome:

CPU traffic is not the trigger and the bench cannot see the defect at all, which is a more useful result than the hypothesis was; the tree is unchanged this cycle and no source file was modified. `tb_video.v`'s CPU client was made to issue requests back to back instead of pausing up to seven clocks between them, which took the run from a few thousand to 1,701,155 writes and 1,698,894 reads beside 597,280 video reads, and the bench passed: every one of 4,608,000 pixels correct, `LATE 1` before frame 1 and 1 after, so no line was late under ten times the traffic entry 88 assumed. What the bench does not model was then read from the source: `ahb_ddr3.v` is named in the `iverilog` command of `tools/sim_ae350_ddr3.sh` but is never instantiated by the bench, which drives `ddr3_arb` directly, and its stand-in controller answers a read in 4 to 35 clocks with `x_ready` high three clocks in four. The real path is `ahb_ddr3`'s prefetch into `ddr3_ctl`, which entry 35 measured at 180 cycles a stored line and 175 a read line, and which stalls far longer than the model when the CPU is writing. That gap is why the video gate has passed on every run while the board shows a defect, and it is the same class of fault as entry 87's: a bench measuring a gentler world than the hardware. A slow-port variant of the model was built to imitate the board's timing and did fail once, on whole lines and from column 0, which is not the board's shape -- the board's failures are the last word alone, columns 1272 to 1279, held rather than flickering. Trying to reproduce that failure again by rebuilding the variant with the parameters written down produced a pass instead, so the reproduction was never pinned and this entry does not claim one. The `VID_SLOW_PORT` knob added while chasing it was reverted rather than committed, because a diagnostic that does not reproduce the defect it was built for would mislead the next agent; `tb_video.v` is byte for byte as entry 88 left it. What stands from the cycle is the negative result and the measurement of the bench's blind spot: the default model passes at ten times the traffic, `ahb_ddr3` is not in the loop, and the controller's latency is 4 to 35 clocks against the board's roughly 180 cycles a line. Two long simulations were run before this was noticed -- a fifteen-minute repeat of a run whose parameters had already been lost, and a third run of a comments-only edit -- and both were stopped when the operator asked why, which was the right question to ask. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and that no settled log entry was altered, and checked this entry's six sections and their canonical order, a one-sentence Purpose, prose in Outcome and Next Steps, `None.` in Files Modified, allowed Status values, and that the log holds 89 of the 100 entries the ring buffer allows.

#### Next Steps:

Put `ahb_ddr3` in the loop before touching anything else, because every video conclusion this project has rests on a bench that omits it: instantiate `ahb_ddr3` in `tb_video.v` against the same model port, or better, build the bench around `tb_ahb_ddr3.v`'s already-tested path, and confirm that the default video bench still passes with the real prefetch and the real ordering in place. Only then is a stall model worth adding, and it should be driven from measured numbers -- entry 35's 180 cycles a stored line and 175 a read line, and `ddr3_test`'s 437.3-cycle dependent miss -- rather than from a stall rate guessed until something failed, which is what produced this cycle's unpinned result. The board's symptom itself remains where entry 88 left it and is not explained by contention alone: the last word is held at its previous line's value rather than flickering, so the fetch is completing and writing a wrong word, and the candidates are the arbiter's tag attribution under load (DDR3-006's family) and the fetch's handling of the final word of a request. A cheap board-side discriminator exists and needs no rebuild: the probe of entry 88 can alternate the last word on even lines only, leaving odd lines solid, and the pattern that appears on the held rows then says whether the word comes from the neighbouring line or from nowhere. Judgement on the cycle: two simulations were wasted on a hypothesis that a single grep would have refuted, since `ahb_ddr3`'s absence from the bench is visible in one command. Audio remains deferred at the operator's direction.

#### Files Modified:

None.

#### Status:

- Build: N/A
- Deployment: N/A
- User Test: N/A

---

## 90 COMMIT Unreleased 2026-12-03T18:45:00-07:00

#### Coming From:

Unreleased b553c30

#### Purpose:

Replace the one-dimensional blitter with a two-dimensional rectangle engine whose returned-word queue can be deep without costing pclk, close its timing, and prove it on the board with a gate before any driver depends on it.

#### Outcome:

The engine works on the board and the picture is accepted, but it copies more slowly than the engine it replaces, which this entry records rather than hides. `fpga/ae350_ddr3/blit_stream.v` is now a rectangle engine: a descriptor of destination and source pixel addresses, separate destination and source strides, width and height, with copy, fill and key operations, row-edge byte masks, and a `DEPTH` 8 returned-word queue held in RAM and read out through a registered head, which is the shape entry 87 asked for. The bus side in `fpga/ae350_ddr3/exts_video.sv` reports ID `TVV3` (0x54565633), adds SIZE at 0x24 and STRIDE at 0x3c, refuses a zero size, mismatched source and destination word offsets or stride offsets, and a start while busy with STATUS bit 2, and hands the descriptor from bus_clk to pclk by a request and acknowledge toggle pair instead of a start pulse, so the crossing no longer depends on the two clocks' ratio; `top.v` is generated from `tools/ddr3_write.py` and `--check` matches. `tb_blit_stream.v` was rewritten as a random-rectangle bench at read latencies of 4 and 44 with four throttle patterns, with `MUT_NOKEY` and `MUT_NOEDGE` mutants that it catches, and `tb_blit_arb.v` drives a whole 1280x720 copy beside scanout and CPU traffic at 93.1 Mpx/s with 0 bad; `tools/sim_ae350_ddr3.sh` passed all 26 checks. Timing did not close at first: 29 fresh seeds of that netlist failed pclk, the best at 96.69 MHz, on a path through `fpga/ddr3_write/rd_check.v`'s `fresh` logic, which was shortened by registering it (`fresh_q` and `ex_h_hi`) with `tools/sim_rd_check.sh`'s benches byte-identical; that file also failed to elaborate in this iverilog because `ex_v_d` and `ex_h_d` were used before their declaration, now moved. Placement reuse onto the changed netlist was made to run by fixing three faults in the nextpnr fork, recorded with its build note in `tools/nextpnr_reuse.patch`, and `REUSE_MIN` was added to `tools/ae350_ddr3_sweep.sh`, but its results were poor (TOOL-082, revised). A fresh sweep of 14 seeds, `build/ae350/bl2d-f`, closed two: seed 10 at pclk 103.67 MHz, bus_clk 80.91, pix_clk 98.22 and core.rx.clk 61.09, and seed 11 at pclk 103.06, the other twelve between 88.93 and 99.21. Both passed `tools/ddr3_image_check.py --exact-lanes` against a vendor reference regenerated in this worktree, and `ae350_clock_check.py` showed bus_clk on GB10 at all four taps. Seed 10 carries three pix_clk hold violations, one in the HDMI encoder and two in `vpix.wsub`. Its `ctrl.bin`, SHA-256 `a2f686d2e011fad31a2502281ca619a809deeab5b29367c8d7b76f383707691b` from `ctrl.fs` `8f5e5245979fe0a9b64916629f34bfd531f80efab91a5828821fe7512dd44d0e`, was put on the card as `/root/cores/console138k/tinyvcmi-bl2d.bin`, leaving the default `tinyvcmi.bin` alone, and `tools/tang_vcmi_up.sh tinyvcmi-bl2d.bin` trained it with error 0, lanes 1111, 422 trials and `d 1 b 2`, and handed over. `firmware/apps/blit_test`, rewritten for the new registers, printed `TinyVCMI BLIT OK`: a whole page copied in 23.5 ms with 115,200 words of 115,200 and 0 bad, a page fill in 4.75 ms with 0 bad, 0 of 540 random rectangles wrong across all three operations, all four refusals writing nothing, a refused start while busy disturbing nothing, and a copy with the raster on in 26.8 ms with 0 bad. Its cost figures were copy 26.65 ms against `memcpy`'s 145.53, 5.5 times or 34.6 Mpx/s, and fill 6.30 ms against `memset`'s 35.93, 5.7 times or 146.2 Mpx/s. `firmware/apps/video_test` then ran its 60 s with 3,601 frames, 3,601 flips and LATE 0, and the user judged its colour bars on HDMI as perfect despite the hold report. The copy is the shortfall: entry 86's engine copied a page in 18.5 to 23.8 ms and 20.4 with the raster on, so the deeper engine is about a quarter slower on the board while its bench predicts nearly twice as fast, and by entry 87's rule that disagreement is a bench defect until proved otherwise. Fill runs at 146.2 Mpx/s, so the write path is not the limit. The cost is in reads, and a likely but unproven cause is that a copy alternates a read and a write word by word between pages 4 MiB apart, which the arb bench's fixed 44-clock model does not charge for: it is the same blind spot entry 89 found, a model that omits the real controller's row and turnaround costs. `firmware/sdl/SDL_tinyvcmivideo.c` now issues one engine call per rectangle, with the D-cache written back before the engine reads and invalidated after it writes. `firmware/include/tinyvcmi.h` carries the new register map and the `tv_blit_start`, `tv_blit_wait` and `tv_blit_rect` helpers. The driver is built into `sdl_test` but has not been run in VCMI. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and no settled log entry altered, and checked this entry's six sections in canonical order: a one-sentence Purpose, prose in Outcome and Next Steps, repository-relative paths in Files Modified, and allowed Status values. It also confirmed the log holds 90 of the 100 entries the ring buffer allows.

#### Next Steps:

Recover the copy rate before building on it, starting with the bench rather than the RTL. Give `tb_blit_arb.v`'s port model a row-switch and read-to-write turnaround cost calibrated so that it reproduces this board's 26.65 ms copy and 6.30 ms fill, since a model that agrees with the board on both is the only one worth optimising against. Then change the engine to issue reads and writes in runs of up to `DEPTH` words rather than alternating them word by word, and confirm the gain in simulation before spending a sweep on it. If pclk regresses, the next lever is `wr_core`'s `wnx`: register it as the decode of `wnext` to remove the nine-level enable and reset cone found on a reuse seed's critical path. That change was simulated identical but never built fresh. Close timing with fresh seeds of 14 at a time, not placement reuse, and judge any image by `firmware/apps/blit_test` and the user's look at `video_test`. In parallel, stage 4 of the plan remains: rebuild VCMI with the new SDL driver and measure its frame rate with the engine on and off. This needs `build/vcmi`, `build/deps` and `build/toolchain`, which are absent. The result decides whether sprite acceleration is worth building. Audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/apps/blit_test/main.c
- firmware/include/tinyvcmi.h
- firmware/sdl/SDL_tinyvcmivideo.c
- fpga/ae350_ddr3/ae350_sys.sv
- fpga/ae350_ddr3/blit_stream.v
- fpga/ae350_ddr3/exts_video.sv
- fpga/ae350_ddr3/tb_blit_arb.v
- fpga/ae350_ddr3/tb_blit_stream.v
- fpga/ae350_ddr3/top.v
- fpga/ddr3_write/rd_check.v
- tools/ae350_ddr3_sweep.sh
- tools/ddr3_write.py
- tools/nextpnr_reuse.patch
- tools/sim_ae350_ddr3.sh

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: PASS

---
## 91 COMMIT Unreleased 2026-12-03T22:01:00-07:00

#### Coming From:

Unreleased ddffaa9

#### Purpose:

Put VCMI's drawing on entry 90's blitter and make its screens fast and free of flicker, measuring each cause on the board before fixing it.

#### Outcome:

The main menu now runs at 60 fps, VCMI's own cap, up from about 5.6, with no flicker and no cursor trail, and the user accepted it; the battle and the adventure map still flicker, which the user rejected, so this cycle ends partly done. The battle had run at 5.6 fps with `memcpy` from SDL's `SDL_BlitCopy` its largest cost, so `firmware/sdl/sdl2-tinyvcmi-engineblit.patch` hands copies of at least `SBLIT_MIN_PX` (4,096) pixels to the engine through `SDL_TinyVCMIEngineCopy` in `firmware/sdl/SDL_tinyvcmivideo.c`, with `engine_sync` closing a race between posted CPU writes and the engine's reads, and the battle rose to about 13 fps; `SURFACE_BLIT=0` in `firmware/apps/vcmi/Makefile` keeps those copies on the A25 for comparison. The flicker was chased through the double buffer, which now tracks up to eight dirty rectangles in `firmware/sdl/sdl2-tinyvcmi-doublebuffer.patch` and copies them to the other page at each present, and `VIDEO_CHECK=1` makes the driver compare both pages at every present and log `TVCHK` where they differ outside what was drawn. That check found VCMI writing pixels directly, bypassing SDL's blit and fill hooks, in paletted sprite blits, lines, borders, points, scaled blits and colour schemes, so `firmware/vcmi/vcmi-1.7.5-ae350.patch` now calls `CSDL_Ext::markDrawn` at each of them, after which the check reported no divergence. Captures still showed battle frames with the background but no creatures, because `ScreenHandler::presentScreenTexture` ran the cursor and `SDL_RenderPresent` outside `interfaceMutex` while the present yields waiting for the flip, so under `VCMI_TINYVCMI` both now run inside the lock; none of these changes removed the battle flicker, and the user judged some of them worse. The user then redirected the cycle to the main menu alone. Profiling it showed 47 to 74 percent of the time in SDL's byte-wise `BlitNtoNKey`, drawing Heroes III's 24-bit PCX pictures with a colour key onto the 32-bit screen, because `CMenuScreen::show` redrew the whole menu every frame. VCMI now converts such pictures to ARGB8888 at load in `CBitmapHandler`, keying them only if a pixel matches the key colour, and under `VCMI_TINYVCMI` the menu redraws only what changed except under a video or the credits. `firmware/sdl/sdl2-tinyvcmi-enginekey.patch` routes large same-format keyed blits to the engine's key operation through `SDL_TinyVCMIEngineKey`, and `firmware/rt/profile.c` counts them as `skey`, but no screen tested reached it, so that path is unproven on the board. Without the full redraw, the software cursor, drawn into the screen surface that the zero-copy texture aliases, left a trail, so `CursorSoftware` now saves the pixels under it before rendering and restores them after the present. The locked present then exposed a fault in `firmware/rt/pthread.c`: with no preemption, a mutex released and retaken without a wait in between was never won by a thread polling for it, so VCMI's main loop kept `interfaceMutex` from the network thread, and starting a scenario hung at "connecting" after "Port 3030 will be used". The earlier `vcmi91-lock` run died at the same point with "Disaster happened", which this most likely explains. An unlock now yields when the mutex has waiters, which runs every waiter once round the thread ring, and test 12 in `firmware/apps/thread_test/main.cpp` checks that a waiter gets in past such a thread; the board printed `TinyVCMI THREADS OK, 0 wrong`, the waiter winning after one round. `tools/cmake/ae350-threads.cmake` and `firmware/rt/rt.mk` now find the xPack binutils through `TANG_TOOLS`, and `tools/build_sdl2.sh` applies the two new SDL patches and refuses a tree carrying the old single-rectangle double buffer. The last build ran on `tinyvcmi-bl2d.bin` from entry 90, unchanged, as `vcmi91-fair.elf`, SHA-256 `2445a3042dd3178df2e870965a12f329a21e5a695df1be3ac7388804a37d11fd`, built with `PROFILE_HZ=1000 PROFILE_MS=30000 VIDEO_CHECK=0 SURFACE_BLIT=1`. It held the menu at 60.0 fps, connected and loaded the map, and ran the battle at 11.6 to 13.4 fps with about 400 engine copies of 444,800 pixels per 30 s window. The battle's samples were 18.9 percent in an unresolved C++ symbol, 8.9 in `engine_rect` waiting for the engine, 8.1 in `copy_area`, 7.4 in the scheduler's `check_guard` and 5.8 in `Blit1to4Key`, SDL's keyed blit of paletted sprites. The core-syntax audit re-read `.ai/core.md` and `.ai/core-syntax.md`, inspected the complete `.ai/` diff, confirmed `.ai/core.md` unchanged and only this entry added, checked its six sections in canonical order with a one-sentence Purpose, prose in Outcome and Next Steps, repository-relative paths in Files Modified and allowed Status values, and confirmed the log holds 91 of the 100 entries the ring buffer allows.

#### Next Steps:

Fix the battle flicker before its speed, using the method that fixed the menu: one measured cause at a time on `vcmi91-fair.elf`'s base. Capture the battle and the adventure map over HDMI and classify each bad frame by what it lacks. Run one `VIDEO_CHECK=1` battle to see whether the pages still agree. A likely suspect is VCMI code that redraws the whole battlefield each frame and draws into the shown page from a thread that does not take `interfaceMutex`, which the menu's full redraw also once hid. Then profile the battle with `tools/profile_report.py` and `RISCV_NM` set, so that the 18.9 percent symbol is named. Consider making `SDL_TinyVCMIEngineCopy` asynchronous so the A25 is not idle in `engine_rect`, and an 8-bit-to-ARGB conversion at load for paletted sprites, which would let their keyed blits reach the engine's key operation. Entry 90's slow engine copy and the lost read in the known-issues memory both remain open. Audio stays deferred at the operator's direction.

#### Files Modified:

- firmware/apps/thread_test/main.cpp
- firmware/apps/vcmi/Makefile
- firmware/apps/vcmi/main.cpp
- firmware/rt/profile.c
- firmware/rt/pthread.c
- firmware/rt/rt.mk
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/sdl/sdl2-tinyvcmi-doublebuffer.patch
- firmware/sdl/sdl2-tinyvcmi-engineblit.patch
- firmware/sdl/sdl2-tinyvcmi-enginekey.patch
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/build_sdl2.sh
- tools/cmake/ae350-threads.cmake

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 92 COMMIT Unreleased 2026-12-04T13:38:18-07:00

#### Coming From:

Unreleased 0ca33c4

#### Purpose:

Find and fix why entry 91's blitter-backed main menu leaves a trail behind the software cursor and flickers its five buttons, measuring each cause on the board rather than inferring it.

#### Outcome:

Verified first that the card's `vcmi91-fair.elf` is entry 91's build (SHA-256 match) and that no host-side VCMI artifact survived, so every cycle ran the card's copy with a new `tools/tang_run_card_elf.py`; that plus `PROFILE_HZ=0` moved the menu from the stutter the user reported to about 60 fps, and A/B against `vcmi91-fair` on the same board proved the 12 fps regression was mine rather than the board's. Four changes landed. `CursorSoftware` keeps one frame of underlay history (`prevUnderlay`): the erase wrote only at the cursor's current position, but the page a present hands back was last *shown* one frame earlier and still carried the cursor there, so every moving frame left one ghost; the trail fell from the screenshot's chain to at most two faint arrows. The erase now also clears any stale clip rectangle before blitting. `firmware/apps/vcmi/Makefile`'s rebuild stamp omitted `VIDEO_CHECK` and `SURFACE_BLIT`, so switching either silently relinked a stale `main.cpp` while the comment claimed a rebuild -- it cost one wasted build and is fixed. Page copies below `PAGE_COPY_MIN_PX` (65,536) now run on the A25 in `firmware/sdl/SDL_tinyvcmivideo.c`, because a new `verify_rect` check (`VIDEO_CHECK=1`) caught the engine writing 3 wrong bytes inside a 40x40 copy, and that check found nothing above the threshold. Two diagnostics were added and both print with `printf`, since `SDL_Log` does not reach this board's UART -- which is why entry 91's `TVCHK` and `page_check` never printed a line, and why their two whole-page reads per present made a `VIDEO_CHECK=1` build crawl; those calls were removed and `TVPG` compares only a bounded dirty box. Measured on the board: the erase lands pixel-exact while the pointer is still and mismatches only in a burst when it moves; `TVPG` saw 2 bad frames in 5,400 and then a permanent 687-pixel divergence, so page divergence is rare and sticky rather than a steady per-frame fault. Instrumenting the mark path showed 10,507 of 12,800 draws discarded on a pixel mismatch with `dst=0x435cc480` against `watched=0x7f000000`, which is VCMI drawing into an off-screen buffer, not the frame. Restoring entry 91's `showAll` did make the buttons light up correctly -- so a stuck highlight is the selective redraw, not the copy path -- but with it the dirty box is only the cursor's 40x40 and the icons flicker at about 0.5 s, and that experiment was reverted. The last deployed build, `vcmi100-best.elf` (SHA-256 `9ddb5b5c...c58815`), is the selective-redraw configuration with both diagnostics still present but off; the user judged that build the best so far -- about 60 fps, no stutter, icons lighting properly, and the trail much reduced but not gone -- and also reported the remaining faults across the rest of the game: the scenario selection screen is fast but keeps the mouse trail, the adventure map redraws fully at every hero step, and the battle screen still flickers. Build verified PASS for both `VIDEO_CHECK=0` and `VIDEO_CHECK=1`; deployment PASS, reaching the menu in 99.7 s with no diagnostic output. The cycle is recorded FAIL because the buttons still flicker and the trail is not fully gone.

#### Next Steps:

The remaining menu fault is now narrow: with a full menu redraw the box is only the cursor's 40x40 and the icons flicker about twice a second, so the next cycle should instrument the engine's large-copy path -- `copy_rect` above `PAGE_COPY_MIN_PX`, whose pixels nothing has verified since `verify_rect` only runs under `VIDEO_CHECK` and the small-rect threshold bypasses the engine entirely -- and check it byte for byte against a full-screen menu frame, since entry 88's "completes the fetch and writes a wrong word" and the 3 bad bytes found this cycle are the same family and a large copy is the one path still unchecked. In parallel, "the box is only the cursor's 40x40 while the whole menu is redrawn" needs explaining before it is trusted: the `showAll` build marked roughly 2,300 large rectangles, so either the marks are being merged away or the full redraw happens on a frame whose box is later clamped, and `tools/profile_report.py` plus a `TVPG` sample during a hover change would settle it. The battle flicker and the adventure map's full redraw at every hero step are the same class of question and should use the same instrumentation rather than a new one. Entry 90's slow engine copy and the known-issues lost DDR3 read both stand open. Audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/apps/vcmi/Makefile
- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/vcmi-1.7.5-ae350.patch
- tools/tang_run_card_elf.py

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 93 COMMIT Unreleased 2026-12-04T18:04:44-07:00

#### Coming From:

Unreleased fafbbf3

#### Purpose:

Find why entry 92's main menu leaves a trail behind the software cursor and flickers its five buttons, by measuring the running board instead of inferring from the code.

#### Outcome:

The cycle answered the button question and re-opened the cursor one, and its most useful result is a check that had been trusted and now is not. Instrumenting `ButtonBase::hover` showed the menu's hover logic is correct: six transitions over three gestures, `on=1` with state NORMAL and `on=0` with state HIGHLIGHTED, alternating cleanly, so no oscillation existed. Instrumenting `CAnimImage::showAll` then showed the button artwork was drawn only twice in a whole run, both at startup and both at frame 0, which means a hover changed the state and the image frame and painted nothing; the gate is `ButtonBase::update`'s `if (isActive()) redraw();`, and `redraw()` checks `isActive()` again, so an inactive button has no repaint path at all. `firmware/vcmi/vcmi-1.7.5-ae350.patch` now paints the button directly in the inactive case, leaving the active case's `redraw()` untouched, and the same instrumentation afterwards recorded frame 3 on entry and frame 0 on exit for the same object, so hover now paints the right frame in both directions. That did not remove the visible fault, and the cycle's second half explains why: capturing 200 frames off `/dev/video0` with `tools/profile_flicker.py` and cropping consecutive pairs showed the alternating content is a chain of about eight ghost arrow images laid across a button, not a button state. The ghosts are the cursor, and the mechanism is that `ScreenHandler::presentScreenTexture` saves the underlay and draws the cursor into the page it is about to show, then erases the cursor only on the page the present hands back, so the page left on screen keeps an arrow at an old position that nothing ever erases, one more per cycle; because the two pages then carry different numbers of ghosts they alternate, which is what read as flicker. Entry 92's two-position erase corrected the wrong axis, tracking two positions in time when the fault is two pages in space. Retracted: entry 92's claim that the two pages are identical everywhere rested on a check that samples one present in sixty and only every fourth pixel, so it could not see a thin arrow, and it ran only under `VIDEO_CHECK`; it was over-trusted and must not be cited again. Build PASS for `VIDEO_CHECK=0` and `VIDEO_CHECK=1`; deployment PASS, reaching the menu in 99.5 s, and the saved patch reverse-applies against the built tree. User Test FAIL: the cursor still ghosts across the menu and the user reported after this cycle that the icons still flicker when the pointer leaves them.

#### Next Steps:

Erase the cursor on both pages at every present, which is the one change the evidence now points at: after `SDL_TinyVCMIRebase`, restore the underlay on the page just shown as well as the page handed back, or better, save the underlay from the page that will be shown and restore it there before the next present, so no page ever leaves the present carrying the cursor. Verify it with a capture rather than with a page comparator, since the comparator's blind spots are what misled this cycle: 200 frames off `/dev/video0` through `tools/profile_flicker.py` must show the changed share near zero on a still menu, and a hovered icon must change nothing at all once the pointer stops. Only then re-examine the icon flicker, because the capture suggests it was the same cursor ghosts drawn over a button rather than a separate fault, and if it survives that fix the next suspect is `CMenuScreen::show` drawing only `UPDATE`-flagged children while a hover change reaches neither the parent's redraw nor the dirty rectangle. The battle screen's flicker and the adventure map's full redraw at every hero step remain open and are the same class of question. Entry 90's slow engine copy and the known-issues lost DDR3 read both stand. Audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/vcmi/vcmi-1.7.5-ae350.patch

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 94 COMMIT Unreleased 2026-12-04T18:45:34-07:00

#### Coming From:

Unreleased 90e69ca

#### Purpose:

Fix the cursor trail left open by entry 93, taking the approach MiSTer-VCMI is known to survive, and identify what still makes the main menu's buttons flicker.

#### Outcome:

The cursor trail is fixed and the user reports the mouse perfect and the frame rate perfect. Reading `MiSTer-VCMI`'s `sdl-driver/mister/SDL_mistervideo.c` and `patches/0003-software-renderer-draw-into-texture.patch` showed why that port never trails and, more usefully, that it has no cursor workaround at all: its zero-copy mode is off by default (`SDL_MISTER_ZEROCOPY`, default false), so its present copies the whole screen over the whole window every frame and the cursor is wiped by construction. That full-page rebuild costs 3.7 MB and 27 ms here, which is the trade this port declined, so the invariant was taken and the mechanism was not: no page may keep an arrow it should not. The ownership moved from VCMI to the driver, because only the driver holds both pages. `firmware/sdl/SDL_tinyvcmivideo.c` now keeps a 96x96 buffer of the pixels under the arrow, saved by `SDL_TinyVCMISaveCursorRect` from `CursorSoftware::saveUnderlay` just before VCMI draws it, and `CursorSoftware` no longer keeps an underlay or a previous-position underlay of its own, so the 85 lines of that machinery are gone. The first version of this erased the arrow from both pages at every present and the cursor vanished after moving: the page on screen is being read by the raster continuously, so erasing it removes the visible arrow. The correction, and the one deployed, gives each page its own recorded arrow rect (`page_arrow`, `page_arrow_valid`): the page just shown keeps its one arrow at the position VCMI drew it, and the other page, the one the program draws into next, is cleaned both at the arrow the dirty copies just carried across and at any arrow left from two frames earlier, using the clean page as the source. A capture of 120 frames off `/dev/video0` measured this: before the change 114 of 114 frame pairs changed, with about eight ghost arrows across a button; after it 1 of 119 changed, and that one is the capture card's own blank. Captures of the remaining button flicker show the two alternating renderings are both highlighted artwork, which is the finding that matters for the next cycle: buttons are drawn into the frame but never enter the dirty set, so the two pages never converge over them and the flip alternates the two. That is measurable in the evidence already collected, where every dirty box recorded in any run was `40x40` at the cursor and not one was button-sized, so entry 93's paint-on-change draws the button without marking its rectangle. Build PASS for `VIDEO_CHECK=0` and `VIDEO_CHECK=1`; deployment PASS, reaching the menu in 99.8 s. User Test FAIL only for the buttons: the cursor, the trail and the frame rate all passed.

#### Next Steps:

Give the button repaint a dirty mark. Entry 93 makes `ButtonBase::update` draw an inactive button, but nothing records that rectangle, so the copy to the other page never carries it and the two pages keep different renderings of the same state; mark the drawn rect at that call, or route the button draw through a path that `SDL_TinyVCMIMarkRect` sees, and confirm with a capture that the changed share of a hovered-then-abandoned button falls to zero. The comparison with MiSTer-VCMI should continue but in a smaller way: `patches/0004-mapview-batch-tile-blits.patch` and `0005-mapview-fast-pan.patch` are the likely answers to the adventure map redrawing fully at every hero step, and its three-buffer presenter thread (`d->bufs`, `ready`/`busy`/`work`, condvar) is worth reading before another attempt at present-time yielding. The battle screen's flicker is the same class of question as the buttons and should be attacked with the same dirty-mark check rather than a new instrument. Entry 90's slow engine copy and the known-issues lost DDR3 read both stand. Audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c
- firmware/vcmi/vcmi-1.7.5-ae350.patch

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
## 95 COMMIT Unreleased 2026-12-04T19:35:52-07:00

#### Coming From:

Unreleased 28ec6ef

#### Purpose:

Make the main menu's hover repaint record its rectangle, after entry 94 found that a button lit on only one of the two frame pages.

#### Outcome:

This is a partial result: the mark is now made, and the buttons still do not converge. `Canvas` gained a `getSurface()` accessor so a caller drawing outside the blit path can name its destination, and the hover paint in `ButtonBase::update` now calls `CSDL_Ext::markDrawn` for the button's rectangle straight after `showAll`. The marker demonstrably runs: instrumenting the dirty set showed two marked frames in a run before the change, one at startup and one at frame 18,426, and ten after it, clustered at the user's gesture and carrying button-sized rectangles such as `[990,45 64x64]` and `[226,45 64x64]`. It is not sufficient. A comparator reading the whole button column at full pixel density, x760-1010 by y55-315 and then x700-1100 by y40-700, found the two pages hold a permanent difference of 27,168 pixels in a 27-wide, 233-tall strip at x880, y70, identical across every frame from 1,634 to 4,439, so the region never converges and the fault is not the alternating-pages model that earlier entries described. One frame in that run did carry a rectangle covering the strip, `[240,60 814x615]`, which contains x880 and y70-303, and the divergence appeared later with no button-sized mark in between, so either the mark is real but the wrong rectangle or something in that strip bypasses marking entirely; the two were not separated. Also recorded: entry 94's statement that buttons "never enter the dirty set" was wrong and is corrected here, since they do, just not reliably. Build PASS for the clean configuration and the probe configuration. Deployment PASS on `vcmi113-clean.elf`, reaching the menu after training with error 0 and lanes 1111. User test is NOT RUN rather than FAIL: the user asked for this build to judge the current state and did not report a result before the cycle closed.

#### Next Steps:

Log the marked rectangle at the instant of the hover draw and compare it with the strip at x880-907, y70-303. That single measurement separates the two remaining possibilities: a correct draw carrying a wrong rectangle, or drawing that bypasses marking. Do not widen a comparison window again after the fact, which cost this cycle two runs because the first window ended at x760 and the strip ran to x907. The strip's 27-pixel width and 233-pixel height are the numbers to explain, and 233 spans NEWGAME through LOADGAME, so it is likely one column of a merged multi-button draw rather than one button. The battle screen and the adventure map remain open on the same question, and `MiSTer-VCMI`'s `patches/0004-mapview-batch-tile-blits.patch` and `0005-mapview-fast-pan.patch` are still unread. Entry 90's slow engine copy and the known-issues lost DDR3 read both stand. Audio remains deferred at the operator's direction.

#### Files Modified:

- firmware/vcmi/vcmi-1.7.5-ae350.patch

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: NOT RUN

---
## 96 COMMIT Unreleased 2026-12-04T22:02:02-07:00

#### Coming From:

Unreleased d12f9da

#### Purpose:

Copy the whole frame page at every present instead of a set of marked rectangles, which ends the two-page divergence that made every screen flicker, and present at 30 frames a second because the game targets 30.

#### Outcome:

The flicker is gone and the user confirmed it on the board: the adventure map's windmill, minimap, movement button and the strip that had stayed permanently different in entry 95 no longer alternate, because the pages cannot differ after a present. `firmware/sdl/SDL_tinyvcmivideo.c` now calls `copy_area` for the whole 1280x720 page in place of the `copy_rect` loop over the marked rectangles; a present that marked nothing still returns before the copy, so a still menu costs nothing. `PRESENT_BLANKS` is 2, which waits two vertical blanks of the 60 Hz raster and gives a 33.3 ms frame for the 23.5 ms copy, and both engine wait loops in `blit_rect` and `engine_rect` now call `sched_yield`, which the vsync and flip waits already did. The decision rests on arithmetic this cycle measured or derived: the game targets 30 fps, not 60; the copy is 23.5 ms on the blitter against 145.5 ms for `memcpy`; and the dirty-rect scheme it replaces never worked on the screens that mattered, having been measured in entry 95 at 83 per cent of the map's blits rejected and 29,378 marked pixels inside a 740,288 pixel box. Recording the blitter findings because they cost this cycle its first half and close a question entry 90 left open: a calibrated bench, `fpga/ae350_ddr3/tb_blit_arb.v` with a `TURN` parameter charging clocks for a read/write direction change, reproduces the board's 23.5 ms at `TURN` 8 where the uncalibrated model said 9.90 ms, and against that calibrated model `DEPTH` 16 gives exactly the 25.31 ms that `DEPTH` 8 gives, so the `DEPTH` 16 change proposed earlier in the same cycle would have bought nothing and was not built. The bench also shows why the engine's own batching cannot help: the blitter's FIFO fills to 8 and its handshake runs 8 reads and 7 writes at a time, yet the port still sees 230,385 direction changes for 230,400 transactions, so the alternation is introduced between the blitter and the memory port and not by the engine. What this did not fix is recorded as the next cycle's work and not as done: the adventure map still draws map tiles outside its own viewport, in a slab that measures 128 pixels to the right of its in-map twin and is pixel-identical to frames from roughly 450 frames earlier, so it is stale content that nothing repaints rather than anything the copy can cause, and the earlier dirty-rect copy had been hiding it by never carrying that region across, which is what the user saw as a black rectangle near the screen's centre. The `sched_yield` in the engine waits is unproven and is the only non-deterministic change in the build, so the next cycle should revert it before attributing anything to it. Build PASS for `VIDEO_CHECK=0`; deployment PASS on `vcmi117-full.elf`, reaching the menu in about 100 s. User Test PASS for the flicker and FAIL for the map artifact, which the user reported as two windmills and a hero that snapped back after it stopped.

#### Next Steps:

Revert the `sched_yield` from `blit_rect` and `engine_rect` first, since it is the only unproven change in the build. Then make the map repaint whole: call `render(to, true)` from `BasicMapView::show` so the walking path, which the user reports looks correct, becomes the only path, and instrument that function to print `pos`, the clip rectangle it sets and the destination of the first tile each frame, so the 128-pixel displacement is measured rather than guessed; `CanvasClipRectGuard` itself was read this cycle and computes `oldRect.intersect(scaled)` and restores `oldRect`, so the suspect is not the guard but a draw whose rectangle and clip rectangle disagree. Delete the marking machinery once the copy is settled: `sdl2-tinyvcmi-dirtyblit.patch`, the rectangle merging in `sdl2-tinyvcmi-doublebuffer.patch` and the `markDrawn` call in `ButtonBase::update` now only decide whether a frame drew anything. The windmill's stutter is separate and measured: a 480-frame capture at 60 Hz showed the screen changing only 57 times, about 4.5 pictures a second, so the game is not producing frames rather than the presenter repeating one, and the 30 fps cap was not the cause. MiSTer-VCMI's `patches/0004-mapview-batch-tile-blits.patch` and `0005-mapview-fast-pan.patch` remain unread and are still the likely answer to the map's cost. Audio stays deferred at the operator's direction and would need an I2S path in the FPGA before any CPU cost, since `top.cst` has no audio pins and `SDL_config_tinyvcmi.h` sets `SDL_AUDIO_DISABLED`.

#### Files Modified:

- firmware/sdl/SDL_tinyvcmivideo.c

#### Status:

- Build: PASS
- Deployment: PASS
- User Test: FAIL

---
