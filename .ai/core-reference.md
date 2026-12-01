# TINYVCMI TECHNICAL REFERENCE

> **Project:** TinyVCMI
> **Purpose:** The authoritative lookup for externally defined facts this project depends on: the Tang Console 138K hardware, the GW5AST AE350 subsystem, the open FPGA toolchain, the TinyTang host protocol, and the VCMI software being ported.
> **Authority:** Per `.ai/core.md`, consult this file before looking anything up online and open the record behind any hardware fact before acting on it. A record is authoritative only to the extent of its `status` and cited `sources`. When a better or newer source is found online, add or revise a record and notify the user.

This file records what an outside source, sibling project, tool, datasheet, schematic, or direct hardware observation establishes. Project history, build results, and approved work belong in `core-log.md`. Project design choices belong here only when an external fact constrains them.

---

## 1. AI operating rules

```yaml
schema_version: 1

record_kinds:
  - DEVICE      # FPGA silicon and the AE350 hard processor
  - BOARD       # Tang Console 138K wiring and fitted memories
  - MEMORY      # SDR SDRAM and DDR3 interfaces, capacity and behavior
  - PROTOCOL    # TinyTang BL616-to-FPGA frames and AE350 loading
  - EXTERNAL    # VCMI and sibling-project interface contracts
  - TOOLCHAIN   # Open synthesis, place-and-route, packing and firmware tools
  - PROVENANCE  # Source lineage and licensing constraints

statuses:
  VERIFIED:   "A primary or direct source is cited and the fact was confirmed on this project's board family or tools."
  SOURCED:    "A primary or direct source is cited but the fact has not yet been confirmed in TinyVCMI."
  INFERRED:   "Derived from secondary evidence or a project comparison; flag before relying on it."

rules:
  - "One fact or one tightly coupled fact group per record."
  - "Every record cites enough source detail to re-check it: repository and commit, path and symbol, document and section, or tool version and artifact."
  - "Separate what the source establishes (statement) from what it means here (consequence)."
  - "Diagnostic or implementation limits chosen by this project are never described as device, protocol, or standards limits."
  - "A record holds what is true now. Revise a disproved record in place, update verified_date and sources, and append a revision note to verification."
  - "Before acting on a record, confirm that cited paths and symbols still exist."
  - "Never reuse a record_id. Put retired IDs in section 8."
  - "An INFERRED record must explain the inference in verification."
  - "Negative results and unsupported tool features are facts and must be recorded with the same rigor as supported features."
  - "When an online lookup was needed because this file had no answer, add the finding here and notify the user if it supersedes an existing source."
  - "Use technical names such as GW5AST-138, AE350, BL616, SDR SDRAM and DDR3."
```

---

## 2. Topic catalog

Topic IDs are the `record_id` prefix. An entry reserves a namespace; it does not claim complete coverage.

```yaml
- topic_id: DEV
  name: "GW5AST-138 device"
  description: "The FPGA, device revision, hard AE350 processor and bitstream target."

- topic_id: BRD
  name: "Tang Console 138K board"
  description: "Board wiring, clocks, memory devices and physical interfaces."

- topic_id: SDR
  name: "Dock SDR SDRAM"
  description: "The W9825G6KH-6 memory attached through the dock connector and the TinyNES open controller."

- topic_id: DDR3
  name: "Onboard DDR3 and its open-flow boundary"
  description: "The x32 DDR3 array, proven vendor-controller behavior, PHY requirements, and work still required for an open flow."

- topic_id: AE350
  name: "AE350 hard RISC-V processor"
  description: "Reset, address map, caches, clocks and measured memory behavior."

- topic_id: VIDEO
  name: "FPGA video path"
  description: "Framebuffer organization, HDMI output and the resolution VCMI requires."

- topic_id: INPUT
  name: "Keyboard and mouse input"
  description: "The Logitech BLE devices and TinyTang frames that deliver their state to a loaded core."

- topic_id: PROT
  name: "TinyTang core and AE350 protocols"
  description: "BL616-to-FPGA framing, program loading and desktop integration."

- topic_id: VCMI
  name: "VCMI engine"
  description: "The pinned engine, measured MiSTer port, runtime footprint, dependencies and licensing."

- topic_id: TOOL
  name: "Open FPGA and RISC-V toolchains"
  description: "Yosys, nextpnr-himbaechel, Apicula, simulation and compiler behavior that constrains the port."

- topic_id: PROV
  name: "Provenance and attribution"
  description: "Sibling-project lineage, upstream versions and license obligations."
```

---

## 3. Active routing

| Question | Consult first | Fast records |
|---|---|---|
| Which FPGA and revision does TinyVCMI target? | DEV | DEV-001 |
| Does the GW5AST fabric have falling-edge registers? | DEV | DEV-002 |
| How much onboard DDR3 exists and how wide is it? | BRD | BRD-001 |
| What powers the board, and is the battery still in use? | BRD | BRD-002 |
| What SDR SDRAM is already usable by the open flow? | SDR | SDR-001 |
| Is the second 32 MiB SDRAM device already enabled? | SDR | SDR-001 |
| How much SDR SDRAM is fitted, and how much can a controller address? | SDR | SDR-001 |
| Which DDR3 controller configuration has passed on this board family? | DDR3 | DDR3-001 |
| How is the Gowin DDR3 native port addressed and driven? | DDR3 | DDR3-002 |
| Can the encrypted Gowin DDR3 IP be used as an opaque open-flow block? | DDR3 | DDR3-003 |
| What must an open-flow DDR3 milestone prove? | DDR3 | DDR3-003 |
| Where does the AE350 boot and where is main RAM mapped? | AE350 | AE350-001 |
| What clocks and caches does the AE350 use? | AE350 | AE350-002 |
| What does a DDR3 cache miss cost in the proven implementation? | AE350 | AE350-003 |
| What does a DDR3 cache miss cost through TinyVCMI's own controller? | AE350 | AE350-004 |
| Can the fabric raise an interrupt in the AE350, and can a program be preempted? | AE350 | AE350-005 |
| What does the A25's drawing cost per pixel, and what bounds a full-screen redraw? | AE350 | AE350-006 |
| Is the A25's store cost per line or per store, and can it be improved? | AE350 | AE350-007 |
| Does gathering a line's doublewords into one DDR3 write help, and what does it cost? | AE350 | AE350-008 |
| What does a transfer across the A25-to-DDR3 crossing cost, and do write-backs overlap? | AE350 | AE350-009 |
| Can firmware make a DDR3 window non-cacheable, and does disabling the D-cache around a pass pay? | AE350 | AE350-010 |
| Does the A25 execute RV32A atomics on the DDR3 and block RAM, and when do they hang? | AE350 | AE350-011 |
| What does a fence cost on the A25, and what do C++ atomics' fences cost? | AE350 | AE350-012 |
| Does the A25's FPU work, and what is unsafe about writing fcsr? | AE350 | AE350-013 |
| Which video architecture has already worked in the open flow? | VIDEO | VIDEO-001 |
| What resolution does the existing VCMI port require? | VIDEO | VIDEO-002 |
| Does TinyVCMI's own video path work, and what does a redraw cost? | VIDEO | VIDEO-003 |
| What do the Logitech keyboard and mouse report? | INPUT | INPUT-001 |
| Can TinyTang already send keyboard and mouse input into a core? | INPUT | INPUT-002 |
| What is the core link's wire format, and at what rates does it run? | PROT | PROT-003 |
| How do TinyNES and TinyGBC load AE350 programs? | PROT | PROT-001 |
| Which desktop core does this board's card hold, and which one is restored after a board cycle? | PROT | PROT-002 |
| How does TinyVCMI's image run in 2-wire mode, and what does TinyTang's ae350run offer it? | PROT | PROT-004 |
| How does a TinyVCMI program read files from the SD card, and how fast? | PROT | PROT-005 |
| Why can bytes from the core be lost on the BL616, and what guards a file request? | PROT | PROT-006 |
| How fast can the core link run, and what limits its rate? | PROT | PROT-007 |
| Which VCMI revision did the MiSTer port use? | VCMI | VCMI-001 |
| How much memory did that port consume? | VCMI | VCMI-002 |
| Why is 64 MiB not yet a qualified VCMI capacity? | VCMI | VCMI-002 |
| Does a single-player VCMI session need sockets or a TCP stack? | VCMI | VCMI-003 |
| How does VCMI get a drawn frame to the screen? | VCMI | VCMI-004 |
| What does VCMI 1.7.5 demand of the AE350 runtime? | VCMI | VCMI-005 |
| Which open-flow gaps block DDR3 today? | TOOL | TOOL-001 |
| Which required DDR3 PHY primitives are currently placeable? | TOOL | TOOL-002 |
| What has been measured for the GW5AST DDRDLL? | TOOL | TOOL-003 |
| Does the open-flow DDRDLL produce a tap code on hardware? | TOOL | TOOL-004 |
| How does the working vendor controller drive the DDRDLL? | TOOL | TOOL-005 |
| Are the lane primitives independent sites or one complex? | TOOL | TOOL-006 |
| Which site wires do the DQS ports use? | TOOL | TOOL-007 |
| Which fuses configure a DQS? | TOOL | TOOL-008 |
| How are the DQ serializers wired and configured? | TOOL | TOOL-009 |
| What do lane 0's complete pads add? | TOOL | TOOL-010 |
| Where are DDR3 lanes 1 to 3? | TOOL | TOOL-011 |
| Do lanes 1 to 3 share lane 0's DQS and IOLOGIC encoding? | TOOL | TOOL-012 |
| Does the open packer write the vendor's DDR3-bank IO configuration? | TOOL | TOOL-013 |
| How much IOLOGIC does a plain OSER8 take, and does the whole pad set match? | TOOL | TOOL-014 |
| How does a design declare a DDR3 context, and what does the packer admit in it? | TOOL | TOOL-015 |
| Does a written open-flow DDR3 image equal the vendor's? | TOOL | TOOL-016 |
| Which HCLK lanes can a DDR3 lane serializer use, and how are they encoded? | TOOL | TOOL-017 |
| Does the open-flow DDR3 PHY run on the board, and what does it need beyond the pad set? | TOOL | TOOL-018 |
| How does the proven PHY start up, and how is its memory clock stopped? | TOOL | TOOL-019 |
| Does the open-flow DDR3 read path return the device's data? | TOOL | TOOL-020 |
| Do open-flow DDR3 writes land? | TOOL | TOOL-021 |
| How are live DDR3 reads calibrated and what alignment remains? | TOOL | TOOL-022 |
| Does the read word frame stay put, and what moves it? | TOOL | TOOL-023 |
| Does RBURST mark each read burst, and how does the proven controller use it? | TOOL | TOOL-024, TOOL-033 |
| Can our open flow build upstream LiteDRAM's GW5 DDR3 design? | TOOL | TOOL-025 |
| What sets the read word frame's move at a read gap? | TOOL | TOOL-026 |
| Do single closed-page READs return their burst? | TOOL | TOOL-027 |
| Does a single read burst straddle two captured words? | TOOL | TOOL-029 |
| Do closed-page scatter READs reach the read capture, and is it the open flow? | TOOL | TOOL-030 |
| Can LiteDRAM's control layer be built without its PHY? | TOOL | TOOL-031 |
| Why does the controller not route? | TOOL | TOOL-032 |
| How does the proven controller gate and clock each lane's reads? | TOOL | TOOL-033 |
| Which READ does each lane return, and do per-lane gates fix it? | TOOL | TOOL-034 |
| Does taking a word only on RVALID return isolated READs whole? | TOOL | TOOL-035 |
| How does the proven controller calibrate reads, and what does it accept? | TOOL | TOOL-036 |
| Does training to the vendor's state return isolated READs' data? | TOOL | TOOL-037 |
| Is the vendor state's wrong word a fixed number of READs back? | TOOL | TOOL-038 |
| What is wrong with a trained lane's word, and what puts it right? | TOOL | TOOL-039 |
| How far does the read delay reach, and how often does the vendor's search train a lane? | TOOL | TOOL-040 |
| Where does the proven controller put the read delay before read calibration, and does it help? | TOOL | TOOL-041 |
| Do all four lanes train, and what made them? | TOOL | TOOL-042 |
| Is the read latency fixed, and do isolated READs return address-derived data across banks and rows? | TOOL | TOOL-043 |
| Why did the hardware-training image's heap legalizer stop after 10,001 attempts? | TOOL | TOOL-044 |
| Does the image's own hardware training train all four lanes on the board, and what stopped it? | TOOL | TOOL-045 |
| Does the DDR3 controller image work on the board, unattended, over the whole array? | TOOL | TOOL-046 |
| Can LiteDRAM's controller serve this PHY at 100 MHz? | TOOL | TOOL-047 |
| How much read and write margin do the lanes have under the controller, and what does a cold start do? | TOOL | TOOL-048 |
| Does write leveling cure the cold failures, and what did a new placement do? | TOOL | TOOL-049 |
| Does nextpnr time the paths between the DDR3 I/O cells and the fabric? | TOOL | TOOL-050 |
| How does Yosys map the controller's falling-edge boundary registers? | TOOL | TOOL-051 |
| Which direction of the falling-edge I/O boundary breaks the controller? | TOOL | TOOL-052 |
| How is an image loaded and measured without TinyTang? | TOOL | TOOL-053 |
| Can a failed word's bytes be attributed to one of the test's two writes, or to another address? | TOOL | TOOL-054 |
| What does the training's write-alignment search compare, and does it exercise the write mask? | TOOL | TOOL-055 |
| Does a filled row return each burst's own address data, and where does a mismatch sit? | TOOL | TOOL-056 |
| Does a filled row return its own data at every WRITE rate, and what does a displaced burst index mean? | TOOL | TOOL-057 |
| Does the controller test's failure live in the mask, the write or the read? | TOOL | TOOL-058 |
| Does the doubled write or the test's data cause the read failures? | TOOL | TOOL-059 |
| Did the gap netlist place, and does its own write search still pass? | TOOL | TOOL-060 |
| Does the untimed DDR3 boundary's route delay explain a placement that fails to train? | TOOL | TOOL-061 |
| What does a placement that fails to train actually return, and can it be attributed? | TOOL | TOOL-062 |
| What do error 3 and the per-lane CALIB count mean? | TOOL | TOOL-063 |
| Does the gap netlist's failure repeat across placements, and is it specific to that netlist? | TOOL | TOOL-064 |
| Does nextpnr time every fabric path, and what does the design really close at? | TOOL | TOOL-065 |
| Is a failing placement deterministic, and which address bits does it get wrong? | TOOL | TOOL-066 |
| What has been ruled out as the cause of placement-dependent controller failures? | TOOL | TOOL-067 |
| Has anyone run this board's DDR3 in an open flow? | DDR3 | DDR3-004 |
| Has open-flow DDR3 been done before, on any FPGA, and what is new here? | DDR3 | DDR3-005 |
| Which READ spacings can the PHY read back? | TOOL | TOOL-068 |
| Does Yosys keep a register copied for fan-out or placement? | TOOL | TOOL-069 |
| Does nextpnr time the paths into a LUT RAM's data inputs? | TOOL | TOOL-070 |
| Why does placement fail with the design at a quarter of the device, and what fixes it? | TOOL | TOOL-071 |
| Which LUT mapping and settings close the controller at 100 MHz fully timed? | TOOL | TOOL-072 |
| Why does an asynchronously reset register slow a path in nextpnr's timing? | TOOL | TOOL-073 |
| Why did a second CLKDIV clock make routing fail, and how is that read from the log? | TOOL | TOOL-074 |
| Which PLL outputs reach the global network, and can the pixel clock run off it? | TOOL | TOOL-075 |
| How are C++ threads built and run on the AE350, and what does the xPack toolchain lack? | TOOL | TOOL-076 |
| How are VCMI's libraries built for the AE350, and what did newlib and a bare-metal target lack? | TOOL | TOOL-077 |
| What did VCMI itself need to build and run on the AE350, and how far does it get? | TOOL | TOOL-078 |
| Where does VCMI's time go on the A25, and how is it profiled? | TOOL | TOOL-079 |
| What did the card cache change, and what costs the AI's turns now? | TOOL | TOOL-080 |
| What is entry 31's read fault, and is there a fix? | DDR3 | DDR3-006 |
| In what unit do the port's SDL ticks count? | TOOL | TOOL-081 |
| Can a sweep start from an earlier build's placement? | TOOL | TOOL-082 |
| Are a clock's hold failures and the picture acceptable, and how is an image accepted? | TOOL | TOOL-083 |
| Can the fabric scale and colour an 8-bit page instead of the A25 drawing 32 bits? | VIDEO | VIDEO-004 |
| Why did the Gowin control miss PCLK timing? | TOOL | TOOL-028 |
| Which sources and licenses constrain reuse? | PROV | PROV-001 |

---

## 4. Fast lookup index

```yaml
DEV-001: "Target is GW5AST-LV138PG484AC1/I0 revision C with the hard AE350/A25 subsystem"
DEV-002: "Arora V registers have only rising-edge primitives; each CLS's clock can be set to either edge, which Gowin's flow uses for a falling-edge register"
BRD-001: "Two Hynix H5TQ4G63EFR-RDC x16 devices form a 1 GiB x32 onboard DDR3 array"
BRD-002: "The board is powered from the host PC's 5 V over the USB-C OTG port; the 4.2 V and 4.5 V battery pack is retired, so supply is no longer a variable between sessions"
SDR-001: "The dock module holds 64 MiB in two 32 MiB dies; TinyNES's controller addresses 32 MiB and TinyGBA's addresses all 64 MiB by selecting the die from cpu_addr[25], which that project verified on the board, so the limit is the controller and not the board; at 16 bits and 60-67 MHz it is about 0.13 to 0.20 GB/s, far below the DDR3's 3.2"
DDR3-001: "Hardware-proven vendor configuration is x32 DDR3-800 with a 256-bit port at 100 MHz"
DDR3-002: "The native-port address counts 32-bit words; BL8 commands advance by eight and span the 1 GiB array"
DDR3-003: "Current Gowin DDR3 output is encrypted RTL plus a post-PnR simulation model; the current open backend cannot import it as a routed black box"
AE350-001: "Reset is 0x80000000; cacheable main memory is on the 64-bit RAM AHB port and EXTS is at 0xe8000000"
AE350-002: "The A25 runs at 750 MHz in the qualified sibling designs, with 32 KiB instruction and data caches and a 75 MHz fabric bus"
AE350-003: "Tang-PSX measured about 570 core cycles for a DDR3 D-cache miss through its proven path"
AE350-004: "TinyVCMI's open path measures 437.3 core cycles for a dependent DDR3 miss over 4 MiB (about 583 ns), 154.4 per streamed line and 180.2 per stored line with write-back, against Tang-PSX's 570, 552 and 637; the first image measured 503.0, 477.2 and 662.6"
AE350-005: "The AE350 system drives GP_INT all zero and decodes no PLIC, so no fabric event interrupts the A25; the hard macro's PLMT at 0xE6000000 counts at 75 MHz and its machine timer interrupt works (entry 52), and a program must not leave it armed for the boot ROM"
AE350-006: "A25 drawing per 1280x720 pixel with the raster on: a 32-bit fill 29.2 cycles (36.0 ms a screen, 27.8 fps), a copy 118.4, an 8-bit expand 59.6, an alpha blend 152.4, a 2x scale 56.6, against 3.0 for a fill from L1; reads are now the expensive half (first image: fill 92.3, 8.8 fps)"
AE350-007: "The A25's DDR3 store cost is per line, not per store: 180.4 cycles per 32-byte line for eight stores and 180.0 for one with the video off, 234.4 with the 720p raster scanning, and 175.0 to read a line, so a cached line costs about its fill (first image: 738.0 and 513.3)"
AE350-008: "Gathering a cache line's four doublewords into one 256-bit masked DDR3 write bought only 11 per cent, 738.0 to 654.8 cycles per line, because the 501.7-cycle fill it cannot reach dominates the four ~60-cycle transfers it merges (AE350-009); it also cost about 11 MHz of bus_clk, leaving 1 seed of 16 closing, so it was reverted"
AE350-009: "Posted write-backs overlap at 15.7 cycles a transfer in an eviction stream against 39.9 for one uncached store; a full line costs 187.1 cached and 319.9 with the D-cache off, so bypassing the cache no longer pays (first image: one transfer at 59.9 cycles, never more than one outstanding)"
AE350-011: "The A25 completes an atomic only on a line already in its D-cache: an AMO on a line that is not there, or any AMO with the D-cache off, never returns, and LR on such a line does not allocate it so every SC after it fails; programs are therefore built without the A extension, every atomic going through firmware/rt/atomic.c, verified on evicted lines at 20 to 30 cycles a call"
AE350-012: "A fence that orders writes costs 3 to 8 cycles alone but 1,170 to 1,500 after any load or store, DDR3 or block RAM; GCC puts such fences around every seq_cst and release atomic load and store, so those cost about 1,200 to 1,500 cycles, while firmware/rt/atomic.c uses compiler barriers and its read-modify-writes cost 20 to 30"
AE350-013: "The A25 has a working FPU (F and D, results equal to soft-float, 2.4 to 31.6 times faster), but an fscsr, fsrm or fsflags fed by a register loaded one or two instructions before writes the load's address instead; fcsr survives into the next program"
AE350-010: "The A25's memory attributes are not programmable from firmware: no region or attribute CSR, no cbo instructions, the frame buffer cached as ordinary DDR3 is; turning the D-cache off around a pass is now slower, 319.9 against 187.1 cycles a line for a store-only pass and 1,020.0 against 881.8 for a copy, so the D-cache stays on"
VIDEO-001: "TinyNES and TinyGBC use SDRAM-backed framebuffers and FPGA HDMI scanout in the open flow"
VIDEO-002: "MiSTer-VCMI supports 800x600 and states that VCMI needs at least 800x600"
VIDEO-003: "TinyVCMI shows 1280x720p60 on HDMI from a 32-bit DDR3 frame buffer: 3,601 frames and flips in 60 s with LATE 0, a correct picture by the user's eye, and a full-frame fill costing the A25 105 ms"
INPUT-001: "The Logitech K950 supplies an 8-byte boot-keyboard report and the M750 a 4-byte boot-mouse report"
INPUT-002: "TinyTang sends live mouse frames as command 0x16 and BLE keyboard state as command 0x17"
PROT-003: "Core-link frames are 0xAA, a big-endian length counting the type byte, then the payload, up to 2047 bytes; 0x16 is six bytes and 0x17 seven, and the link negotiates 10, then 5, then 2 Mbaud"
PROT-001: "TinyNES/TinyGBC load AE350 ELF-derived images through a checked UART protocol and then enter TinyTang link mode"
PROT-002: "The card's one desktop core is /root/cores/console138k/tinytang.bin (4,558,518 bytes), answering core ID 0x54; the -lora and -abi16-open builds are gone and the operator reports the LoRa split resolved, so tinytang.bin is the image to restore"
PROT-004: "In 2-wire mode TinyTang tangloads the card's tinyvcmi.bin (seed 8 of build/ae350/e1), the probe trains and hands over through fpgapipe, and load_ae350.py --tinytang runs programs at 187 KB/s; ae350run runs TinyVCMI's programs from TinyTang 6519c3e, and from c46548b anywhere in its DDR3 to 0x7fff0000; a 5 Mbaud image is trained and handed over at 2 Mbaud and UART1 moved to 5 Mbaud after (tools/tang_vcmi_up.sh)"
PROT-005: "TinyTang 44353b6's card file service answers TinyVCMI FILE READ, STAT and LIST lines with a TVF1 header and data in the TNL1 protocol; card_test read H3bitmap.lod's table and entries byte-exact and its first MiB at 240 KB/s, 121 ms from the cache"
PROT-006: "The desk layer's emulator ran with interrupts off, overflowing UART1's receive FIFO (taken as 32 bytes) at 2 Mbaud and losing the A25's bytes; 44353b6 holds the scheduler instead, counts overflows and refuses a damaged file request; at 5 Mbaud about one request in 130 still overflowed until the A25 spaced its bytes 10 us apart, after which 2,400 requests lost none"
PROT-007: "The core's bus clock must be at least eight times the link's baud rate, a precondition on the core image; at TinyVCMI's 75 MHz bus_clk that makes 5 Mbaud (15x) the ceiling, since 10 Mbaud is 7.5x and needs bus_clk at or above 80 MHz, and the 10 Mbaud image loaded on 2026-11-28 delivered nothing"
VCMI-001: "MiSTer-VCMI pins VCMI 1.7.5 at commit 6901839ae9760dfcd1d5ff2c4aa4ef6968fee752"
VCMI-002: "The MiSTer port measured roughly 100-115 MB resident at 800x600, so 64 MiB is not a qualified full-engine target"
VCMI-003: "Single-player VCMI 1.7.5 runs the client and local server over an in-memory InternalConnection; TCP exists only for multiplayer, and boost::asio::io_context is the event loop"
VCMI-004: "VCMI draws into a streaming ARGB8888 texture through a persistent screen surface that aliases its pixels and is updated in place, and presents with RenderCopy and RenderPresent; TinyVCMI makes that texture the shown page so the copy is skipped, 183.4 to 57.1 ms for a full redraw and 3.05 ms for a small update"
VCMI-005: "VCMI 1.7.5 uses 14 std::thread sites in 13 files, oneTBB in 26, boost::filesystem in 92, 260 distinct SDL_ symbols, and double or float in most of client and lib; Boost.Locale and Boost.DateTime appear in one file each"
TOOL-001: "The current open flow supports the AE350 and SDR SDRAM design but not the complete Gowin DDR3 PHY/controller netlist"
TOOL-002: "Yosys declares all required PHY cells; the GW5AST backend places and routes static IODELAY, CLKDIV, the bottom-left DDRDLL with LOCK, and the DQS, OSER8_MEM and IDES8_MEM of all four lanes, and all of them pack to the vendor's fuses, but only in-process because the DDR3-bank guard refuses any image with a bank 6/7 pad"
TOOL-003: "DDRDLL is a two-cell macro: ports in the column-1 tile, configuration fuses in the corner, LOCK on a dedicated row-99 escape now modelled as a fuse-free node, CLKIN from CLK0 (feature 5) or HCLK lane n (features 21 and 4-n); open flow covers the bottom-left master only"
TOOL-004: "DDRDLL STEP read zero in every isolated image, open-flow and vendor, all of which clocked the DLL from CLK0; clocked from its CLKDIV's HCLK lane inside the PHY it reads 0x2c (TOOL-018)"
TOOL-005: "The hardware-proven vendor controller drives STOP with the inverse of PLL lock, UPDNCNTL from its 50 MHz init FSM, clocks the DLL from its single CLKDIV's HCLK lane 0, and feeds STEP to four DQS blocks with no path back into the DLL"
TOOL-006: "DQS, OSER8_MEM and IDES8_MEM form one lane complex: TCLK, ICLK, WADDR and RADDR take only their lane DQS's outputs, so the internal connections must be modelled, not measured as fabric wires"
TOOL-007: "The DQS control and status side is tile (81,5): 24 inputs and 13 outputs named, three outputs by route inference; FCLK is an HCLK-lane sink selected by table 58 at (72,0), and DQSIN arrives fuse-free from the pad tile"
TOOL-008: "Every DQS configuration fuse, parameters and FCLK lane, is in longfuses table 58 of the byte group's config tile, (72,0) for lane 0; the packer writes it by table key"
TOOL-009: "Lane 0's OSER8_MEM and IDES8_MEM sit on IOLOGIC A/B of cells (68..79,0); their memory-mode pins are hard-wired and their configuration is named IOLOGIC attributes"
TOOL-010: "A complete DQ pad's IOLOGIC is the union of its serializers plus three IODELAY fuses; IO standard touches only IOB and the BANK table"
TOOL-011: "Lanes 1 to 3 have byte groups (99,0), (90,0) and (63,0) and DQS sites (99,0), (90,0) and (81,6); every site moves lane 0's 24 input wires"
TOOL-012: "Lanes 1 to 3 share lane 0's 24-input and 13-output DQS map, table-58 keys, memory-serializer attributes and bit order"
TOOL-013: "Under ddr_context the open packer's bank 6/7 IOB and BANK fuses now equal the vendor's on every measured SSTL lane and bank-7 shape, including unused-pin DRIVE=8 against the fork's D108 rule and an is_mipi call bug corrected; the full bank 7 is unplaced"
TOOL-014: "A plain OSER8 configures only its own IOLOGIC side on this die; with that modelled, the whole controller's pad set packs to the vendor's fuses in DQS, IOLOGIC, IOB and BANK"
TOOL-015: "A DDR3 context is declared only by gowin_pack --ddr3-context with a 72-ball manifest; each bank 6/7 pad must be a listed ball at SSTL15/SSTL15D, BANK_VCCIO=1.5, PULL_MODE=NONE, DRIVE=8 on outputs, nothing else"
TOOL-016: "The open-flow image of the whole DDR3 pad set, written with --ddr3-context, equals the vendor build on all 306 DDR3 tables, the DDRDLL's four unattributed vendor defaults included"
TOOL-017: "DDR3 lane serializers take FCLK from all four HCLK lanes; lanes 1 and 3 are FCLKSEL0/4/5/6/7 sets the open model now writes, with lane-1/3 FCLK pips on the lane cells"
TOOL-018: "An open-flow DDR3 PHY image equal to its vendor build on all 306 tables ran on the board beside the vendor control: PLL lock, DLL LOCK, STEP 0x2c in both, with the device held in reset"
TOOL-019: "The vendor PHY waits 16384 clocks after DLL LOCK, updates the DLL under HOLD, then resets CLKDIV and lanes with the memory clock stopped through the PLL's ENCLK, a routed pin at (27,4) B4/B6 the open flow now models"
TOOL-020: "The open-flow DDR3 PHY initializes the device and reads its MPR pattern on all 32 DQ, every cycle, at every RCLKSEL, with live read-delay edges; its lower edges sit 4 to 10 steps from the vendor build's"
TOOL-021: "The open-flow DDR3 PHY writes a pattern to the device and reads it back on all 32 DQ at almost every WSTEP without write leveling; per-bit word framing can come up misaligned at first start-up"
TOOL-022: "Per-bit CALIB, grouped READ gating and signed read-delay sweeps qualify all lanes across 8 banks, 6 rows and 7 patterns; raw whole-byte rotation still needs controller normalization"
TOOL-023: "With the READ gate at memory-clock offset 0 the read word frame moves once per interruption, uniformly in all four lanes; TOOL-026 shows the move is set by the gate offset"
TOOL-024: "RBURST edges do not mark each burst: over 2^16 PCLK of a stream the edges are 0 to 163 per lane against about 8192 expected; the proven controller samples RBURST as a level (TOOL-033)"
TOOL-025: "Upstream LiteDRAM GW5A DDR3 uses only primitives the fork supports and synthesises cleanly, but nextpnr rejects its generated clocks, its differential CST form and its OSER8 FCLK routing"
TOOL-026: "The READ gate's memory-clock offset k sets the frame move per read gap, 2 beats per clock; at read delay 1 with k = 2 or 3 the stream frame never moves"
TOOL-027: "Single closed-page READs to sixteen pattern rows pass at no gate position; at the stream-stable one the right burst is whole in 12.5% of READs, 7 PCLK after the command"
TOOL-028: "GowinSynthesis packs two-flop setting synchronizers into counter-addressed LUT-RAM shift registers unless syn_srlstyle = registers, which cost the Gowin control PCLK timing"
TOOL-029: "A single read burst straddles two captured words: cycle 11 with slips 0,0,0,4 in a raw capture, and a runtime per-lane beat slip lifts the best-position pass rate from 5.5% to 25.4%"
TOOL-032: "The controller did not route because its build reused the write image's constraints, whose INS_LOC cells and clock nets it does not have; the bank-7 FCLK pip exists"
TOOL-033: "The proven controller drives READ, RCLKSEL and HOLD per lane, gates each READ with the same four-clock window as ours selected by a per-lane read_i, and trains it on an RBURST level; it takes read data only on cycles whose registered RVALID is high"
TOOL-034: "Isolated READs: each lane holds its own READ's burst in at most about 51% of READs at any per-lane gate and RCLKSEL, in both builds, valid on two PCLK of every three"
TOOL-035: "With RVALID-held capture a lane returns 100% of isolated READs' own bursts at its own setting, but the right setting is fixed per FPGA load and changes from load to load"
TOOL-036: "The proven controller accepts a lane only with exactly one RVALID cycle and one RBURST pulse per READ over 29 groups of four READs, sweeping RCLKSEL then the gate per lane"
TOOL-037: "Training reaches the vendor's one-RVALID-and-one-RBURST-per-READ state on two lanes per load, but in it the RVALID word is often an older READ's clean burst"
TOOL-038: "In the vendor's read-calibration state no lane delivers its burst a fixed 1 to 8 READs back; which READs succeed is set by the READ sequence, identically on every trained lane"
TOOL-039: "A trained lane's word has one memory-clock slot copied from the next; two IDES8_MEM CALIB pulses at the trained setting make every trained lane's bursts whole, as the proven controller's CALIB-in-the-search implies"
TOOL-040: "RMOVE stops moving the read delay at the top of its range, 44 to 68 steps above each lane's lower edge; a vendor-style search with CALIB and a data check trains lanes whole, centred they read 100%, but about one lane per load"
TOOL-041: "The proven controller loads the read tap from DLL STEP and moves every lane to tap 4 with STEP - 4 RDIR = 1 pulses before read calibration; RDIR = 1 lowers the tap, so TOOL-040's top is tap 0; the tap-4 start and a READ period of 8 do not train more lanes"
TOOL-042: "With HOLD on every unconfigured lane while its gate and RCLKSEL change, as the proven controller does, all four lanes train in every load to repeatable settings and return 100% of isolated READs' own bursts"
TOOL-043: "Trained lanes hand over each READ's burst at one fixed PCLK on all four lanes; with a trained write alignment every isolated random READ over 8 banks x 16 rows x 128 bursts returns its address's own data"
TOOL-044: "The heap placer's default per-cell attempt budget overflowed signed 32-bit arithmetic above 46,340 cells; 64-bit arithmetic lets the 48,302-cell hardware-training image place and route without relaxing legality"
TOOL-045: "The stream's frame moving during the sequencer's fixed-target per-pin framing split lanes' pins; framed against pin 0 and checked, the image's own training trains all four lanes and passes every READ check in five of five loads"
TOOL-046: "The controller image trains itself, hands over and tests the whole 1 GiB at 111.62 MHz: four of six read loads clean over about 85 GiB each, two failing on lane 1 at up to 3e-6 of words"
TOOL-047: "LiteDRAM's controller logic closes 77.9 MHz in the open flow and 90.0 MHz in Gowin's against this PHY's 100 MHz, and its buffered command mode returns a port's reads out of order"
TOOL-048: "Under the controller's test every lane reads cleanly 20 taps either side of its trained centre; writes run untrained at WSTEP 0, whose upper edges are 16 to 80; failures fall load by load from a cold start, on lane 1 above all"
TOOL-049: "Leveled write strobes still failed cold as before; the image rebuilt with test diagnostics, the PHY and controller unchanged, failed no word in four cold loads, so the failures follow the placement"
TOOL-050: "nextpnr's Gowin timing model has no arcs for IDES8_MEM, OSER8, OSER8_MEM or DQS, so no path between them and the fabric is timed for setup or hold; Gowin's timing puts every such crossing inside half a PCLK, but the retimed controller image does not train on the board (TOOL-051)"
TOOL-051: "synth_gowin builds a falling-edge register with an absorbed synchronous set or reset and enable as a rising-edge DFFSE or DFFRE clocked by a LUT1 inverter of pclk on fabric routing; 25 of the controller's boundary registers, the command bits among them, were built so; as instantiated DFFN and DFFNS the image trains, but its controller fails every word"
TOOL-052: "Capturing the deserializers' words and RVALID on PCLK's falling edge breaks the controller's reads; registering only the outbound side is the qualified boundary, now the design, eight loads clean across two cold starts against the old image failing three of eight"
TOOL-053: "One-wire mode reaches this project's images directly: the .fs over JTAG on FT2232 interface 0, and the FPGA UART on /dev/ttyUSB1 at 2 Mbaud answering AA 00 01 01 with core ID 0x56"
TOOL-054: "The memory test's gen() was linear in the address, 32 of 256 bits apart for adjacent addresses and about 4 bits a byte between its two write patterns, so a returned word could not be attributed to an address; an adder in the fold fixes it and the probe replicates the RTL exactly"
TOOL-055: "wpass_now compares the training's own patterns on all four lanes over more than 100 READs, with dm held low and the test in reset, so the write-alignment search tests neither the write mask nor the test's data; on the board paced writes and reads are whole (1,203,340 of 1,203,340), and the fill sweep that gave 59.60% at WSTEP 8 tried only the b 0 alignments 0, 8, 16, 32 and 48 -- at the trained d 1 b 2 it reads back whole, so no WSTEP sweep at b 0 shows the fill's ceiling (TOOL-057)"
TOOL-056: "At WRITE alignment d 1 b 0 a per-burst fill reads back with its burst index displaced -- 609 of 1024 READs own, 259 of 415 failures differing in one burst bit (3, 4 and 5 at 171, 60 and 25), nearest class plus or minus 8 bursts for 173 -- and at the trained d 1 b 2 the same fill reads back 1024 of 1024, so the displacement is a two-beat data slip and not a column address fault (TOOL-057); a row written with one pattern cannot see per-burst faults at all, and at 8 PCLK the random reads are marginal as well (4.09% against 59.7%)"
TOOL-057: "A per-burst fill at the trained WRITE alignment d 1 b 2 reads back 1024 of 1024 own on all four lanes at paces 0, 1, 4, 16, 63 and 255 -- one burst per PCLK through one per 2.56 us -- while d 1 b 0 gives 609 of 1024 at pace 0 and 0 at every pace above it, with the paced logs byte-identical to one another"
TOOL-058: "On the seed-6 doubled-write image the write mask suppresses correctly -- the one suppressed byte of 32 holds the first write's pattern -- while the test fails 0.45 and 0.14 per cent of words on lanes 1 and 2, read-side (six of eight logged failures re-read right), at lane 1 beat 2 / DQ 9 and 11 and lane 2 beat 6 / DQ 23; the qualified image eb59ee08, same board and session, runs 21 passes clean, and only read offset 7 of 7 to 9 works at all"
TOOL-059: "The controller test's read failures belong to the doubled write: with command 0x3C 0x50 + m selecting the test's variables, one write per word cuts the failing share from about 31 and 37 per cent on two lanes to about 1.1 per cent on every lane, while switching the address fold back to linear changes nothing separable; a residual ~1.1 per cent remains with one write on that placement, and a placement that closes 106.19 MHz can fail every word on every lane at read offsets 6 to 9"
TOOL-060: "The gap netlist places three of six seeds at 102.48, 100.63 and 101.72 MHz but its write-alignment search reports error 3 at 390 trials with no alignment and 3 CALIB pulses a lane on three placements, while the netlist before the gap trains d 1 b 2 in 422 trials with 7 pulses on two of its three placements and fails in the same way on the third; the training module is byte-identical and the added gap logic is inert during training, so this is placement, not the gap"
TOOL-061: "Route delay across the untimed DDR3 I/O boundary does not separate placements that train: the one failing placement of the pre-gap netlist is worse than both passing ones by 27 to 42 per cent at the median, but the other failing placement sits between them, measured over 512 inbound crossings a placement"
TOOL-062: "A gap placement that fails training returns a coherent wrong word -- all four lanes holding one valid address-data rotation, pins agreeing -- while the fill's 30-pattern address data maps 16,384 locations onto 30 patterns, 512 of them producing that word, so the source cannot be named and a wrong burst matches about one time in thirty"
TOOL-063: "error 3 is the write-alignment search failing and not framing, the per-lane CALIB count is the search's lock latency rather than framing pulses, and wr_core's framing header describes a first-pin reference that the code does not implement, pin 0 being the unconditional reference and tgt_w never read"
TOOL-064: "The gap netlist fails training identically on five placements, but the pre-gap netlist fails the same way at seed 18 while training at seed 25, so the identical numbers mark a failing write-alignment search and not one netlist's synthesis; trained 0 of 5 against 2 of 4 is too small a sample to blame synthesis, and an equal seed is not an equal placement"
TOOL-065: "The fork's chipdb has timing for LUT4 and none for LUT1 to LUT3, so no path through one is timed; with them rewritten as LUT4 the baseline closes pclk at 52.7 to 59.8 MHz, not 100 to 108, ddr3_ctl 7.49 ns and ddr3_bist 6.70 ns too slow, dfi_phy and the boundary clean"
TOOL-066: "Failing placements fail bit-identically on every load, and the linear test data names the fault: seed 2 drives A5 high on the first column-2 READ after a bank change, B1 seed 1 corrupts A7, A11 and A14"
TOOL-067: "Not the cause or the cure: boundary delays, boundary pinning, the bitstream's encoding of nextpnr's intent, LUT RAM, an 8 ns target (bit-identical image); 3 of 8 baseline placements clean, B1 0 of 5"
DDR3-004: "e-karge/gowin-ddr3 runs this board's DDR3 in an open flow in DLL-off mode at up to 200 MT/s with ODDR/IDDR and DQS ignored on reads, tested over 4 to 16 MB, a slower fallback, not evidence about 800 MT/s"
DDR3-005: "Open-flow DDR3 with an open controller has run on Lattice ECP5 (LiteDRAM, Project Trellis) since about 2020; on Gowin no public open-flow DDR3 using the hard DQS, OSER8_MEM and IDES8_MEM primitives or reaching DDR3-800 was found as of 2026-11-24, which this project now does"
TOOL-068: "A READ two PCLK after a READ comes back as the bus between two bursts; one PCLK apart or three or more read whole, so ddr3_ctl never issues that spacing and tb_ctrl checks it"
TOOL-069: "synth_gowin merges identical behavioural flops whatever their keep or syn_preserve attribute -- seven copies of ctrl_own came out as one, dq_r folded into dq_ra, rd_align's rot_pat_r into 8 flops -- while instantiated Gowin DFF primitives with keep survive"
TOOL-070: "The fork's chipdb generator writes the LUT RAM data-input setup arc as DI[n with no closing bracket, naming no port, so nextpnr never times a path into RAM16SDP4 data inputs; tools/nextpnr_arcs.sh builds a chipdb with it and the LUT1 to LUT3 arcs, byte-identical otherwise"
TOOL-071: "At 24 per cent utilisation the heap placer's strict legaliser gave up on up to five seeds of seven, rip-up thrash among the 256-bit flop paths at the DDR3 I/O; --placer-heap-beta 0.7 placed them, 0.6 was slower and still refused one, and --placer-heap-no-ctrl-set did not help"
TOOL-072: "With every path timed (TOOL-070), abc9 -W 3000 -D 9000 and placement density 0.7 closed pclk at 100.25 MHz on one seed of seventeen, median 93.11 MHz and standard deviation 3.30 MHz; the image reproduces byte for byte and ran clean from a cold start"
TOOL-073: "nextpnr times a DFFCE's asynchronous CLEAR as a 1.43 ns arc to Q, so an asynchronously reset register puts its reset source at the head of every path through it; the AE350 system's bus_clk went from 68.92 MHz to 82.73 to 95.22 MHz with synchronous resets"
TOOL-074: "Only one CLKDIV-derived clock reaches the global network (the fork's single CLKDIV entry, TinyNES DEV-017): with the DDR3's pclk and a CLKDIV pixel clock, the second got none of its sinks, and the router's final error named unrelated HDMI arcs"
TOOL-075: "PLL_L[0] and PLL_R[0] CLKOUT0 route globally, no CLKOUT1 does, and PLL_R[3] reached it from neither; the pixel clock from hdmi_pll's CLKOUT0 on general routing timed 91.9 to 107.2 MHz and showed a correct picture"
TOOL-076: "The xPack toolchain is single-threaded; GCC 15.2.0 rebuilt with POSIX threads on a private newlib sysroot, over firmware/rt/pthread.c's cooperative threads, runs every C++ thread facility VCMI uses on the A25; crtbegin.o must precede every object for the unwinder"
TOOL-077: "zlib, minizip-ng, libsquish, Boost 1.90 (without Locale) and oneTBB 2022.3 build and run on the A25 with the threaded toolchain, given firmware/rt's POSIX supplements, a forced Boost platform, atomics declared always lock-free (true on one hart) and a four-place oneTBB patch"
TOOL-079: "VCMI on the A25 waits on the card while loading (86%) and in the AI's first turns (95%), spends its drawing in SDL blits (battle 16 fps, 57% Blit1to4), and its AI computation is under 0.2%; profiled at 1 kHz from the PLMT timer"
TOOL-080: "Keyed by path with STATs kept and 384 MiB of blocks, the card cache cut VCMI's start and first map from 253 MB to 28 MB and 734 s to 153 s; the AI's turns, about a minute each, are now bound by drawing (card 6%, AI 3%)"
TOOL-078: "VCMI 1.7.5 builds static with MiSTer's options and reaches its main menu on HDMI in about 12 minutes, given int32_t as int in the toolchain, its own code-page converter and event loop, /card and /ram directories, video-only SDL and 8 MiB thread stacks"
TOOL-031: "LiteDRAM's control layer alone generates, synthesises and places in the open flow at ~1% of the LUTs, with none of TOOL-025's three gaps"
TOOL-030: "Closed-page scatter READs do not reach the read capture in the open or the vendor build of the same RTL; no cadence, gate position or shared RCLKSEL recovers them, and failing READs return other rows' patterns"
DDR3-006: "Entry 31's read fault is ctrl_glue's 0x3C 0x50 hand-over switching sel_x while the memory test's reads are still in ddr3_ctl, which leaves ddr3_arb's tags out of step; harmless while only the CPU reads, fatal once the video does; TinyExult's copy drains them first and this one does not"
TOOL-081: "SDL_GetTicks64 returns microseconds where SDL counts milliseconds, so a program measuring time in ticks sees a thousandth of the interval; Exult ran ten times too fast on TinyExult's port until it was corrected"
TOOL-082: "nextpnr restores each cell's bel from NEXTPNR_BEL and never moves it, so a netlist can start from an earlier build's placement: 13 s against 1,381 s, byte-identical when nothing changed, with a patched placer for partially bound clusters; placement is preserved but the seed's routing still varies"
TOOL-083: "A clock on general routing fails on some placements and a hold count predicts nothing, so an image is accepted by closing every clock and passing a board gate that checks picture and audio, then the operator's eye and ear"
VIDEO-004: "An 8-bit indexed page that the fabric scales and colours costs the A25 a byte a pixel, 230 KB a frame at 640x360 against 3.6 MB for 32 bits, and a palette rotation 256 writes; it is the architecture behind TinyExult's speed-up, with the block RAMs launched from falling-edge registers and no_rw_check"
PROV-001: "Reuse source and interface ideas with their original license boundaries and attribution intact"
```

---

## 5. Established records

```yaml
- record_id: DEV-001
  topic_id: DEV
  title: "TinyVCMI target device"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "The project target is GW5AST-LV138PG484AC1/I0, device revision C. The GW5AST contains the hard AE350 subsystem used by the sibling TinyNES, TinyGBC and Tang-PSX designs."
  consequence: "Every bitstream, primitive model, constraint and timing result used by TinyVCMI must name the 138K PG484 revision-C target; results for a GW5AST-138B or another package are reference evidence, not an interchangeable artifact."
  sources:
    - "TinyVCMI commit e1b7e01, .ai/core.md: Build Environment"
    - "TinyNES commit 0a1ba9e, fpga/ae350_soc/ae350_soc.sv and tools/build_ae350_soc.sh"
    - "Tang-PSX commit 61974ca, .ai/core-reference.md DEV-001 and DEV-002"
  verification: "The target is the active project directive and is the same device named by the hardware-proven sibling images."

- record_id: DEV-002
  topic_id: DEV
  title: "Arora V falling-edge registers"
  status: VERIFIED
  verified_date: 2026-10-28
  statement: "Gowin UG303 (Arora V CFU User Guide, 1.0E) gives two registers per CLS whose clock can be configured as rising or falling edge, CE and CLK being shared by a CLS's registers, and lists only the rising-edge primitives DFFSE, DFFRE, DFFPE and DFFCE, noting that two nets through an inverter cannot share a CLS; Gowin EDA 1.9.11.03's GW5A simulation library has no DFFN. Gowin's timing of its own build reports falling-edge registers written in RTL as endpoints latched on the clock's falling edge."
  consequence: "A falling-edge register on this die is a rising-edge register in a CLS whose clock polarity is inverted, the polarity shared by both of that CLS's registers. Gowin's flow reaches it from RTL through a LUT1 on the clock that its packer absorbs. The open flow reaches it through Yosys's DFFN family, which the nextpnr fork places; a LUT1 on a clock net is not absorbed there and stays a fabric-routed clock (TOOL-051)."
  sources:
    - "Gowin UG303-1.0E Arora V Configurable Function Unit (CFU) User Guide, 2.1.2 REG and 3.4 FF, in Gowin EDA 1.9.11.03 IDE/doc/EN"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v: DFF modules"
    - "TinyVCMI build/ddr3_ctrl/vendor_bnd timing report, generated by a Gowin build with report_timing -fall_to_clock"
  verification: "Read from the guide and the library; the falling-edge endpoints from Gowin's report on 2026-10-28. That the open flow's DFFN sets the same CLS polarity fuse as Gowin's is inferred from DFFN cells working on the board, such as wr_core's RBURST sampling, not compared fuse by fuse."

- record_id: BRD-001
  topic_id: BRD
  title: "The onboard DDR3 array is 1 GiB with a 32-bit data bus"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "The Tang Console 138K SOM fits two Hynix H5TQ4G63EFR-RDC 4-Gbit x16 DDR3 devices on one address and command bus with separate data lanes, forming DQ[31:0], DQS[3:0] and DM[3:0] for 1 GiB total capacity."
  consequence: "The board has enough physical capacity for the measured VCMI working set. Capacity is not the blocking question; an open controller, PHY integration, timing model, placement, routing and hardware qualification are."
  sources:
    - "Tang-PSX commit 61974ca, .ai/core-reference.md BRD-001 and BRD-002"
    - "Tang-PSX commit 61974ca, gateware/gowin_ddr3.py: ddram32_io"
    - "Hynix H5TQ4G63EFR datasheet: organization and x16 interface"
  verification: "Tang-PSX records 232 full-array passes with zero errors and an AE350 walking-address test across 1 GiB. Revised 2026-11-25 (core-log entry 17): TinyVCMI's A25 wrote and read back every word from 0x40100000 to 0x7fff0000, 1,022 MiB, with a hashed address pattern and its inverse under two seeds, cached, through its own open-flow controller, with no failure on two runs (firmware/apps/ddr3_test); its fabric controller test had already covered the whole 1 GiB (core-log entries 11 to 14)."

- record_id: BRD-002
  topic_id: BRD
  title: "The board runs from the host's 5 V over USB-C OTG"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "On 2026-10-30 the Tang Console 138K was powered for the whole session from the host PC's 5 V through the USB-C OTG port, and the operator reports that the 4.2 V and 4.5 V battery pack is no longer in use."
  consequence: "The supply is no longer a variable between board sessions: earlier results were qualified against either hub USB or a battery pack, and from this date they are one source. The cooldown before a load remains a variable, since it sets how cold the FPGA and the DDR3 devices are, and entries 73 to 79 show a cold start can fail where a warm one passes."
  sources:
    - "Operator report to the agent, 2026-10-30, in this project's session"
    - "TinyVCMI .ai/core-log.md entries 80, 81 and 87"
  verification: "Stated by the operator who owns the board and confirmed by this session's enumeration, where the Tang appeared on Bus 001 behind the host's hub as ffff:5454 with no battery attached. Not measured electrically: no rail voltage was recorded."

- record_id: SDR-001
  topic_id: SDR
  title: "The fitted SDR SDRAM module holds 64 MiB in two 32 MiB dies; the controller decides how much of it is addressable"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "TinyNES drives one 16-bit W9825G6KH-6-compatible SDR SDRAM window at 0x40000000 through the dock connector and addresses 32 MiB with its own controller, which has never selected the second device. The fitted hardware is two 32 MiB dies for 64 MiB, and a sibling project does address both: TinyGBA's controller (nand2mario's sdram_gba.v) drives a single SDRAM_nCS from cpu_addr[25], with the comment that both 32 MB chips are needed because a GBA cartridge is already 32 MB, and that project records 64 MiB verified on the board with both dies across all sixteen test patterns."
  consequence: "64 MiB is real, proven capacity of the dock module, so the limit is the controller and not the board: a project wanting more than 32 MiB must port or adapt a controller that selects the second die, as TinyGBA did. TinyVCMI's own lineage is TinyNES's controller and therefore still addresses 32 MiB. Even the full 64 MiB stays below the measured MiSTer-VCMI resident footprint in VCMI-002, and it is DRAM: 16 bits at the 60-67 MHz these controllers use is about 0.13 to 0.20 GB/s, against the onboard DDR3's 3.2 GB/s (BRD-001), at a measured cost of about 620 cycles a 32-byte line missing into it. It is a simpler controller and a separate bus, not a faster pool."
  sources:
    - "TinyNES commit 0a1ba9e, README.md: AE350 system: boot ROM, RAM and C firmware; fpga/ae350_soc/ahb_sdram.sv and ae350_soc.cst"
    - "TinyGBA fpga/gba/src/memory/sdram_gba.v (nand2mario, 2024.7): the header comment on both 32 MB chips, and 'cmd <= {cpu_addr[25], CMD_BankActivate}; // addr[25] selects chip' at the bank-activate and read/write paths"
    - "TinyGBA README.md: 'SDRAM. Verified good on the board: 64 MiB, both dies, all sixteen patterns. See core-reference.md BRD-006.'"
    - "TinyCreature README.md: the J9 module has two 32 MiB chips but that project's controller addresses one because the second chip-select was not identified; the separate J10 32 MiB bus remains a plan"
  verification: "Revised 2026-11-28 (core-log entry 55). The earlier version of this record was INFERRED and said the second device 'has never been enabled'; that is true only of TinyNES's controller. Read directly from TinyGBA's sdram_gba.v, which selects the die from address bit 25 on a single chip select, and from TinyGBA's README, which reports 64 MiB verified on the board with both dies. TinyVCMI has not run a 64 MiB SDR controller itself, so the 64 MiB figure is TinyGBA's board evidence and not this project's."

- record_id: DDR3-001
  topic_id: DDR3
  title: "Hardware-proven x32 DDR3 controller configuration"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "Tang-PSX qualified a Gowin DDR3 controller at a 400 MHz memory clock (800 MT/s), 1:4 ratio, x32 bus, x16 DRAM devices, one rank, 15 row bits, 10 column bits, BL8, CL6 and CWL5. Its user port is 256 bits wide at 100 MHz."
  consequence: "These settings and the corresponding board pin map are the behavioral reference for an open-flow implementation. They do not make the encrypted Gowin implementation usable by the open flow and are not a substitute for independently checking every DDR3 timing parameter."
  sources:
    - "Tang-PSX commit 61974ca, .ai/core-reference.md DDR3-001"
    - "Tang-PSX commit 61974ca, gateware/ddr3_vendor/ddr3_ip.tcl and ddr3_memory_interface.ipc"
    - "Sipeed TangMega-138K-example commit 06e7d8b118d345915ab6f257b7c22226f81575cd, ddr_memory design"
  verification: "The sibling record reports 232 full-array passes and subsequent AE350 tests. This verifies the board and configuration, not an open controller."

- record_id: DDR3-002
  topic_id: DDR3
  title: "Gowin DDR3 native-port protocol and address units"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "The proven controller uses command 000 for writes and 001 for reads; a write command and its data are accepted in the same cycle, wr_data_mask bit 1 suppresses the corresponding byte, and read data has no back-pressure input. addr[28:0] counts 32-bit words, one BL8 command covers eight consecutive words, addr[2:0] is zero at command issue, and addr[27:0] spans the 1 GiB single-rank array."
  consequence: "A compatibility wrapper or replacement open controller must preserve the contract expected by the proven AE350 and video arbiters, or define and verify a deliberately different internal contract. It must always accept returned read data at the PHY boundary."
  sources:
    - "Tang-PSX commit 61974ca, .ai/core-reference.md DDR3-002 and DDR3-003"
    - "Tang-PSX commit 61974ca, gateware/ddr3_vendor/gowin_ddr3_native.sv"
  verification: "Tang-PSX's full-array test established command encoding, address units, ordering and mask polarity on hardware."

- record_id: DDR3-003
  topic_id: DDR3
  title: "The current Gowin DDR3 IP cannot be imported as an opaque open-flow block"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "Gowin EDA 1.9.11.03 generates the DDR3 controller as RSA/AES protected Verilog that Yosys cannot elaborate. Its additional .vo identifies itself as a post-place-and-route Verilog simulation model and contains thousands of flattened primitives, including DQS, DDRDLL, OSER8_MEM, IDES8_MEM and IODELAY, without a supported placed-partition handoff. At nextpnr-himbaechel commit 8be8657, the local GW5AST backend has IODELAY and general IO support but does not expose complete pack, placement, routing and bitstream support for the generated DDR3 PHY as an importable block."
  consequence: "Strict open flow cannot black-box the existing Gowin controller and merge it into a final bitstream. The approved TinyVCMI direction therefore requires open DDR3 gateware plus the missing GW5AST PHY primitive, placement, routing, timing and packing support, proven incrementally on hardware. This is an engineering objective, not a claim that open DDR3 already works."
  sources:
    - "Gowin EDA 1.9.11.03 generated ddr3_memory_interface.v: pragma-protect envelope"
    - "Gowin EDA 1.9.11.03 generated ddr3_memory_interface.vo: Post-PnR Verilog Simulation Model header and primitive inventory"
    - "nextpnr-himbaechel commit 8be8657, himbaechel/uarch/gowin/{constids.inc,pack_iologic.cc,cst.cc}"
    - "Tang-PSX commit 61974ca, scripts/gen-ddr3-ip.sh and scripts/build-gate1.sh"
  verification: "The generated files and current open backend were inspected directly on 2026-10-22. No EDIF, routed design checkpoint, partial bitstream, or supported opaque-IP merge path was emitted."

- record_id: AE350-001
  topic_id: AE350
  title: "AE350 reset and fabric address windows"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "The AE350 A25 resets at 0x80000000 on its ROM AHB port. Its 64-bit RAM AHB port carries cacheable main-memory traffic, and its CPU-master extended slave window is 0xe8000000 through 0xefffffff. TinyNES maps SDR SDRAM at 0x40000000; Tang-PSX maps DDR3 at the same base."
  consequence: "TinyVCMI can retain the sibling projects' boot ROM and 0x40000000 main-memory convention while changing the memory backend. Device registers and the TinyTang link belong in the uncached EXTS window."
  sources:
    - "Tang-PSX commit 61974ca, .ai/core-reference.md AE350-001 and AE350-003"
    - "TinyNES commit 0a1ba9e, README.md and fpga/ae350_soc/ahb_ram.sv"
  verification: "Both sibling designs boot the AE350 from 0x80000000 and reach their respective memory at 0x40000000 on hardware."

- record_id: AE350-002
  topic_id: AE350
  title: "AE350 clocks and L1 caches in the qualified sibling designs"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "The board's A25 has 32 KiB four-way instruction and data caches with 32-byte lines, inferred from its configuration CSRs and confirmed present on hardware. TinyNES and Tang-PSX run the core at 750 MHz from PLL_R[0] CLKOUT1 and the fabric bus at 75 MHz. The caches reset disabled and are enabled through mcache_ctl; the data cache is write-back."
  consequence: "Memory and application benchmarks must run with caches enabled. DMA or FPGA masters sharing buffers with the AE350 require explicit cache maintenance, and the core clock must remain on the dedicated PLL_R[0] route."
  sources:
    - "Tang-PSX commit 61974ca, .ai/core-reference.md AE350-002, AE350-004 and AE350-007"
    - "TinyNES commit 0a1ba9e, .ai/core-reference.md DEV-008, DEV-012 and DEV-013"
  verification: "The CSR values, cache operations and 750 MHz core clock were measured in the sibling projects on this board family."

- record_id: AE350-003
  topic_id: AE350
  title: "Measured DDR3 cache-miss cost in Tang-PSX"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "Tang-PSX measured a dependent-load D-cache miss to DDR3 at about 570 A25 core cycles, about 760 ns at 750 MHz, through its registered AE350 bridge, clock crossing, arbiters and Gowin controller. Its optional 128 KiB direct-mapped fabric L2 reduced an L2 hit to about 240 core cycles but did not reduce an L2 miss."
  consequence: "Capacity alone will not make VCMI viable. The open DDR3 path must be benchmarked for latency and bandwidth, and software locality or a better cache may be required after functional bring-up. Tang-PSX's figures are comparison points, not TinyVCMI acceptance limits."
  sources:
    - "Tang-PSX commit 61974ca, .ai/core-reference.md AE350-009 and AE350-010"
    - "Tang-PSX commit 61974ca, software/programs/memlat and gateware/l2_cache.py"
  verification: "The values are hardware measurements from the sibling design and have not been reproduced by TinyVCMI."

- record_id: AE350-004
  topic_id: AE350
  title: "Measured DDR3 cache-miss cost through TinyVCMI's open path"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "With both L1 caches on and the video off, firmware/apps/ddr3_test measured on seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6, pclk 102.90 MHz, bus_clk 75.64 MHz), in 750 MHz A25 cycles per access and by Tang-PSX's memlat method (AE350-003): 3.5 for dependent loads within 16 KiB; 431.9, 437.3 and 437.4 for dependent loads over random 32-byte lines of 256 KiB, 4 MiB and 64 MiB; 154.4 per line for consecutive independent loads over 4 MiB; and 180.2 per line for stores over 4 MiB, each evicting a dirty line. Its full-array test wrote and read 1022 MiB twice per seed in 35,646 ms under each of two seeds with 0 failures. The path is ahb_ram, the ordered queue and four-way read buffer of ahb_ddr3 (core-log entries 30, 33 and 35, prefetch depth 2), ddr3_arb and ddr3_ctl."
  consequence: "A dependent miss costs about 583 ns, about 44 bus clocks, roughly 23 per cent less than the Gowin-IP path's 570 cycles; pointer-chasing over a working set larger than the L1 pays it on every step. Streamed loads now cost about a third of a dependent miss, because the read buffer fetches the next lines ahead, and a stored line costs about what a streamed read does, because its write-back is posted; so sequential access patterns are cheap and scattered ones are not. The figures are this image's and bridge's, not a limit of the DDR3 or the A25."
  sources:
    - "TinyVCMI firmware/apps/ddr3_test/main.c, run with tools/load_ae350.py"
    - "TinyVCMI fpga/ae350_ddr3/ahb_ram.sv, ahb_ddr3.v and ddr3_arb.v; fpga/ddr3_ctrl/ddr3_ctl.v"
    - "TinyVCMI build/board/ddr3_test-e1-s8-doc.log, not committed; core-log entry 39"
    - "Tang-PSX commit 8e7eee4, software/programs/memlat/main.c and .ai/core-reference.md AE350-009"
  verification: "Measured on the board on 2026-11-27 (core-log entry 39) on seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6, pclk 102.90 MHz, bus_clk 75.64 MHz), trained error 0, lanes 1111, 422 trials, d 1 b 2, powered from the host's 5 V over USB-C OTG and warm. The comparison with Tang-PSX assumes its counter and cache settings match, which its memlat source and record state. Revised 2026-11-27 (entry 40): the 2026-11-25 version (entry 17, seed 25 of entry 16's image, the serialised toggle-handshake bridge) measured 3.2, 499.8, 503.0 and 503.1 for dependent loads, 477.2 streamed and 662.6 stored, and the full-array test at 102,950 ms a seed; its reading that misses do not overlap no longer holds."

- record_id: AE350-005
  topic_id: AE350
  title: "The AE350 system wires no external interrupt source"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "fpga/ae350_ddr3/ae350_sys.sv instantiates AE350_SOC with GP_INT(16'b0) and DMA_REQ(8'b0) and gives it no APB slave, so no fabric event can raise an interrupt; the EXTS window it decodes carries only the exts_uart and exts_video registers. Both firmware start-up files write mtvec only to report traps (firmware/rt/crt0.S, firmware/boot/crt0.S), and the runtime's trap handler prints the cause and restarts the boot ROM. The design runs one A25 with 32 KiB L1 caches and no MMU, as AE350-002 records."
  consequence: "A loaded program cannot be preempted by a fabric event, and a preemptive scheduler would have to come from the hard macro's own machine timer, which entry 52 showed raises interrupts (below). Any threading on this port must be cooperative unless that timer is shown to raise an interrupt. Threads share one address space with no memory protection, so a fault in one thread traps the program, and a thread that never blocks starves the others."
  sources:
    - "TinyVCMI fpga/ae350_ddr3/ae350_sys.sv:228-300 (the AE350_SOC instance, GP_INT, and the EXTS decode)"
    - "TinyVCMI firmware/rt/crt0.S:17 and firmware/boot/crt0.S:16 (mtvec written for traps)"
    - "TinyVCMI firmware/rt/syscalls.c, tv_rt_trap"
  verification: "Read from the RTL and start-up code at commit 2679953. Revised 2026-11-28 (core-log entry 52): the hard macro's machine timer is reachable and interrupts. Its PLMT is at 0xE6000000 (mtime at offset 0, mtimecmp0 at 8; Gowin MUG1029-1.3E Table 3-1 and Table 15-1); mtime counts at 75.0 MHz, the bus_clk this design gives the SoC's RTC_CLK (firmware/apps/cpu_probe measured 74,999,996 to 75,000,260 Hz against mcycle); with mie.MTIE and mstatus.MIE set the A25 took 501 machine timer interrupts (mcause 0x80000007) in 0.5 s at a 1 kHz compare, every sampled mepc inside the interrupted function. firmware/rt/profile.c samples programs with it. A timer left armed survives a program's exit into the boot ROM, whose handler then reports every tick as a fatal trap, so the runtime now disables interrupts and parks mtimecmp in tv_rt_reboot and clears mie at start."

- record_id: AE350-006
  topic_id: AE350
  title: "Measured A25 drawing cost per pixel: fills reach 27.8 fps, reads are the expensive half"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "On seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6, pclk 102.90 MHz, bus_clk 75.64 MHz), caches on, with the video unit scanning out of the same array, firmware/apps/vcmi_bench measured in 750 MHz A25 cycles per 1280x720 pixel, best of three runs: a 32-bit fill 29.2 (36.0 ms a screen, 27.8 fps alone); a 32-bit copy 118.4 (145.6 ms); an 8-bit indexed expand through a palette 59.6 (73.3 ms); a 32-bit alpha blend 152.4 (187.3 ms); a nearest 2x scale 56.6 (69.6 ms); the same fill served from the 32 KiB L1 data cache 3.0 (3.8 ms); a page flip's D-cache write-back about 100 us. LATE stayed at 0 or 1. Three runs over two sessions agreed to 0.1 cycles but for the alpha blend, which measured 138.9 in an earlier build of the same source."
  consequence: "Fills are no longer the problem: a full-screen 32-bit fill runs at 27.8 fps with the raster on, and at 30 fps the A25 can fill about 856,000 DDR3-bound pixels a frame, 93 per cent of a 1280x720 screen. Passes that read the DDR3 are now the cost: a copy is about four fills and an alpha blend about five, because a read that prefetch does not cover waits 336 to 397 ns (AE350-004), and why a copy costs as much as it does is not yet explained. Cache-resident drawing is still ten times cheaper than a fill into the DDR3, so incremental redraws inside the L1 remain the cheapest frame."
  sources:
    - "TinyVCMI firmware/apps/vcmi_bench/main.c, built with firmware/rt/rt.mk and loaded with tools/load_ae350.py"
    - "TinyVCMI fpga/ae350_ddr3/ahb_ddr3.v, ahb_ram.sv and ddr3_arb.v (the bridge and the video's share of it)"
    - "TinyVCMI build/board/vcmi_bench-e1-s8.log, vcmi_bench-e1-s8-doc.log and vcmi_bench-e1-s8-doc2.log, not committed; core-log entries 39 and 40; docs/vcmi-port-plan.md"
  verification: "Measured on the board on 2026-11-27 (core-log entries 39 and 40), three runs, trained error 0, lanes 1111, 422 trials, d 1 b 2, powered from the host's 5 V over USB-C OTG and warm. Not established: the cost of VCMI's real per-frame mix of small blits, which the engine must measure itself, and the cause of the copy's cost. Revised 2026-11-27 (entry 40): the 2026-11-25 version (entry 23, seed 3 of build/ae350/v6, the serialised bridge) measured a fill 92.3 (113 ms, 8.8 fps), copy 158.3, expand 104.3, alpha 165.9, scale 103.6, L1 fill 3.2, flip write-back 298 us, and concluded that drawing was bound by the DDR3 write path; the bridge rewrite of entries 30 to 35 removed that bound."

- record_id: AE350-007
  topic_id: AE350
  title: "The A25's store cost is per cache line, not per store, and is now about the cost of the line's fill"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "firmware/apps/write_cost wrote 115,200 lines of 32 bytes over a 3.6 MiB span on seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6, pclk 102.90 MHz, bus_clk 75.64 MHz) and measured in 750 MHz cycles per line, best of three: with the video unit off, 180.4 when storing all eight words of every line, 180.3 when storing four (words 0, 2, 4 and 6), 180.0 when storing only word 0 and 180.0 when storing only word 7, and 175.0 to read all eight words of each line; with the 720p raster scanning, 234.4, 233.4, 233.9, 233.7 and 175.3. write_cost did not set the video state until entry 40 and now turns the video off itself."
  consequence: "The price is still the line: one store to a line costs what eight do, so combining stores inside a line cannot help. But a cached line now costs about its fill, 180 against 175 for a read, because the write-back is posted and overlaps (AE350-009) and the fill is served by the read buffer's prefetch; 180.4 cycles a line is about 133 MB/s of stores, against 32 MB/s on the first image. Scanout costs stores about 30 per cent and does not measurably slow reads."
  sources:
    - "TinyVCMI firmware/apps/write_cost/main.c, built with firmware/rt/rt.mk and loaded with tools/load_ae350.py"
    - "TinyVCMI fpga/ae350_ddr3/ahb_ddr3.v and ahb_ram.sv"
    - "TinyVCMI build/board/write_cost-e1-s8-doc.log, write_cost-e1-s8-doc-vidon.log and write_cost-e1-s8-fixed.log, not committed; core-log entries 39 and 40"
  verification: "Measured on the board on 2026-11-27 (core-log entries 39 and 40), trained error 0, lanes 1111, 422 trials, d 1 b 2, powered from the host's 5 V over USB-C OTG and warm; the video-off figures reproduced to 0.1 cycles over three sessions, the video-on figures to 1.5 cycles against a run at 19:02 that predates entry 37. That the cost is per line is direct: only the number of stores inside a line changed and the cost did not. Revised 2026-11-26 (entry 27): the line's cost was read as a fill plus four transfers rather than one round trip. Revised 2026-11-27 (entry 40): the 2026-11-25 version (entry 24, the serialised bridge, video off) measured 738.0, 739.5, 739.7 and 739.7 for the stores and 513.3 for the read, and its claim that the video's reads did not slow the CPU's stores no longer holds on this bridge."

- record_id: AE350-008
  topic_id: AE350
  title: "Gathering a line's doublewords into one DDR3 write bought 11 per cent, and was reverted"
  status: VERIFIED
  verified_date: 2026-11-26
  statement: "A cache-line write gather was built in ahb_ddr3's bus half: the four AHB doublewords of a line are merged into one 256-bit request with a coverage-derived mask and sent as a single DDR3 write, the first three acknowledged from registers, with flushes before a read, before a different line, and after 1024 bus clocks. It passed every simulation gate. On the board (image seed 4 of build/ae350/v7, .fs SHA-256 5a0de338c99ec14cf84e51747b1e72ce19e53b21b300fab659b9d2d8bd6fa2ae, which trained error 0, lanes 1111, 422 trials, d 1 b 2 and passed the boot ROM's array test) a full-line write fell from 738.0 to 654.8 and then 657.4 cycles per line, a read from 513.3 to 501.1 and 512.0, fill32 from 92.3 to 82.2 cycles per pixel and a whole screen from 113 to 101 ms, with LATE still 1. But only 1 seed of 16 closed every clock, bus_clk 75.44 MHz against 75.01 needed, where the entry-18 image closed at 86.28 MHz: the 256-bit request crossing and its tag compares cost about 11 MHz on the clock at the head of every store path. The change was reverted."
  consequence: "Gathering attacks a real cost but not the dominant one. AE350-009 shows a line's write-back is four 8-byte transfers of about 60 cycles each, so merging them removes about 180 cycles of the line, while the cached path also pays a 501.7-cycle read-allocate fill that a write-side change cannot touch; on the board the saving came to 83 cycles of 738, and the 256-bit crossing that carried it cost about 11 MHz of bus_clk. So the direction is right and the shape is wrong: one outstanding 256-bit request is still one outstanding request, and a crossing that accepts several smaller transfers would keep the timing and remove the same serialization. Any fabric change here must be cheaper than 11 MHz of bus_clk or it will not close."
  sources:
    - "TinyVCMI fpga/ae350_ddr3/ahb_ddr3.v at the reverted commit's parent, and tools/ddr3_write.py (the widened crossing)"
    - "TinyVCMI build/ae350/v7/s4 (nextpnr.log, check.log, ctrl.fs) and build/board/v7-sweep.log, not committed"
    - "TinyVCMI firmware/apps/write_cost and firmware/apps/vcmi_bench on the board, core-log entry 25"
  verification: "Measured on the board on 2026-11-25 (core-log entry 25): write_cost twice giving 654.8 and 657.4 cycles per line, and vcmi_bench once, all with the video unit present, against entry 24's 738.0 on the unmodified bridge. The timing figures are that netlist's on the seeds built; the 11 MHz comparison is against entry 18's seed 3 and different seeds vary by several MHz, so the loss is about 11 MHz on this sample rather than an exact quantity. Not established: whether an invalidation-only variant (built as build/ae350/v8 and not finished) would have recovered part of the timing. Revised 2026-11-26 (core-log entry 27): the earlier consequence called command count irrelevant because a full-line write and a read each cost about one crossing round trip; write_depth measures the write-back as four ~60-cycle transfers, so command count was part of the cost, and the fill is the part the gather could not reach."

- record_id: AE350-009
  topic_id: AE350
  title: "The A25's DDR3 crossing: posted write-backs overlap, and bypassing the D-cache no longer pays"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "firmware/apps/write_depth measured the AE350-to-DDR3 crossing on seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6, pclk 102.90 MHz, bus_clk 75.64 MHz) with the video unit off, over write_cost's 3.6 MiB span, in 750 MHz cycles per 32-byte line, best of three: a full line stored with the D-cache on 187.1 and read 175.0; one dirty line written back by a whole-cache write-back-and-invalidate, with no fill and no CPU store in the measurement, 62.8 over 1,024 lines, 62.5 over 512 and 61.7 over 256; one uncached 4-byte store 39.9, one uncached 4-byte read 131.2 and a second word of the same line 230.2; a full line stored with the D-cache off 319.9 and half a line 159.9, the same for four 64-bit or two groups of four 32-bit stores; K = 2, 4 and 8 fresh-line stores back to back 180.0 each; and a store followed by a dependent chain of 32 to 1024 cycles 116.0 to 122.0 against 180.0 with no chain. It verified 0 bad words of 921,600."
  consequence: "A write-back now costs 15.7 cycles a transfer in an eviction stream against 39.9 for one uncached store, so several posted writes are in flight and the queue of core-log entry 30 works as designed. An uncached store is still the unit of an uncached pass, and a full line stored with the D-cache off costs eight of them, 319.9, against 187.1 cached, so bypassing the cache is now 1.7 times worse for a store-only pass (AE350-010) and the D-cache should stay on. Successive lines still do not amortise (K = 8 costs what K = 1 does), so the A25 itself still waits for each line's fill; a chain between stores hides about 60 cycles of it."
  sources:
    - "TinyVCMI firmware/apps/write_depth/main.c, built with firmware/rt/rt.mk and loaded with tools/load_ae350.py"
    - "TinyVCMI fpga/ae350_ddr3/ahb_ddr3.v (xfifo_w and xfifo_r, the ways and the prefetch) and ahb_ram.sv (sd_post, sd_post_ok)"
    - "TinyVCMI build/board/write_depth-e1-s8-doc.log, not committed; core-log entry 40"
  verification: "Measured on the board on 2026-11-27 (core-log entry 40), trained error 0, lanes 1111, 422 trials, d 1 b 2, powered from the host's 5 V over USB-C OTG and warm. Not established: how many write-backs are in flight at once, which the 15.7-cycle figure implies is more than two but does not count. Revised 2026-11-27 (entry 40): the 2026-11-26 version (entry 27, seed 3 of build/ae350/v6, the serialised toggle-handshake bridge) measured one 8-byte transfer at 59.9 cycles with none ever outstanding, a cached line as a 501.7-cycle fill plus 4 x 59.8 of write-back (683.3 stored, 501.7 read), 479.9 for a full line with the D-cache off and K = 2 to 8 at 684.5; it called the 374.9-cycle E5 figure an uncached line read, but E5 reads one word. That version's conclusion, that a deeper crossing was the only lever on the 59.9-cycle charge, was acted on by entries 30 to 35."

- record_id: AE350-010
  topic_id: AE350
  title: "The A25's memory attributes are not programmable, and disabling the D-cache around a pass no longer pays"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "firmware/apps/pma_probe dumped the A25's machine-custom CSR window under a trap-catching handler on the board. Present and readable: mxstatus (0x7c0) 0xa0000001, mhcr (0x7c1) 0xa0200001, 0x7c2 0x00020000, 0x7c3 0x80000000, mhint (0x7c5) 0, 0x7c7 and 0x7c8 0xffffffff, mcache_ctl (0x7ca) 0x00000003, mcctlbgnaddr (0x7cb) 0, mcctlcommand (0x7cc) 6, mcctldata (0x7cd) 0, mmisc_ctl (0x7d0) 0x00000048, micm_cfg (0xfc0) and mdcm_cfg (0xfc1) 0x00439ada, mmsc_cfg (0xfc2) 0x2007f039, mvendorid 0x31e, marchid 0x80000a25, mimpid 0x160, misa 0x4094312d. mmsc_cfg2 (0xfc3), 0xfc4 and 0xfc5 read as illegal instructions. None of the present registers is a memory-region or attribute control: the cache controls are the two enable bits and the whole-cache command register. The Zicboz and Zicbom instructions cbo.zero, cbo.clean, cbo.flush and cbo.inval are all illegal instructions. The frame buffer's range behaves as cached DDR3 does: on seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6, pclk 102.90 MHz, bus_clk 75.64 MHz), 8,192 lines cost 179.8 cycles to store and 175.8 to read at 0x7f000000 against 179.8 and 175.7 at ordinary DDR3. A store-only pass over 115,200 lines cost 187.1 and then 180.4 cycles a line cached and 319.9 with the D-cache written back, invalidated and disabled around it, 27 ms against 49 ms a screen, 0 bad words; a 32-byte copy cost 881.8 cached against 1,020.0."
  consequence: "There is no memory-attribute register to set, no cache-block operation and no window of the DDR3 that is already non-cacheable, so the only way to keep stores out of the cache is to turn the D-cache off around a pass, and on the current bridge that is slower for every pass measured: 1.7 times for a store-only pass and 1.16 times for a copy. The D-cache should stay on. tv_dcache_save_off and tv_dcache_restore in firmware/include/tinyvcmi.h remain for the probes that measure this, with their sequence rules (the invalidation before the disable, a leaf loop in registers) and no atomic between them (AE350-011)."
  sources:
    - "TinyVCMI firmware/apps/pma_probe/main.c and probe.S, and firmware/include/tinyvcmi.h (tv_dcache_save_off, tv_dcache_restore)"
    - "TinyVCMI fpga/ae350_ddr3/ae350_sys.sv (the AE350_SOC port list carries no cache-attribute or memory-region port)"
    - "U-Boot master arch/riscv/include/asm/arch-andes/csr.h, which defines mcache_ctl's enable, prefetch, write-around, ECC and coherence bits, mcctlcommand and mmisc_ctl and no memory-attribute region register; U-Boot 2021.07 arch/riscv/cpu/ax25/cache.c, which uses only mcctlcommand for cache maintenance"
    - "TinyNES .ai/core-reference.md DEV-014 (mcache_ctl bits 9, 10 and 13 do not exist on this A25)"
    - "TinyVCMI build/board/pma_probe-e1-s8-doc.log, not committed; core-log entries 28 and 40"
  verification: "The CSR dump and the cbo results were measured on 2026-11-26 (core-log entry 28) and reproduced identically on 2026-11-27 (entry 40); the trap path was proved by the CSRs that report absent and by the four cbo instructions. The range test and the pass costs were measured on 2026-11-27 (entry 40), trained error 0, lanes 1111, 422 trials, d 1 b 2, powered from the host's 5 V over USB-C OTG and warm. Not established: whether the undocumented 0x7c2 and 0x7c3 bits do anything, since nothing was written to them; and whether the A25 has an attribute mechanism that Gowin's AE350 configuration disables. Revised 2026-11-27 (entry 40): the 2026-11-26 version (entry 28, seed 3 of build/ae350/v6, the serialised bridge) measured the range test at 661.8 and 523.4 cycles, a store-only pass at 480.0 cycles a line with the D-cache off against 683.1 cached, 73 against 104 ms a screen, and a copy at 1,614.9 against 1,210.9, and recommended the cache-off window for fills, clears and opaque blits; that advice is withdrawn, as docs/ahb-bridge-design.md predicted it would be."

- record_id: AE350-011
  topic_id: AE350
  title: "The A25 completes an atomic only on a line already in its D-cache"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "firmware/apps/amo_probe ran RV32A instructions on the board with the D-cache on. On a word whose line was in the D-cache, in the DDR3 (.bss at 0x4000b9dc) and in the block RAM (the stack at 0x7fffffec), amoswap.w, amoswap.w.aq, amoadd.w and lr.w/sc.w all returned the old value the ISA requires, SC returned 0 and memory held the new value. After the line was written back and invalidated with mcctlcommand 6 (tv_dcache_wbinval): an ordinary load followed by amoswap.w.aq was correct; lr.w returned the right value but the following sc.w returned 1 and left memory unchanged, and a loop of lr.w/sc.w retried 1,000 times without one SC succeeding; and a bare amoswap.w.aq never returned. With the D-cache disabled (tv_dcache_save_off), the first amoswap.w to the DDR3 never returned. Neither hang produced the fabric's STALL report, which fires when an AHB port holds HREADY low with a transfer open for 2^27 bus clocks, so the A25 does not leave a RAM port transfer pending. The AE350 RAM port as instantiated in ae350_sys.sv carries no lock, exclusive or atomic signal."
  consequence: "On this system an atomic is safe only when the line is known to be resident, and the only way a program can make it so is an ordinary load immediately before, with nothing between that could evict the line. Compiler-generated atomics cannot be arranged that way, so programs are built without the A extension (firmware/rt/rt.mk's RT_MARCH, rv32imc_zicsr_zifencei, chosen by the user on 2026-11-27, core-log entry 41): the compiler and the toolchain's rv32imc newlib and libstdc++ then emit no AMO, LR or SC, every atomic read-modify-write and every atomic access wider than a word becomes a call to firmware/rt/atomic.c, which does it as a plain read-modify-write with machine interrupts masked, and the link fails any A-free image that contains one of those instructions. That is atomic because the A25 is the only hart; masking keeps it so if an interrupt is added. SDL2 is built the same way (tools/build_sdl2.sh, SDL_MARCH) and then uses GCC's builtins through HAVE_GCC_ATOMICS; its patched spinlock, a load and then LR/SC, remains only for an A build. The boot ROM uses no atomics and keeps rv32imac. Atomics with the D-cache off, as in a tv_dcache_save_off window, were never safe with the A extension and are safe without it."
  sources:
    - "TinyVCMI firmware/rt/atomic.c, firmware/rt/rt.mk and firmware/apps/atomic_test/main.cpp; build/board/atomic_test-r5.log and the regression logs *-imc-reg.log, not committed; core-log entry 41"
    - "TinyVCMI firmware/apps/amo_probe/main.c (make HANG=1 adds the two hanging cases)"
    - "TinyVCMI firmware/sdl/sdl2-riscv-atomics.patch and build/board/run-trace1.log (not committed): the function trace of entry 37's hang ends entering SDL_AtomicTryLock from SDL_malloc through SDL_AtomicAdd, SDL_AtomicCAS and enterLock"
    - "TinyVCMI fpga/ae350_ddr3/ae350_sys.sv (the AE350_SOC DDR_ port list: HADDR, HTRANS, HWRITE, HSIZE, HBURST, HPROT, HWDATA, HRDATA, HREADY, HRESP)"
    - "TinyVCMI build/board/run-amo1.log, run-amo2.log, run-amo3.log, run-amo4.log, not committed; core-log entry 38"
  verification: "Measured on the board on 2026-11-27 (core-log entry 38) on seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6), trained error 0, lanes 1111, 422 trials, d 1 b 2 before each run, powered from the host's 5 V over USB-C OTG and warm. The resident cases were run four times, the evicted load-then-AMO and the single evicted LR/SC three times each, the bounded LR/SC loop twice without the load and once with it, and the bare evicted AMO and the cache-off AMO once each, each hang ending the program and needing the image reloaded. Not established: what the A25 issues for a missing-line atomic and whether any RAM port response would complete it, since the hard macro's documentation is not in this library; whether an atomic on the uncached EXTS window behaves the same; and whether lr.w on a missing line takes a reservation at all, only that no SC after it succeeds. Revised 2026-11-27 (entry 41): the consequence now records the build without the A extension, which firmware/apps/atomic_test verified on the board with 97 checks of every std::atomic operation at 1, 2, 4, 8 and 12 bytes, atomic_flag, shared_ptr and the __sync builtins, each on a line just written back and invalidated, 0 wrong, at 20 to 30 cycles a call; sdl_test, video_test, write_cost and vcmi_bench built that way gave the A build's results."

- record_id: AE350-012
  topic_id: AE350
  title: "On the A25 a fence that orders writes, issued after a memory access, costs 1,170 to 1,500 cycles"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "firmware/apps/atomic_test timed 10,000 passes of each loop on the board, caches on, in 750 MHz cycles per pass: a fence alone costs 8 cycles for fence rw,rw, rw,w and w,w and 3 for r,rw and r,r, the same as a nop's loop; a store to a cached DDR3 word costs 4 or 5, and the same store followed by fence rw,rw 1,431 to 1,500 and by fence w,w 1,431 to 1,499; a store to the block RAM followed by fence rw,rw 1,400 to 1,404; a load of a cached DDR3 word followed by fence rw,rw 1,170 and by fence r,rw 4. Before firmware/rt/atomic.c dropped its fences, a seq_cst fetch_add, a plain read-modify-write between two fence rw,rw, cost 1,470 cycles against 22 relaxed; after, 20."
  consequence: "Any fence whose predecessor set includes writes is expensive once there has been a memory access before it, whether the access was a store or a load and whether it went to the DDR3 or the block RAM, so the cost is the core's and not the DDR3 bridge's. GCC's RISC-V mapping of C and C++ atomics puts such fences inline around seq_cst loads and stores (fence rw,rw; lw; fence r,rw and fence rw,w; sw; fence rw,rw) and before release stores, with or without the A extension, so in the engine every seq_cst or release atomic load or store costs about 1,200 to 1,500 cycles, while read-modify-writes through atomic.c do not. With one hart the fences buy no ordering any thread can observe. Removing them needs a compiler-side change, such as building with the Ztso extension's mapping or weakening the engine's memory orders, and how often the engine reaches them is not yet measured."
  sources:
    - "TinyVCMI firmware/apps/atomic_test/main.cpp (the fence and access-then-fence loops) and firmware/rt/atomic.c"
    - "TinyVCMI build/board/atomic_test-r3.log, atomic_test-r4.log and atomic_test-r5.log, not committed; core-log entry 41"
    - "GCC 15.2.0 (xpack riscv-none-elf) output for std::atomic<int>::load and store at -O2, -march=rv32imc"
  verification: "Measured on the board on 2026-11-27 (core-log entry 41) on seed 8 of build/ae350/e1 (ctrl.fs SHA-256 6757c049b4f0a2d7360ff19f0bacc543c92cabd1c0dc743d10ebad343c6bc5c6), warm, over three builds that agreed within 70 cycles. Not established: why the A25 takes so long, which neither the hart's own store buffer nor the RAM port's posted writes explains, since a load alone triggers it; whether an Andes CSR changes it; and whether fence.i or the I/O bits of a fence behave the same."

- record_id: AE350-013
  topic_id: AE350
  title: "On the A25 an FP CSR write fed by a just-loaded register takes the load's address, and fcsr survives into the next program"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "misa 0x4094312d reports F and D, and Gowin MUG1031-1.3.1E lists the A25 with the F and D extensions; with mstatus.FS set, five double and single kernels (axpy, division, conversion, single-precision arithmetic, sqrt) built rv32imfdc gave results bit-equal to the same code built soft-float and ran 2.4, 12.1, 14.2, 26.8 and 31.6 times faster. But a write of fcsr, frm or fflags (fscsr, fsrm, fsflags) whose source register was loaded by the instruction before it, or by the one before a nop, does not write the loaded value: in firmware/apps/cpu_probe 'lw t0, 0(a0); fscsr t0' and 'lw t0, 0(a0); nop; fscsr t0' set fcsr wrongly 989 and 995 times in 1,000, the value written being the low byte of the load's base register (the address), and 'lw; fsflags' 968 times; with four nops, an addi or mv of the loaded register, an fld, or a value made without a load between, 0 of 1,000 were wrong, and the same pair with mscratch was never wrong. A rounding mode written so can be one of the reserved values 5 to 7, after which the next instruction using the dynamic rounding mode raises an illegal-instruction trap. fcsr is not reset when a program returns to the boot ROM, so a bad value left by one program traps the next one's first dynamically rounded instruction."
  consequence: "Nothing may feed an FP CSR write from a load within three instructions; tools/fcsr_hazard_scan.py finds such pairs in an image and rt.mk refuses to link an FPU program that has one. GCC 15.2.0 produced none in VCMI's whole image (its interrupt handlers reload fcsr's register several instructions before fscsr, FuzzyLite's fsflags take frflags's register); the only one was the runtime's own thread switch, which loaded a thread's saved fcsr into t0 and wrote it at once, so every thread resumed with its context's address as its rounding mode and VCMI's first dynamically rounded division (libstdc++'s hash-table rehash) trapped. The switch now loads fcsr before restoring fs0 to fs11 and writes it after, and crt0 clears fcsr at start."
  sources:
    - "TinyVCMI firmware/apps/cpu_probe (main.c, probe.S, fpu_kernels.c), firmware/apps/fpu_thread_test, firmware/rt/thread_switch.S, firmware/rt/crt0.S, tools/fcsr_hazard_scan.py"
    - "Gowin MUG1031-1.3.1E (RiscV_AE350_SOC Hardware Design Manual, 2026-01-23), 3.1 Core System; misa as read on the board (AE350-010)"
    - "build/runs/cpu_probe-52-final.log, fpu_thread_test-52c.log to 52e.log and vcmi-52-fpu-map.log, not committed; core-log entry 52"
  verification: "Measured on the board on 2026-11-28 (core-log entry 52) on seed 8 of build/ae350/e1, each pair 500 or 1,000 times with the value's line in the cache and evicted, read back eight instructions later and checked by its effect on a dynamically rounded conversion of 2.5; fpu_thread_test failed on its first yield with the old switch and passed 20,000 yields in four threads with the new one. Two and three instructions between load and write were not measured and are treated as unsafe. Why the core forwards the address is not known."

- record_id: PROT-002
  topic_id: PROT
  title: "The card's desktop core is tinytang.bin"
  status: VERIFIED
  verified_date: 2026-11-22
  statement: "On 2026-11-22 this board's card holds one Tang desktop image under /root/cores/console138k, tinytang.bin at 4,558,518 bytes, with tinytang.fs.gz at 467,202 bytes, beside the sibling cores tinynes, tinygbc, tinygba, tinysnes, tiny89, tinyphosphor, tinyphosphor_l2 and tinyphosphor_nol2. tinytang-lora.bin and tinytang-abi16-open.bin are no longer on the card. The loaded desktop answers core ID 0x54 to command 0x01 through fpgapipe. The operator reports that there is no longer a separate LoRa build and that the LoRa issue has been resolved."
  consequence: "Returning the board to its desktop loads tinytang.bin. This record's earlier rule, that only tinytang-lora.bin kept the operator's LoRa working and that tinytang.bin must not be restored, no longer applies. Core ID 0x54 still cannot tell desktop builds apart, so if a second desktop image appears on the card the question of which one to restore reopens and must go to the operator."
  sources:
    - "Direct observation on the Tang, 2026-11-22: ls -l /root/cores/console138k through tools/tang_console.py run, and core ID read with tools/tang_console.py query aa000101"
    - "Operator report to the agent, 2026-11-22 (no LoRa build; the issue is resolved)"
    - "TinyVCMI .ai/core-log.md entry 7"
  verification: "Sizes and names read from the card over TinyTang's console on /dev/ttyACM0 (ffff:5454); identify read as aa 00 02 01 54 with the desktop already loaded, so which file it had been loaded from was not observed, though tinytang.bin is the only desktop image on the card. The LoRa resolution is the operator's report and was not measured by the agent. Revised 2026-11-22 (entry 7): the 2026-10-30 version named tinytang-lora.bin at 4,447,414 bytes as the desktop to restore, beside tinytang.bin and tinytang-abi16-open.bin at 4,479,158 bytes each; the card no longer holds those images, tinytang.bin has changed size, and the operator reports the LoRa split resolved."

- record_id: VIDEO-001
  topic_id: VIDEO
  title: "Open-flow AE350 video uses memory-backed framebuffers and FPGA HDMI scanout"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "TinyNES and TinyGBC run the game or emulator on the AE350, write framebuffers in SDR SDRAM, and let FPGA logic fetch scanlines and transmit HDMI. TinyNES uses two 256x240 8-bit indexed buffers; TinyGBC uses two 160x144 15-bit buffers. Both arbitrate video reads ahead of ordinary CPU traffic so scanout does not underrun."
  consequence: "TinyVCMI should keep presentation out of the AE350's copy loop where possible and give video deterministic memory service. Its required 800x600 format is much larger and must be budgeted against the open DDR3 interface rather than copied from either console layout."
  sources:
    - "TinyNES commit 0a1ba9e, README.md: HDMI video and fpga/ae350_soc/video.sv"
    - "TinyGBC commit 745f1ad, README.md: fpga/ae350_soc and fpga/ae350_soc/video.sv"
  verification: "TinyNES's architecture is hardware-proven; TinyGBC's current README states its retargeted video path is built but not yet screen-proven. The common memory-backed architecture is therefore verified through TinyNES."

- record_id: VIDEO-002
  topic_id: VIDEO
  title: "The existing VCMI port requires 800x600"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "MiSTer-VCMI runs VCMI at 800x600 and states that VCMI needs at least 800x600. Its software renderer uses a 32-bit streaming texture and the port's FPGA/display path presents that image at 60 Hz."
  consequence: "The first TinyVCMI video target must represent an 800x600 desktop. One packed RGB565 framebuffer is 960,000 bytes and one 32-bit framebuffer is 1,920,000 bytes; buffering count and pixel format are project choices, not VCMI standards."
  sources:
    - "MiSTer-VCMI commit 76e1e1c, README.md: Current limitations and sdl-driver/sdl_bench.c"
    - "MiSTer-VCMI commit 76e1e1c, docs/release-notes/0.2.0.md"
  verification: "The user states that this MiSTer port was completed previously; its repository records hardware operation at 800x600."

- record_id: VIDEO-003
  topic_id: VIDEO
  title: "TinyVCMI shows 1280x720 at 60 Hz on HDMI from a 32-bit frame buffer in the DDR3"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "fpga/ae350_ddr3's video unit -- vid_fetch on PCLK reading each line's 160 DDR3 words through ddr3_arb ahead of the CPU, an eight-word flip-flop FIFO to the pixel clock, vid_pix's block-RAM line buffers on the pixel clock alone, and dvi_tx's DVI 1.0 TMDS encoders and four OSER10s -- showed CEA-861 1280x720p60 from 0x00RRGGBB pixels at 0x7f000000, page-flipped through exts_video's BASE at 0xe8010000. On the board, image seed 3 of build/ae350/v6 (.fs SHA-256 f9574b4fd4181f41e0dbe5bee59d493dcbf4da3abf76198ed2c57cd8015e48d7), firmware/apps/video_test flipped a page every frame for 60 s, 3,601 frames and 3,601 flips with LATE 0, and the user saw the colour bars, ramps, one-pixel border and moving box as drawn. A full-frame fill by the A25 with the caches on took 105,197 us. The user chose 1280x720 for VCMI because TinyTang runs everything at that resolution, with an 800x600 VGA output through a Pmod possible later."
  consequence: "VCMI can draw straight into a 32-bit frame buffer at 1280x720 and flip it at the blank. A whole-screen redraw costs the A25 about 105 ms in memory traffic alone (AE350-004's store cost), so a screen redrawn whole is limited to about 9 frames a second before any drawing work; partial redraws, a write-combining path or a fabric cache are the levers. The video's reads take about 7 per cent of the controller's time and do not hold the CPU off for more than a request slot."
  sources:
    - "TinyVCMI fpga/ae350_ddr3/video_ddr3.v, ddr3_arb.v, dvi_tx.v, exts_video.sv; firmware/apps/video_test/main.c"
    - "TinyVCMI tools/sim_ae350_ddr3.sh (tb_video.v) and tools/sim_ddr3_ctrl.sh (TB_VIDEO)"
    - "User's observation of the HDMI monitor, 2026-11-25 (core-log entry 18)"
  verification: "Simulated: every pixel of three frames and two flips, the TMDS symbols decoded, CPU traffic beside it, and 40 lines through the real ddr3_ctl and PHY model, with mutants of the arbiter's tags, the pixel pairs and the TMDS disparity each failing. Measured on the board once, warm, about two hours after a cold start; the heat behaviour TinyNES DEV-018 found in its HDMI path has not been tested on this image."

- record_id: INPUT-001
  topic_id: INPUT
  title: "Logitech K950 and M750 BLE HID reports"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "In Bluetooth mode, the Logitech K950 exposes HID over GATT and supports the standard eight-byte boot-keyboard input report. The Logitech M750 exposes HID over GATT and supports a four-byte boot-mouse report containing buttons, signed X, signed Y and signed wheel."
  consequence: "TinyVCMI can consume stable HID boot layouts rather than device-specific report maps. Keyboard repeat remains an application responsibility because the K950 reports state changes rather than a periodic held-key heartbeat."
  sources:
    - "TinyTang commit 5877729, .ai/core-reference.md BLE-006, BLE-008 and BLE-009"
    - "TinyTang commit 5877729, ports/bl616/tang_ble.c and tang_ble.h"
  verification: "TinyTang records paired-device discovery and hundreds of decoded reports on the user's board."

- record_id: INPUT-002
  topic_id: INPUT
  title: "TinyTang already sends BLE mouse and keyboard state into a loaded core"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "TinyTang command 0x16 carries six bytes: a 16-bit frame number, mouse buttons, signed dx, signed dy and signed wheel; live input uses frame 0xffff. Command 0x17 carries seven bytes: keyboard modifiers followed by six HID usage codes. TinyTang sends these only while it owns the link; the keyboard frame is emitted on state change."
  consequence: "TinyVCMI needs core-side receivers and AE350-visible registers or queues for commands 0x16 and 0x17, but it does not require a new BL616 protocol for the Logitech K950 and M750. Earlier project-family evidence saying no input command existed is obsolete."
  sources:
    - "TinyTang commit 5877729, ports/bl616/tang_fpga_link.h: FPGA_CMD_INPUT and FPGA_CMD_KEYBOARD"
    - "TinyTang commit 5877729, ports/bl616/tang_osd_desk.c: pointer_frame and keyboard_frame"
    - "TinyTang commit 5877729, .ai/core-reference.md BLE-017 revision dated 2026-10-16"
  verification: "The current source defines and sends both commands. TinyVCMI has no receiver yet, so only the TinyTang side is verified."

- record_id: PROT-001
  topic_id: PROT
  title: "TinyNES and TinyGBC AE350 program loading and link handoff"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "The sibling SoCs boot a small ROM at 0x80000000, accept a CRC-checked program over the 2 Mbaud FPGA UART, write it to main memory, verify it, and jump to its entry. A loaded program can enter TinyTang link mode so the BL616 resumes framed desktop, text and input traffic over the same UART."
  consequence: "TinyVCMI can reuse the proven loader and link-state architecture while changing program size, storage service and memory backend. Large engine and asset loads will require measured throughput and may need a resident runtime or file service rather than one monolithic image."
  sources:
    - "TinyNES commit 0a1ba9e, README.md: Loading and running programs"
    - "TinyNES commit 0a1ba9e, firmware/boot/load.c, firmware/include/tinynes.h and fpga/ae350_soc/desk_link.sv"
    - "TinyGBC commit 745f1ad, README.md: Building and running"
  verification: "TinyNES records successful TinyTang loading, game execution and desktop overlay operation on hardware."

- record_id: PROT-003
  topic_id: PROT
  title: "Core-link wire format, rates and input frame sizes"
  status: SOURCED
  verified_date: 2026-11-25
  statement: "Frames on the BL616-to-FPGA UART are 0xAA, a big-endian 16-bit length that counts the type byte, then the type and payload; a length high byte of 8 or more is treated as noise so a reader resynchronises mid-stream, and FPGA_FRAME_MAX is 2047 bytes. Command 0x16 carries six payload bytes (frame number, buttons, signed dx, dy, wheel), with frame 0xffff meaning apply on arrival, and 0x17 carries seven (modifiers, six HID usage codes) sent only when the report changes. The link opens at 2 Mbaud; tang_fpga_link_fast() asks for 10 Mbaud and then 5, tang_fpga_link_rate() accepts 2, 5 or 10, and a file stream switches between 2 and 5 Mbaud."
  consequence: "The AE350 needs no protocol change to receive keyboard and mouse input (INPUT-002); it needs a receiver that parses this framing. Asset delivery can use 5 or 10 Mbaud only if the FPGA end's divisor becomes writable, since exts_uart is built with UART_DIV2 = 75 for 2 Mbaud, which is 200 KB/s. The 2047-byte frame ceiling bounds the block size of any file service built on these frames."
  sources:
    - "TinyTang commit 8a52baf, ports/bl616/fpga_frames.h (wire format, FPGA_FRAME_MAX)"
    - "TinyTang commit 8a52baf, ports/bl616/tang_fpga_link.h (FPGA_CMD_INPUT, FPGA_CMD_KEYBOARD, tang_fpga_link_fast, tang_fpga_link_rate, tang_fpga_link_slow)"
    - "TinyVCMI fpga/ae350_ddr3/ae350_sys.sv (UART_DIV2) and fpga/ae350_ddr3/exts_uart.sv"
  verification: "Read from the current TinyTang source and this project's UART. The input frames are board-proven on this board family through TinyTang (INPUT-002); the 5 and 10 Mbaud rates and the file-stream switching are the BL616's own contract and have not been exercised from the AE350 side, so this record stays SOURCED."

- record_id: PROT-004
  topic_id: PROT
  title: "TinyVCMI's AE350 image runs in 2-wire mode through TinyTang, and ae350run runs its programs in the whole DDR3"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "With the board in 2-wire mode TinyTang owns the card and the FPGA's JTAG, and its USB console enumerates as ffff:5454. The card's /root/cores/console138k/tinyvcmi.bin (4,751,744 bytes) is byte for byte seed 8 of build/ae350/e1's ctrl.bin (SHA-256 66783363b4694e22401040f5379e4a1fd67a240e1091cb9ab8d86551b288b0f8), read back with tangget at about 6 MB/s. tangload of it programmed the FPGA; tools/ddr3_write_probe.py on the console port sent fpgapipe and found training done, error 0, lanes 1111, 422 trials, d 1 b 2; handover --soak 60 handed the DDR3 to the A25, whose boot ROM then printed TinyVCMI LOAD through the pipe; and tools/load_ae350.py --tinytang loaded sdl_test (578,956 bytes) and ttf_test (1,564,424 bytes) at 187 KB/s, both exiting 0 with every check passing. TinyTang's ae350run <program.elf> [<file>] (ports/bl616/tang_fpga_uart.c, ae350_load.h) loads a program from the card through the boot ROM's TNL1 block protocol, recognises a program's lines by the names TinyNES, TinyGBC, Tiny89, TinyCreature and, from TinyTang 6519c3e, TinyVCMI, waits for '<name> LOAD', sends one data file, whole, when the program prints '<name> WANT <address> <room>', answers 'TinyVCMI FILE' requests (PROT-005), and ends at '<name> EXIT <code>'. From TinyTang c46548b it parses a program against AE350_DDR3_END, 0x7fff0000, and once the boot ROM names itself holds the program and every image of the run (its file, saves, card file replies) to that core's memory: from 0x40000000 to 0x7fff0000 for TinyVCMI, the window its own boot ROM accepts (firmware/boot/load.c, TV_DDR3_BYTES), and below AE350_SDRAM_END, 0x42000000, TinyNES's 32 MiB SDRAM, for every other core, refusing a program that ends past it; earlier builds held every core to 0x42000000 and refused such a program at parse with 'not inside the AE350's SDRAM'. tang_fpga_link_open raises the link to 10 or 5 Mbaud only for a core that reports the rate in register 0x1C (FPGA_LINK_FAST_BAUD, FPGA_REG_LINK_RATE). TinyVCMI's image does not negotiate: before hand-over the link is the DDR3 diagnostics' UART, which answered at 2 Mbaud on an image built with UART_DIV2 = 30, and only the AE350's exts_uart runs at the built rate, so a 5 Mbaud image (UART_DIV2 = 30) is tangloaded, trained and handed over at 2 Mbaud and UART1 is then moved with fpgabaud -raw 5000000, after which the boot ROM's LOAD banner arrives clean; tools/tang_vcmi_up.sh does this, and tools/ddr3_write_probe.py waits for fpgapipe's 'open at' banner before its first request, since a request sent sooner is typed into the shell."
  consequence: "The 2-wire path needs no change to the image to run TinyVCMI's programs, at the same 187 KB/s as 1-wire, and it is the path to the card's game data (root/media/vcmi/data): tools/tang_ae350run.py puts an ELF on the card and runs it under ae350run. A program of up to the DDR3's 1 GiB less 64 KiB can be run this way, which VCMI's engine needs; a 35.7 MB image loads at about the same 187 KB/s, after about 10 s in which ae350run reads the whole file once for its CRC while the boot ROM repeats its LOAD banner. Rates above 2 Mbaud need the image's UART to switch rate and answer register 0x1C, a fabric change."
  sources:
    - "TinyTang commit c46548b, ports/bl616/tang_fpga_uart.c (ae350_run, ae350_past_name, tang_fpga_link_open), ports/bl616/ae350_load.h and ae350_load.c (AE350_SDRAM_END, AE350_DDR3_END, ae350_link_t.end, ae350_elf_parse_within, ae350_send_image), tools/tests/tb_ae350_load.c, and ports/bl616/tdsh_tang_flash.c (tangload, tangget)"
    - "TinyVCMI tools/ddr3_write_probe.py, tools/load_ae350.py (--tinytang), tools/tang_ae350run.py and build/board/ctrl-2wire.log, handover-2wire.log, sdl_test-2wire.log, ttf_test-2wire.log, card_test-5.log to card_test-8.log, big_test-old.log and big_test-1.log, not committed; firmware/apps/big_test; core-log entries 45, 47 and 48"
  verification: "Run on the board on 2026-11-27 (core-log entry 45) after the user rebooted it into 2-wire mode, warm and powered from the host's 5 V over USB-C OTG, and on 2026-11-28 (entry 47), when ae350run ran card_test under TinyTang 44353b6 three times to its EXIT 0, and again (entry 48) when big_test, a 35,705,216-byte image ending at 0x4221f480 with card.c's reply buffer at 0x4220f100, was refused under 44353b6 and ran under c46548b to EXIT 0 with every pad word right and a card read into that buffer right. The 32 MiB window kept for the other cores is checked on the host, not run on the board. Revised 2026-11-28 (entry 47): the 2026-11-27 version recorded that ae350run knew only TinyNES, TinyGBC, Tiny89 and TinyCreature and sent only one whole file per run, as TinyTang 8a52baf did. Revised 2026-11-28 (entry 48): entry 47's version recorded that ae350run served only addresses below 0x42000000. Revised 2026-11-28 (entry 56): the 5 Mbaud bring-up order was added, observed on build/ae350/u2/s2 (card tinyvcmi5.bin), whose training check and hand-over answered at 2 Mbaud and whose boot ROM answered at 5 Mbaud after it; a training check at 5 Mbaud before hand-over was not tried with the corrected probe."

- record_id: PROT-005
  topic_id: PROT
  title: "TinyTang's card file service answers TinyVCMI's stat, directory and ranged-read requests"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "From TinyTang 44353b6, a program running under ae350run asks for card data with one text line, all numbers hex: 'TinyVCMI FILE READ <address> <room> <offset> <length> <path>', 'STAT <address> <room> <path>' or 'LIST <address> <room> <index> <path>', the path relative to /root/media/vcmi with the empty path its root and an absolute path or any '..' refused with -22. ae350_file_service answers by sending, in the boot ROM's TNL1 load protocol to <address>, a 16-byte header of four little-endian words, 'TVF1', status (0 or a negative errno: -2, -5, -20, -21, -22), size and count, then count bytes for READ (the file's bytes from offset, at most length and room less 16) and LIST (records of kind byte, 1 file or 2 directory, 32-bit size, name length byte and name, from entry index on, at most 4 KiB, size being the directory's entry count), and nothing for STAT, whose size is the length and count the kind. A request line that lost bytes while it arrived, by an overflow of UART1's receive FIFO or a drop from the ring (PROT-006), or that ran past ae350run's 320-byte line, is not answered. Names are matched without regard to case, the card being FAT. The card's /root/media/vcmi/data holds Data, Maps and Mp3 from the GOG installer and, from 2026-11-28, VCMI 1.7.5's config (204 files, 1,278,144 bytes) and Mods (388 files, the vcmi mod, 7,427,039 bytes) from MiSTer-VCMI's work/vcmi-src at 6901839, as MiSTer lays them out beside the game data, each file read back equal over the console (tools/tang_put_tree.py, tree SHA-256 c1c5dbf33e3421061cf00ef0189b29f774f8a7b3f37a3751ca54701896faf47c and 2d4571113a486de60327428ca38287f10e06b0940d3fa994b758244d3e04a895). TinyVCMI's firmware/rt/card.c sends these requests for paths under /card, retrying three times with a 4 s wait for each reply and starting a retry with a line end, reads 64 KiB per request into 64 slots of read cache, and returns EROFS for any open for writing. On the board card_test listed the root (data) and data/Data (seven files at the sizes the host's copy has), read H3bitmap.lod's 92-byte header (LOD, type 200, 4,908 entries), its 157,056-byte entry table (CRC-32 11a88b4a), its first entry ADOPBPNL.PCX (9,439 bytes at 320,092, CRC-32 d6fa06dd) and its last, Yog.h3c (70,398 bytes at 102,919,033, CRC-32 933cfb62), every value equal to the host's copy, and read the first MiB (CRC-32 8f25ebe5, equal) in 4,368 ms from the card, 240 KB/s, and 121 ms from the cache, in 33 requests with no retry, identically on three runs. From TinyTang c448406 the same service also answers 'TinyVCMI FILE INPUT <address> <room>' with the keyboard and mouse as TinyTang's desk task last read them (tang_osd_input_take): 16 bytes after the header, dx, dy and wheel as signed little-endian 16-bit sums since the last INPUT, clamped, then the buttons (left 1, right 2, middle 4), the HID boot report's modifier byte, its six usage codes and two zeros, with size the desk's poll count; a room below 32 bytes is refused with -22, and INPUT lines are not echoed to the console. firmware/rt/card.c's tv_card_input sends it; on the board 100 INPUT requests took 2.00 ms each on average, 2.31 ms at worst, against about 10.6 ms for a STAT."
  consequence: "VCMI's file access can go to the card a range at a time: Boost.Filesystem and minizip need only the POSIX calls card.c provides, and its archives' tables and entries come at about 240 KB/s at 2 Mbaud with repeated reads served from the DDR3. Writes need their own layer, since the service is read-only. Each request costs a round trip of about 200 ms on average here, so a program should read in large ranges and keep its cache warm; a damaged request costs a 4 s wait before its retry. The protocol carries no checksum of the request itself, so its integrity rests on ae350run's damage marking (PROT-006)."
  sources:
    - "TinyTang commit 44353b6, ports/bl616/tang_fpga_uart.c (ae350_file_service, ae350_file_path, ae350_reply_bytes, ae350_text, the follow loop in ae350_run) and tools/tests/tb_tang_fpga_uart.c (the card file service checks)"
    - "TinyVCMI firmware/rt/card.c, firmware/rt/include/tv_card.h, firmware/apps/card_test/main.c and tools/tang_ae350run.py; build/board/card_test-5.log to card_test-7.log, not committed; core-log entry 47"
    - "Host reference: MiSTer-VCMI work/h3-extract/Data/H3bitmap.lod (105,724,954 bytes), CRC-32s computed with Python's zlib; MiSTer-VCMI work/vcmi-src at 6901839ae9760dfcd1d5ff2c4aa4ef6968fee752 (config, Mods) and scripts/bundle.sh (data/config, data/Mods)"
    - "TinyVCMI tools/tang_put_tree.py; build/board/put-config.log and put-mods.log, not committed; core-log entry 48"
    - "TinyTang commit c448406, ports/bl616/tang_osd_desk.c (tang_osd_input_take, pointer_frame, keyboard_frame), ports/bl616/tang_fpga_uart.c (the INPUT branch of ae350_file_service, ae350_text) and tools/tests/tb_tang_fpga_uart.c; TinyVCMI firmware/apps/input_probe and build/runs/input_probe-54a.log and input_probe-54b.log, not committed; core-log entry 54"
  verification: "Run on the board on 2026-11-28 (core-log entry 47) in 2-wire mode under TinyTang 44353b6-dirty.131fec9 with the desk layer on, three runs of card_test (ELF of firmware/apps/card_test at this entry's commit) all reporting TinyVCMI CARD OK, 0 wrong and EXIT 0, including the ENOENT and EINVAL refusals; the reply lengths, the refused parent path and the damaged-line rule are also checked on the host, with planted faults caught. The card's copy of H3bitmap.lod was compared only in the ranges read, not whole. Revised 2026-11-28 (entry 48): config and Mods were added to the card and to this record; card_test passed again under TinyTang c46548b. Revised 2026-11-28 (core-log entry 53): card.c now keeps one entry per path, with its STAT answer kept (a missing file included, a failed exchange not) and a stable id under which its 64 KiB blocks stay cached across opens, up to 6,144 blocks (384 MiB) through a hash index, the least recently used taken when full; card_test passed with it and again with a two-block cache that evicts on almost every read. Revised 2026-11-28 (core-log entry 54): the INPUT request was added; input_probe ran on the board under TinyTang c448406-dirty.131fec9 in 2-wire mode, its 100 timed requests all answered, and with the K06 BLE keyboard connected as blecombo it reported the pointer's movement and the keys pressed (usage codes 0x12, 0x50, 0x52, 0x0a, 0x05) as the user used them; no button or wheel change was seen, so those fields are checked only on the host."

- record_id: PROT-006
  topic_id: PROT
  title: "TinyTang's desk layer held interrupts off long enough to lose UART1 receive bytes at 2 Mbaud"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "Up to TinyTang 6519c3e, tang_osd_desk_feed ran the desk layer's terminal emulator, td_vterm_write, over every console write inside taskENTER_CRITICAL, so with the layer on (osd desk status: on, as it is after a boot) each line ae350run echoed from the program held interrupts off while the 80x45 grid was interpreted and scrolled. UART1's receive interrupt (fpga_uart_rx_isr) could not empty the BL616 UART's receive FIFO meanwhile, taken as 32 bytes, about 160 us at 2 Mbaud, and the bytes the A25 sent then were lost: request lines arrived cut short or joined to the next, one damaged STAT parsed as another path and was answered with ENOENT, and a program's EXIT line vanished, while the A25's transmitter, exts_uart, waits on its holding register and has no FIFO to lose. With osd desk off the same program lost nothing in 13 requests. TinyTang 44353b6 runs the feed under vTaskSuspendAll, since no interrupt touches the emulator, counts the FIFO's sticky overflow flag (UART_RX_FIFO_OVERFLOW in UART_FIFO_CONFIG_0, cleared with UART_RX_FIFO_CLR) in the interrupt, reports a run's overflows when ae350run ends, and refuses a file request during which an overflow or a ring drop occurred; with the layer on, three card_test runs then completed 33 requests each with no retry and no overflow reported. At 5 Mbaud, where the FIFO holds 64 us of back-to-back bytes, the loss returned: under TinyTang c448406, firmware/apps/transport_probe, 200 rounds of STAT, READ, INPUT and READ, had 6 of 806 requests damaged with 6 overflows counted. A BL616-side change that drained the FIFO with direct register reads and raised the receive interrupt at one byte instead of eight, with or without the handler in TCM, made it worse, 14 to 29 overflows and no completed run, so the cause is a stall of the receive interrupt by other BL616 work and not the handler's own cost. With the A25 starting its bytes at least 10 us apart (firmware/common/uart.c, TV_UART_PACE_NS, set to 10,000 by firmware/rt/rt.mk for every runtime program), so that the FIFO covers 320 us, three transport_probe runs completed 800 requests each with no retry and no overflow."
  consequence: "Any BL616 code that keeps interrupts off for more than about 160 us loses bytes from a core at 2 Mbaud, and 64 us at 5 Mbaud, so a link rate must be measured against the overflow count ae350run prints. TinyVCMI's programs send only request lines, text and protocol bytes toward the BL616, their bulk data arriving the other way, so spacing what they send costs no throughput and is how a TinyVCMI program runs at 5 Mbaud; a program built outside rt.mk, or with RT_UART_PACE_NS=0, sends back to back. The program-to-BL616 direction has no checksum of its own; a file request is protected by ae350run's damage marking, but other lines a program prints (text, EXIT) can still be lost without notice if an overflow recurs."
  sources:
    - "TinyTang commit 44353b6, ports/bl616/tang_osd_desk.c (tang_osd_desk_feed) and ports/bl616/tang_fpga_uart.c (fpga_uart_rx_isr, s_rx_overflows, ae350_text); 6519c3e for the earlier feed"
    - "Bouffalo SDK 2.3.36 drivers/lhal/include/hardware/uart_reg.h (UART_FIFO_CONFIG_0_OFFSET, UART_RX_FIFO_CLR, UART_RX_FIFO_OVERFLOW)"
    - "TinyVCMI fpga/ae350_ddr3/exts_uart.sv and fpga/ae350_ddr3/top.v (the transmit path); build/board/card_test-2.log to card_test-7.log, not committed; core-log entry 47"
    - "TinyVCMI firmware/apps/transport_probe, firmware/common/uart.c (TV_UART_PACE_NS) and firmware/rt/rt.mk (RT_UART_PACE_NS); build/runs/e56/tp-base-1.log, tp-pace10-1.log to tp-pace10-3.log and tinytang-isr-experiment.patch, and build/runs/transport-probe-*.log, not committed; core-log entry 56"
  verification: "Observed on the board on 2026-11-28 (core-log entry 47): card_test runs under 8a52baf-dirty.bc74fa9 with the layer on lost bytes in both runs that reached the program, one run with osd desk off lost none, and three runs under 44353b6-dirty.131fec9 with the layer on lost none. The FIFO depth of 32 bytes is assumed: the SDK gives the BL616 a 6-bit FIFO count field (UART_RX_FIFO_CNT_MASK), which allows it, and the depth was not confirmed in Bouffalo's reference manual; the length of the emulator's critical section was inferred from the loss and not timed. The overflow counter's clear is checked on the host. Revised 2026-11-28 (core-log entry 56): the earlier version said no overflow had yet been counted on the board; at 5 Mbaud under c448406-dirty.131fec9 ae350run counted 6 in a 806-request transport_probe run, and the BL616-side drain variants, run under c448406-dirty.862255e, counted 5 to 29, while the paced runs under c448406-dirty.131fec9 counted none in 2,400 requests. What stalls the receive interrupt on the BL616 was not identified."

- record_id: PROT-007
  topic_id: PROT
  title: "The core's bus clock must be at least eight times the link's baud rate"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "The Tang core link's transport requires the core's own bus clock to be at least eight times the baud rate it runs at. This is a precondition on the core image, not on the loader: a core whose fabric clock is below the ratio cannot hold the link however the BL616 is configured. The link itself offers 2,000,000 baud and a 5,000,000 fast mode. Those are the only rates both ends make exactly, because the BL616 divides 40 MHz by a whole number (2, 5 and 10 Mbaud; 12 and 16 would really be 13.3)."
  consequence: "TinyVCMI's bus_clk is constrained to 13.333 ns, 75.01 MHz, so 5 Mbaud (15x) is the fastest rate this image may run and 10 Mbaud (7.5x, UART_DIV2 = 15) is excluded: it would need bus_clk at or above 80 MHz, which no seed of the current netlist reaches. A 10 Mbaud core was built and loaded on 2026-11-28 and the link delivered nothing (core-log entry 55). Raising the rate in future therefore means raising bus_clk first, and any change that slows the bus clock narrows the link rate it can carry."
  sources:
    - "Tang-PSX, .ai/core-reference.md (TCTL records), harvested into TinyNES's .ai/core-reference.md as PSX-006"
    - "TinyNES .ai/core-reference.md PSX-006: 'the link is 2 Mbaud with a 5 Mbaud fast mode and needs an iosys clock at least 8x the baud'"
    - "TinyTang ports/bl616/tang_fpga_uart.c: FPGA_LINK_FAST_BAUD and FPGA_LINK_SAFE_BAUD, and the comment that 2, 5 and 10 Mbaud are the only rates both ends make exactly"
    - "TinyVCMI fpga/ae350_ddr3/ae350_sys.sv (UART_DIV2, which sets a bit to UART_DIV2/2 bus clocks), fpga/ae350_ddr3/open.sdc (bus_clk at 13.333 ns); core-log entry 55"
  verification: "The eight-times rule is SOURCED from Tang-PSX's measurements via TinyNES's PSX-006, and the arithmetic was checked against this project's own numbers: 75 MHz against 5 Mbaud is 15x and against 10 Mbaud is 7.5x. The 10 Mbaud exclusion was confirmed on the board on 2026-11-28, when the UART_DIV2 = 15 image (build/ae350/u1/s3) was loaded and answered neither text nor register reads, while the same board and the same session answered at 5 Mbaud with 483 KB/s on card_test. The rule was not independently measured by sweeping bus_clk, so the boundary is the cited one and not this project's own sweep."

- record_id: VCMI-001
  topic_id: VCMI
  title: "MiSTer-VCMI source baseline"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "MiSTer-VCMI pins VCMI release 1.7.5 at commit 6901839ae9760dfcd1d5ff2c4aa4ef6968fee752. It cross-builds the client and server for 32-bit ARM Linux with SDL2, SDL2_image, SDL2_mixer, SDL2_ttf, Boost, zlib, minizip-ng, oneTBB and libsquish, while disabling components not needed by that target."
  consequence: "VCMI 1.7.5 and the MiSTer port's feature cuts are the initial software reference, not an automatic AE350 build recipe. Every OS, threading, filesystem, dynamic-loading and library dependency must be classified before the engine can run in the TinyNES-style bare-metal environment."
  sources:
    - "MiSTer-VCMI commit 76e1e1c, scripts/env.sh, scripts/build-deps.sh and scripts/build-vcmi.sh"
    - "MiSTer-VCMI commit 76e1e1c, ATTRIBUTIONS.md: VCMI"
  verification: "The pinned source, dependency versions and disabled features were read from the completed MiSTer port."

- record_id: VCMI-002
  topic_id: VCMI
  title: "Measured MiSTer-VCMI memory footprint"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "MiSTer-VCMI reports roughly 100 to 115 MB resident at 800x600 on a dual Cortex-A9 Linux system with about 492 MiB visible RAM. This is an observed port footprint, not an upstream VCMI minimum-memory specification."
  consequence: "The existing 32 MiB SDR SDRAM is insufficient and the user-reported 64 MiB physical SDR SDRAM capacity is not a qualified full-VCMI target. A bare-metal AE350 port may remove Linux and shared-library overhead, but no evidence yet shows that it can reduce the engine below 64 MiB; open DDR3 is therefore the approved capacity path."
  sources:
    - "MiSTer-VCMI commit 76e1e1c, README.md: Performance"
    - "MiSTer-VCMI commit 76e1e1c, .ai/core.md: Target Environment"
  verification: "The figure was measured by the prior completed project and reported in its user-facing README. TinyVCMI must add its own allocation and high-water measurements once any engine subset runs."

- record_id: VCMI-003
  topic_id: VCMI
  title: "Single-player VCMI 1.7.5 keeps the client and server in one process"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "NetworkHandler::createInternalConnection builds an InternalConnection, which carries packets between the client and the local server in memory and posts the client's connection callback on the io_context (lib/network/NetworkHandler.cpp:99-108, lib/network/NetworkConnection.h:49-64). A local game uses it (client/ServerRunner.cpp:91); TCP is created only by createServerTCP for multiplayer and the lobby. boost::asio::io_context is the event loop and timer type (lib/network/NetworkInterface.h:27)."
  consequence: "A bare-metal single-player port needs no TCP stack, no sockets and no network device; it needs an io_context replacement that runs posted handlers and timers over the cooperative scheduler. Multiplayer and the lobby stay out of scope, and the Asio-dependent code that only they use need not be ported."
  sources:
    - "MiSTer-VCMI commit 76e1e1c, work/vcmi-src at VCMI 1.7.5 commit 6901839e: lib/network/NetworkHandler.cpp, lib/network/NetworkConnection.h, lib/network/NetworkInterface.h, client/ServerRunner.cpp"
  verification: "Read from the pinned source on 2026-11-25. The in-process path has not been executed on the AE350, and Asio's timer implementation may still need a polling reactor rather than a file descriptor."

- record_id: VCMI-004
  topic_id: VCMI
  title: "VCMI draws into the software renderer's texture through an aliased surface"
  status: VERIFIED
  verified_date: 2026-11-27
  statement: "ScreenHandler::setupRenderer creates one ARGB8888 streaming texture and, when SDL_GetRendererInfo names the renderer software, locks it and rebuilds the screen as an SDL_CreateRGBSurfaceFrom over the locked pixels; the surface is then SDL_PREALLOC, so the engine draws directly into the texture's memory and updateScreenTexture skips SDL_UpdateTexture for it. presentScreenTexture takes the interface mutex, does RenderCopy of the whole texture and RenderPresent; CursorSoftware uploads a separate small cursor texture. Each frame WindowHandler::simpleRedraw draws only the top window into that same screen surface (windowsStack.back()->show), and a whole-screen redraw happens only when one is requested, so the surface keeps its content from frame to frame for the whole run."
  consequence: "The per-frame upload is already gone, but the full-frame RenderCopy remains, 123.9 of a 183.4 ms frame on the AE350 (core-log entry 42). It cannot become a two-page flip, because the screen surface is one persistent buffer that VCMI updates in place. TinyVCMI therefore shows that buffer itself: the tinyvcmi driver is single-buffered and firmware/sdl/sdl2-tinyvcmi-zerocopy.patch makes a window-sized streaming texture over the shown page and skips copying it onto itself, which cut the frame to 57.1 ms for a full redraw and 3.05 ms for one that changes only a 128-pixel box, at the cost of a torn picture while a whole-screen redraw is in progress (entry 43). The remaining cost is the engine's own drawing into the DDR3, which AE350-006 bounds."
  sources:
    - "MiSTer-VCMI commit 76e1e1c, work/vcmi-src at VCMI 1.7.5 commit 6901839e: client/renderSDL/ScreenHandler.cpp:443-461 and 675-726, client/renderSDL/CursorSoftware.cpp:72, client/gui/WindowHandler.cpp:115-131"
    - "TinyVCMI firmware/apps/sdl_test/main.c, firmware/sdl/SDL_tinyvcmivideo.c and firmware/sdl/sdl2-tinyvcmi-zerocopy.patch; core-log entries 42 and 43"
  verification: "Read from the pinned source on 2026-11-25, and simpleRedraw on 2026-11-27. Not established: whether every screen-size change path preserves the alias, which the port will exercise as soon as the engine runs at a second resolution. Revised 2026-11-27 (entries 42 and 43): the 2026-11-25 consequence proposed allocating the texture in the frame buffer and making RenderCopy a page flip, which VCMI's persistent screen surface rules out; the measured single-buffered present replaces it."

- record_id: VCMI-005
  topic_id: VCMI
  title: "VCMI 1.7.5 dependency inventory against the AE350 runtime"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "In client and lib at VCMI 1.7.5: 14 std::thread construction sites in 13 files, oneTBB in 26 files, and no Boost.Thread or SDL_Thread; boost::filesystem in 92 files and std::filesystem in one; boost::locale in one file and boost::date_time in one; minizip in the archive readers and the zip saver; 260 distinct SDL_ symbols and 49 TTF_, IMG_ or Mix_ symbols; double in 110 files and float in 91, with seven of the 27 renderSDL files using one or the other. The build is C++20, static, with exceptions and RTTI, and MiSTer disables the launcher, editor, lobby, tests, ffmpeg video, translations, MMAI, Discord, InnoExtract, git version, precompiled headers, Lua and ERM."
  consequence: "The runtime must supply cooperative threads, a read-only file layer with directory enumeration, an event loop, SDL2 with a software renderer, and enough soft-float throughput for the engine's arithmetic; Boost.Locale and Boost.DateTime can be replaced rather than ported because each appears in one file. This answers GAP-004 at the source level; the runtime contract is settled only when the engine links and runs."
  sources:
    - "MiSTer-VCMI commit 76e1e1c, work/vcmi-src at VCMI 1.7.5 commit 6901839e: counts by grep over client/ and lib/"
    - "MiSTer-VCMI commit 76e1e1c, scripts/env.sh (dependency versions) and scripts/build-vcmi.sh (CMake options)"
    - "MiSTer-VCMI commit 76e1e1c, README.md: Performance (30 fps menus, 43 to 59 fps on the map at 800x600)"
  verification: "Counted on 2026-11-25 against the pinned tree, whose VCMI commit 6901839e matches VCMI-001. The counts are file and symbol counts, not call-path analysis; the thread sites that a single-player run actually starts were read individually."

- record_id: TOOL-001
  topic_id: TOOL
  title: "Current open flow supports the AE350 SoC but not a complete DDR3 PHY"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "The aquasock GW5AST open flow used by TinyNES combines Yosys, nextpnr-himbaechel and Apicula support for the revision-C device, AE350 timing, clocks, SDR SDRAM, HDMI and packing. The current local nextpnr fork has GW5A IODELAY work but lacks a qualified complete implementation of the generated x32 DDR3 PHY's DQS, DDRDLL and memory serializer/deserializer placement and bitstream behavior."
  consequence: "The first TinyVCMI engineering milestone is not application porting. It is an isolated open-flow DDR3 proof that adds or verifies the missing primitive and routing support, calibrates, tests increasing address ranges, and produces deterministic diagnostics before the AE350 or video shares the port."
  sources:
    - "TinyNES commit 0a1ba9e, tools/build_ae350_soc.sh and .ai/core-reference.md TOOL-020 through TOOL-023"
    - "nextpnr-himbaechel commit 8be8657, himbaechel/uarch/gowin"
    - "OSS CAD Suite local Yosys Gowin cell declarations, cells_xtra_gw5a.v"
  verification: "TinyNES proves the stated open-flow features on hardware. Direct inspection of the current backend and the Gowin post-PnR primitive list establishes the DDR3 support gap; no open DDR3 image has been built or tested."

- record_id: TOOL-002
  topic_id: TOOL
  title: "Primitive-level boundary of the current GW5AST DDR3 open flow"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "Yosys 0.52 declares DDRDLL, DQS, OSER8_MEM, IDES8_MEM, IODELAY and CLKDIV for GW5A synthesis. With the aquasock/nextpnr epic/gw5ast138c tree and Apicula commit 8918f14, isolated GW5AST-138C probes place and route static IODELAY, CLKDIV and the bottom-left DDRDLL master, while DQS, OSER8_MEM and IDES8_MEM still fail. Those three are placed at IOLOGIC sites, and the GW5AST-138C chipdb port map for those sites (tile types 229 to 232 and 243, 54 pins) covers 17 of OSER8_MEM's 18 pins (missing TCLK), 13 of IDES8_MEM's 16 (missing ICLK, WADDR, RADDR) and only 3 of DQS's 24 (missing DQSIN and every control and status pin), so the boundary is unnamed wires at the site rather than a missing BEL type. The qualified vendor reference contains one DDRDLL, four DQS, 40 OSER8_MEM, 32 IDES8_MEM, 32 IODELAY and one CLKDIV."
  consequence: "The remaining primitive boundary is DQS and the two memory serializers, whose missing site wires must be measured before any BEL is written for them, since a BEL built on the 54-pin map would invent the control connections. Support follows at one x8 lane before expanding to x32. DDRDLL placement and parameter packing exist for one site only; LOCK and the DQS are placeable and routable as of 2026-10-23, but no open-flow image containing either has been packed, so no lock-and-step evidence exists yet. Static IODELAY support does not establish dynamic calibration support."
  sources:
    - "Yosys 0.52, share/yosys/gowin/cells_xtra_gw5a.v"
    - "aquasock/nextpnr branch epic/gw5ast138c; binary nextpnr-0.11.1-65-g7d1b131c produced the 2026-10-22 evidence, and 8be8657b is the commit at the tip of that tree (not the binary's own describe)"
    - "Apicula commit 8918f14, apycula/GW5AST-138C.msgpack.xz and apycula/gowin_pack.py"
    - "TinyVCMI docs/ddr3-open-flow.md: DDRDLL reverse-engineering and open-flow implementation"
    - "Tang-PSX Gowin EDA 1.9.11.03 post-PnR simulation model, ddr3_memory_interface.vo"
    - "TinyVCMI tools/ddr3_openflow_preflight.sh and fpga/ddr3_phy_probe/ddr3_phy_probe.sv"
  verification: "The deterministic TinyVCMI preflight synthesized all six probes on 2026-10-22, reproduced the four no-BEL failures, and routed IODELAY and CLKDIV. A separate DDR-free open-flow image passed simulation, synthesis, placement, routing and packing, then was SRAM-loaded on the target and answered TinyTang core ID 0x56 at 2 Mbaud. Revised 2026-10-22 after the DDRDLL bel was added: the same preflight now reports DDRDLL PASS/PASS, with DQS, OSER8_MEM and IDES8_MEM unchanged, and the earlier citation of commit 8be8657b is corrected because the binary that produced the evidence self-reports 7d1b131c. DQS and the two memory serializers have not been implemented or tested. Revised 2026-10-23: the DQS site is tile (81,5), type 241, which carries no bels at all, and its control and status wires have since been measured by matched vendor pairs and are recorded in TOOL-007; the 54-pin IOLOGIC map statement above remains true of the chipdb. Revised 2026-10-23 after the DQS bel and dedicated links were added to the generator: the preflight's DQS probe was changed to the smallest lane the vendor accepts, a DDRDLL on DLLSTEP and DQSIN on pin Y3, and now reports DQS PASS beside DDRDLL, IODELAY and CLKDIV, with OSER8_MEM and IDES8_MEM still GAP. Revised again 2026-10-23: Apicula packs the DQS (get_DQS_fuses) and matches the vendor in table 58 when run in-process by tools/dqs_pack_check.py, but no image containing a DQS can be written while the packer's DDR3-bank guard refuses every bank 6/7 pad outside a declared DDR context, and that guard has no switch. Revised again 2026-10-23: the OSER8_MEM and IDES8_MEM probes are now lane-0 designs on Y3 and Y4 and pass, so the preflight reports all six primitives PASS. Revised 2026-10-23: the nextpnr fork models the DQS sites, dedicated links and serializer positions of all four lanes, locks each DQS to its strobe pad's site in pack_dqs, and tools/lane_open_build.py places and routes all 210 lane vendor designs as expected. Revised again 2026-10-23: Apicula packs the DQS of all four sites by table-58 key and the forty serializer positions, and tools/lane_open_build.py --pack passes 188 in-process packer checks against the vendor across the four lanes."

- record_id: TOOL-003
  topic_id: TOOL
  title: "Measured GW5AST-138C DDRDLL master sites, cells, features and ports"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "Gowin EDA 1.9.11.03 exposes four DDRDLL master placement macros, DDRDLLM_TL, DDRDLLM_TR, DDRDLLM_BL and DDRDLLM_BR. Vendor bitstreams localize their configuration to cells (0,0), (0,181), (108,0) and (108,181). The primitive is a two-cell macro: at the bottom-left master the port wires land in the column-1 tile, the vendor's one-based cell (109,2), while every configuration fuse sits in the corner cell (108,0). At that site CODESCAL 111 selects DLL0 feature 12 and 000 selects none, SCAL_EN TRUE feature 13, DIV_SEL 1 feature 14 and DLL_FORCE TRUE feature 15. The port map is CLKIN to CLK0, STOP to A6, RESET to LSR0, UPDNCNTL to A5 and STEP[0:7] to Q0 through Q7. LOCK reaches no configurable wire: with LOCK open the bitstream changes only on the row-99 track of column 1, wire Q7 driving E820, which is the recorded tap (100,2,Q7). The vendor baseline also sets DLL0 features 5, 17, 18 and 19 plus corner bits (1,12) and (9,13), none of which any parameter sweep moved."
  consequence: "Open-flow support can be built and has been built from this evidence for the bottom-left master: a bel on the port tile, a symbolic DDRDLLM_BL macro, and packing that writes the measured DLL0 features in the configuration cell, and, since 2026-10-23, a LOCK pin on a fuse-free node joined to Q7 of cell (99,1). Two things stay open and are not claims about the silicon: the other three masters' port tiles are unmeasured, and the six default corner bits are unexplained. No DDRDLL image has been built for or tested on hardware."
  sources:
    - "TinyVCMI tools/ddrdll_oracle and tools/run_ddrdll_oracle.sh"
    - "TinyVCMI docs/ddr3-open-flow.md: DDRDLL reverse-engineering and open-flow implementation"
    - "Gowin EDA 1.9.11.03 GW5AST-138C.fse and GW5AST-138C.dat"
    - "Apicula commit 8918f14, apycula/attrids.py, apycula/chipdb.py and apycula/dat_parser.py"
    - "aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/{gowin_arch_gen.py,cst.cc,constids.inc}"
    - "aquasock/apicula branch epic/gw5ast138c, apycula/gowin_pack.py get_DDRDLL_fuses"
  verification: "Eight offline vendor builds covered all four master placements and isolated CODESCAL, SCAL_EN, DIV_SEL and DLL_FORCE changes, and the BL deltas were re-derived from the raw bitstreams rather than the tile tables. Revised 2026-10-22: three further offline builds isolated the ports and LOCK (constants on STOP, UPDNCNTL and RESET; LOCK open; STEP open). The corner DLL0 tables agree with the TL, BL and BR baselines on features 12 to 15; TR's table has no entry for feature 12 or 13. The open-flow path reproduces the four measured feature sets and sets none of the three unset bits, which shows the packing is derived from the measurement; it does not show the primitive works. No Tang access occurred. Revised 2026-10-23: LOCK now has a pin on a fuse-free node to Q7 of cell (99,1), and the preflight's DDRDLL probe routes it through X1Y99/E820 <- Q7, the pip the vendor sets when LOCK is routed. Revised 2026-10-24: the corner bits (1,12) and (9,13) are the unused-pin DRIVE and DRIVE_LEVEL of the corner cell's bank-6 pad (TOOL-013), not DDRDLL configuration; DLL0 features 5, 17, 18 and 19 remain unattributed and are written under a declared DDR3 context because the vendor sets them in every build with a DDRDLL (TOOL-016). Revised again 2026-10-24: tools/ddrdll_port_probe.py --check asserts 19 vendor builds. Feature 5 is CLKIN from the port tile's CLK0: when the DLL's clock also drives a CLKDIV at LEFTSIDE[4+n], the vendor drops the GB10 -> CLK0 pip and sets features 21 and 4-n instead, at any frequency and from a pin or a PLL, so the port map's CLKIN has two sources. STOP, UPDNCNTL and RESET as constants, signals or inverted signals, clock constraints from 20 to 2.5 ns and a PLL clock at 50 to 400 MHz move no feature, except that an inverted RESET clears feature 19. Features 17, 18 and 19 remain unattributed. The open flow models both sources (TOOL-018)."

- record_id: TOOL-004
  topic_id: TOOL
  title: "The open-flow DDRDLL produces no tap code on hardware"
  status: VERIFIED
  verified_date: 2026-10-22
  statement: "An open-flow image carrying one DDRDLL at the measured bottom-left site, a 2 Mbaud TinyTang responder and a free-running counter was loaded into SRAM on 2026-10-22. The core answered core ID 0x56 and a query frame returning STEP with the counter. The counter advanced on every query while STEP read 0x00 in all of: STOP low with UPDNCNTL low, STOP low with UPDNCNTL high, STOP high with either UPDNCNTL level, and STOP low with UPDNCNTL low with the six vendor-default corner bits packed. The same source built by Gowin EDA 1.9.11.03 behaves identically: loaded at 4,330,802 bytes it answers core ID 0x56 and also reports STEP 0x00 with its counter advancing. Clocking the descriptor from an on-die PLL at 350 MHz -- 700 MHz VCO, CLKOUT0 divided by two, timing met at 350.02 MHz and PLL lock read as 1 -- still reports STEP 0x00 while both the 50 MHz and the 350 MHz domain counters advance. A further build moved STOP and UPDNCNTL both high, matching a working controller, and ran the PLL at the DDR3 memory clock, 50 MHz x16 / 2 = 400 MHz with timing met at 467 MHz reported; three reads again returned STEP 0x00 with lock 1 and both counters advancing. A vendor-built image adding one DQS block with DLLSTEP fed from the DLL, its DQSIN on non-DDR3 pin K21, also returned STEP 0x00 in three reads while the lane's own outputs were live. Driving UPDNCNTL as a pulse -- low for 16 of every 65536 fast cycles, the usage both the proven controller and the vendored LiteDRAM PHY follow -- returned STEP 0x00 as well. Gowin's own model of the primitive, IDE/simlib/gw5a/prim_sim.v, predicts 200 (0xC8) for a 50 MHz CLKIN with SCAL_EN FALSE, and that prediction does not hold on the silicon."
  consequence: "The tap value is a property of the primitive at this clock period, not of this project's toolchain: placement, port mapping and packed fuses produce the same observable as the vendor's own bitstream. A lock-and-step diagnostic still cannot be scheduled from STEP, and the plausible physical explanation -- that a DDR3-800 delay loop has nothing to report against a 20 ns clock -- is a hypothesis no test has yet checked, because the primitive has never been clocked at the rate it is meant to serve. The remaining structural difference from a working controller is the PHY around the primitive -- the distributed memory clock, the four DQS blocks and the init FSM -- and and a DQS beside the DLL does not change the reading either, and neither does pulsing UPDNCNTL. Six configurations across two toolchains have produced no tap code, so STEP is not a usable milestone signal and the primitive is evidently only meaningful inside the PHY that surrounds it, which also means LOCK cannot be observed in isolation. No DDR3 capacity or timing conclusion follows from this result."
  sources:
    - "TinyVCMI fpga/ddrdll_liveness/ddrdll_liveness.sv, tools/build_ddrdll_liveness.sh, tools/tang_console.py"
    - "TinyVCMI docs/ddr3-open-flow.md: hardware observation"
    - "Gowin EDA 1.9.11.03, IDE/simlib/gw5a/prim_sim.v, module DDRDLL"
  verification: "Four builds of one parameterised design were loaded in turn, each answering over the link; the reply carries a free-running counter that advanced between queries, which separates a silent primitive from a silent link. CLKIN was confirmed to be the port tile's CLK0 wire from the vendor const-input build's GB10 to CLK0 pip. No pin was probed and no DDR3 package pin was driven or exposed. Revised 2026-10-22 after the vendor reference: the identical source built by Gowin EDA reports the same zero, which removes this project's packing from the list of causes, and Gowin's .bin was verified to be the .fs data lines packed eight bits to a byte, so both images load raw with no conversion. Revised again after the PLL run: at 350 MHz with lock asserted and the fast counter proven moving, STEP is still zero, so the clock-period explanation is disproved at that rate and only an untested claim about 400 MHz specifically would survive it. Revised 2026-10-24: every image above, open-flow and vendor, clocked the DLL from the port tile's CLK0, DLL0 feature 5, because none had a CLKDIV on the DLL's clock; the proven controller clocks it from its CLKDIV's HCLK lane 0, features 21 and 4 (TOOL-003). The PHY bring-up image, clocked that way, reads STEP 0x2c in both its vendor and its open-flow build (TOOL-018). The zero above therefore stands as a measurement of the CLK0-clocked DLL only, and the hypothesis that the DLL needs the PHY around it is narrowed to its clock source, which an isolated DLL with a CLKDIV on its clock could test."

- record_id: TOOL-005
  topic_id: TOOL
  title: "How the hardware-proven vendor DDR3 controller drives the DDRDLL"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "The vendor DDR3 IP netlist kept by Tang-PSX places its DDRDLL at DDRDLLM_BL and instantiates it as CLKIN=memory_clk, STOP=the inverse of pll_lock, RESET=dll_rsti, UPDNCNTL=uddcntln, with STEP driving DLLSTEP on all four DQS blocks and also being registered into the 100 MHz domain, with CODESCAL 111, SCAL_EN FALSE, DIV_SEL 0 and DLL_FORCE FALSE. UPDNCNTL is driven by the init state machine rather than held at a level, and STOP reads 0 during normal operation because the LUT1 driving it, n2457_s2 with INIT=2'h1, inverts the active-high pll_lock. dll_rsti and uddcntln are flops on the IP's 50 MHz clk, preset by its reset. The same memory_clk drives the PHY's single CLKDIV, fclkdiv at LEFTSIDE[4] with DIV_MODE 4, whose output is every lane's PCLK, and the bitstream clocks the DLL from that CLKDIV's HCLK lane 0 (DLL0 features 21 and 4) with all four DQS on lane 0. The DQS blocks have no output back to the DLL. Its start-up order, including the memory-clock stop through the PLL's ENCLK2, is TOOL-019."
  consequence: "This is the reference behaviour for an open-flow PHY: same master site, same four parameters this project packs, and a control sequence rather than static levels. Because the only coupling from DQS to the DLL is one way, an isolated DDRDLL with no PHY around it is not demonstrated to run by this design, which is consistent with this project's STEP readings and means a standalone lock-and-step diagnostic may not be physically meaningful."
  sources:
    - "Tang-PSX build/ddr3-vendor/ip/ddr3_memory_interface/ddr3_memory_interface.vo, DDRDLL instance gw3_top/u_ddr_phy_top/u_dll and the four DQS instances"
    - "Tang-PSX gateware/ddr3_vendor/tang_psx_ddr3.cst, INS_LOC u_dll DDRDLLM_BL"
    - "Tang-PSX gateware/gowin_ddr3.py, PLL_INIT feeding pll_lock"
    - "Tang-PSX third_party/litedram/litedram/phy/gw5ddrphy.py, GW5DDRPHYInit (BSD-2-Clause, upstream, not hardware-proven here)"
  verification: "Read directly from the vendored post-place-and-route netlist and the constraint file on 2026-10-23, cross-checked against TinyVCMI TOOL-002 for the site and TOOL-003 for the parameters. The LiteDRAM PHY's own DDR3 attempt in Tang-PSX never deployed because every placement variant failed setup timing, so its sequence is a design intent, not a hardware result. Revised 2026-10-24: the STOP driver was re-read as LUT1 n2457_s2, INIT=2'h1, an inverter, which corrects the earlier reading of a buffer that held STOP at 1; the CLKDIV, its LEFTSIDE[4] placement and the 50 MHz control flops were read from build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo and tang_psx_ddr3.cst, and the DLL0 features and the empty DQS lane fields were decoded from build/ddr3-vendor/place1/impl/pnr/tang_psx_ddr3.fs."

- record_id: TOOL-006
  topic_id: TOOL
  title: "The memory-mode IOLOGIC primitives are one lane complex"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "In the hardware-proven vendor DDR3 netlist every one of the 40 OSER8_MEM instances takes TCLK from its own lane's DQS output, dqsw0 for nine per lane and dqsw270 for the tenth, and Gowin EDA rejects driving TCLK from an ordinary pin because TCLK_SOURCE is DQSW or DQSW270, and it refuses to build a DQS at all unless its DLLSTEP pin is driven by a DDRDLL instance, answering PR0015. Per lane the vendor instantiates one DQS, ten OSER8_MEM and eight IDES8_MEM, which is where the inventory's 4, 40 and 32 counts come from."
  consequence: "TCLK, DLLSTEP and the DQSW group are not fabric wires to be named; they are dedicated connections inside a lane between the DQS block and the serializers beside it. The unit of implementation is therefore the lane complex, and the chip database has to express those internal connections rather than three independent BELs, exactly as the DDRDLL LOCK output needs a dedicated path. Measuring three separate wire names would be measuring something that does not exist."
  sources:
    - "Tang-PSX build/ddr3-vendor/ip/ddr3_memory_interface/ddr3_memory_interface.vo, the 40 OSER8_MEM TCLK connections and per-lane instance counts"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v, module OSER8_MEM TCLK_SOURCE parameter"
    - "Gowin EDA 1.9.11.03 error CK2060 observed when TCLK was driven from a pin in TinyVCMI build/meas_oser/oser"
  verification: "Read from the vendored post-place-and-route netlist and confirmed against two vendor build attempts: one that Gowin refused for driving TCLK from a pin, and one it refused for a DQS without a DDRDLL on DLLSTEP. The four-lane split was checked by counting instances per data_lane_gen index. Revised 2026-10-23: tools/dq_lane_probe.py drove ICLK, WADDR, RADDR and TCLK each from a fabric register in otherwise proven lane designs and Gowin refused all four with CK2060, while the proven wiring built; the hard-wired set is therefore TCLK, ICLK, WADDR and RADDR from the DQS plus DLLSTEP from the DDRDLL."

- record_id: TOOL-007
  topic_id: TOOL
  title: "Measured GW5AST-138C DQS site wires"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "With DQS at the site Gowin EDA 1.9.11.03 assigns beside board pin Y3, the control and status pins are in tile (81,5), type 241, which has no bels. Inputs: RDIR A0, RLOADN A1, RMOVE A2, READ[0:3] A3 A4 A5 A7, WDIR B0, WLOADN B1, WMOVE B2, HOLD B3, RCLKSEL[0:2] C0 C1 C2, WSTEP[0:7] D3 D4 D5 D7 CLK2 LSR2 CE1 CE2, PCLK CLK0 and RESET LSR0. Outputs: DQSR90 Q0, DQSW270 Q1, RPOINT[1] Q2, WPOINT[1] Q3, RVALID Q5, RFLAG Q6, WFLAG Q7, DQSW0 F1, RPOINT[0] F2, WPOINT[0] F3, RPOINT[2] F4, WPOINT[2] F5 and RBURST F6. DLLSTEP accepts only a DDRDLL STEP (PR0015). DQSIN accepts only a DQS pad buffer (PR0014, CK3001); in the proven vendor netlist ELVDS_IOBUF.O drives it directly, and Y3 is IOL69A, whose ordinary input wire is F6 in tile (68,0). FCLK has no fabric pin. It is a sink of the left HCLK block whose fabric-entry tile is (81,0), where CLK1, CLK2 and LSR2 are the lane entries L2HCLK21, L2HCLK22 and L2HCLK23; a register source routed lane 2 (HCLK_MUX_BETA22 <- L2HCLK22, HCLK_BUF_BI22 <- HCLK_MUX_BETA22, HCLK_MUX_ALPHA22 <- HCLK_BUF_BO22) and the board clock lane 3, and the DQS selects the lane in longfuses table 58 of tile (72,0), type 64: keys 38 and 41, fuses (20,108) and (20,107), for lane 2, and keys 39 and 42, adding (20,56) and (20,53), for lane 3. No FCLK fuse changes in (81,5). Table 58 exists at 24 cells, eight on each long edge and eight on the bottom, one per byte group."
  consequence: "The DQS bel's control and status pins can be written for tile (81,5) from measured wires, and the tile holds no DQS configuration; that is recorded in TOOL-008. Three connections are not ordinary portmap entries and must be modelled before the bel is complete: DLLSTEP as an internal net from the DDRDLL, DQSIN as a fuse-free path from the pad tile (68,0), and FCLK, which needs pips from the HCLK lanes carrying table-58 select fuses at the byte group's config tile, in the way IOLOGIC FCLK already has HCLK pips. The keys form two identical two-bit fields holding the lane number; all four lanes are measured in TOOL-008, and lane 0 sets no fuse, so it cannot be told apart from an unclocked block by fuses. This selector is separate from IOLOGIC FCLKSEL, which on this device reaches lanes 0 and 2 only. The macro is multi-tile because of those three, not because of its outputs."
  sources:
    - "TinyVCMI tools/dqs_map_check.py, tools/dqs_port_probe.py, tools/dqs_output_probe.py and tools/fs_site_diff.py"
    - "TinyVCMI docs/ddr3-open-flow.md: DQS site pin measurement"
    - "Apicula commit 1d43011, apycula/GW5AST-138C.msgpack.xz: tile type 241 pips, hclk_pips at (81,0), nodes HCLK2_L2HCLK21 to 23, and tile type 64 longfuses unknown_58"
    - "Tang-PSX build/ddr3-vendor/ip/ddr3_memory_interface/ddr3_memory_interface.vo, ELVDS_IOBUF to DQS.DQSIN"
  verification: "tools/dqs_map_check.py re-derived every entry on 2026-10-23 from the matched pairs in build/dqs_routed, build/dqs_clock and build/dqs_outputs by exact mux state and passed: each input pair changes exactly one site-input destination, and each of ten outputs changes exactly one destination in (81,5), selecting the listed wire. DQSR90, DQSW270 and RVALID change no fuse in (81,5); their wires are inferred because the first hop's mux is in its zero state, which itself selects Q0, Q1 and Q5, and their next hops match those of measured siblings through the same destinations. That inference relies on the chipdb's zero-state encoding and is not a direct measurement. The same check corrected an earlier reading that placed those three outputs at (69,7) and (81,1), which are downstream hops, and withdrew FCLK -> CLK2 at (81,0) as a measurement. No hardware was accessed. Revised 2026-10-23: both FCLK pairs were rebuilt from the current probe template in build/fclk_rebuild and are fuse-identical to the earlier clock pair, which shows the vendor tool is deterministic and that the earlier CLK1 reading came from a template change; decoding (81,0) through hclk_pips accounts for every changed fuse there as one lane's chain, (72,0)'s only changed fuses are the table-58 entries above, and tools/dqs_map_check.py asserts all three for both pairs. Revised again 2026-10-23: lanes 0 and 1 were measured with pinned CLKDIV designs and match the field reading, and the per-port constant bits of docs/ddr3-open-flow.md were shown to be routing, which removed them from the consequence."

- record_id: TOOL-008
  topic_id: TOOL
  title: "Measured GW5AST-138C DQS configuration encoding"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "For the DQS beside board pin Y3, Gowin EDA 1.9.11.03 writes every configuration fuse into longfuses table 58 of tile (72,0), type 64, and none into the DQS site tile (81,5). In that tile's coordinates: presence (20,57) (20,58) (20,59) (20,62) (20,63) (20,68) (20,73) (20,91); FIFO_MODE_SEL 1 = (20,36) (20,67); RD_PNTR bit 0 = (20,64), bit 1 = (20,49), bit 2 = (20,52); DQS_MODE X1 = none, X2_DDR2 = (20,79), X2_DDR3 = (20,78), X4 = (20,78) (20,79), X2_DDR3_EXT = (20,78) (20,90); HWL true = (20,103); FCLK on HCLK lane 0 = none, lane 1 = (20,53) (20,56), lane 2 = (20,107) (20,108), lane 3 = all four. Table 58 exists at 24 cells: rows 9, 18, 36, 45, 63, 72, 90 and 99 of both long edges and eight on the bottom edge. Only CLKDIV accepts INS_LOC LEFTSIDE[n] for lane pinning; CLKDIV2 and DHCE are refused with CT2001."
  consequence: "A packer can write a DQS's whole configuration from this table without naming physical fuse coordinates: the presence fuses, the four parameters and the FCLK lane are selected by table key at the byte group's config tile, in the same shape as the DDRDLL's DLL0 features. Lane 0 sets nothing and therefore reads like an unclocked block. The presence fuses were constant across every design tried, but every design used the same DQS ports, so their dependence on port usage is untested. TOOL-012 verifies the same semantic keys at all four onboard DDR3 byte groups; the other twenty table-58 cells remain unmeasured. The Apicula fork packs the encoding as get_DQS_fuses at all four byte groups, holding it as the table-58 keys presence 11 12 17 18 21 22 23 29, FIFO_MODE_SEL 10 19, RD_PNTR 13 14 15, DQS_MODE X2_DDR2 31 35, X2_DDR3 32, X4 36, X2_DDR3_EXT 33 34, HWL 30 and FCLK lanes 1 to 3 as 37 40, 38 41 and 39 42."
  sources:
    - "TinyVCMI tools/dqs_param_probe.py (designs, --report, --check) and tools/fs_attribute.py"
    - "TinyVCMI docs/ddr3-open-flow.md: DQS configuration: longfuses table 58"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v, module DQS parameter list"
    - "Apicula commit 1d43011, apycula/GW5AST-138C.msgpack.xz: tile type 64 longfuses unknown_58 and hclk_pips at (81,0); apycula/chipdb.py P1.T08d LEFTSIDE convention"
  verification: "Fifteen vendor builds on 2026-10-23 in build/dqs_b1: a base, nine single-parameter variants, a design without the DQS and four pinned-lane designs. tools/fs_attribute.py attributed each variant's full difference from the base with no unattributed fuse, and every change outside routing, global clock and HCLK fell in table 58 at (72,0). tools/dqs_param_probe.py --check asserts the exact table-58 fuse set of all fifteen builds, each lane design's BETA, BUF and ALPHA chain at (81,0), and zero unattributed fuses, and passed. The same attribution showed that the per-port constant bits recorded earlier at (81,5) are routing: the HOLD constant pair's eight bits are the B3 input mux choosing VCC through W240 or GND through X04. No hardware was accessed. Revised 2026-10-23: tools/dqs_pack_check.py ran the Apicula packer in-process on all twelve B1 designs built in the open flow; its table-58 fuses equal this encoding in every case and the vendor build outside the lane field, exactly where the lanes agree, and lanes 1 to 3 were checked through --fclk-lane because the open router always chose lane 0. No image was written, since the packer refuses any bank 6/7 pad outside a declared DDR context. Revised 2026-10-23: with the router keeping the DQS on its CLKDIV's lane, tools/dqs_pack_check.py matched the vendor's lanes 1, 2 and 3 with real routing, without --fclk-lane. Revised again 2026-10-23: TOOL-012 normalized all fifteen designs by table key at byte groups (99,0), (90,0) and (63,0); every target tile reconstructed exactly with the same keys, its HCLK chain and zero unattributed fuses."

- record_id: TOOL-009
  topic_id: TOOL
  title: "Measured GW5AST-138C lane-0 DQ serializers"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "Lane 0 of the proven controller puts the strobe pair on Y3/AA3 and dq[7:0] and dm[0] on IOLOGIC A and B of the left-edge cells at rows 68, 70, 73, 75, 77 and 79. Every OSER8_MEM takes TCLK from the lane DQS's DQSW0, except the strobe serializer, which takes DQSW270 with TCLK_SOURCE=DQSW270. Every IDES8_MEM takes ICLK from DQSR90, WADDR from WPOINT and RADDR from RPOINT, and Gowin EDA 1.9.11.03 refuses any of the four from a fabric register with CK2060. The configuration is named IOLOGIC attributes in the serializer side's short-value table, side A in the pad's cell and side B in the cell below: IDES8_MEM writes INMODE=MIDDRX4, FIFO=ENABLE and CLKIMUX=ENABLE; OSER8_MEM writes OUTMODE=MODDRX4, CLKOMUX=ENABLE and WRFCLKSEL equal to TCLK_SOURCE, plus TXCLK_POL=1 and HWL=TRUE when those parameters are set. The FCLK lane is chosen by FCLKSEL attributes that differ between the two primitives, and the vendor uses all four HCLK lanes for IOLOGIC FCLK."
  consequence: "The open model needs the four memory-mode pins as fuse-free links from the DQS outputs, as DLLSTEP already is, at the ten lane-0 IOLOGIC positions the proven pin map uses, and a packer that writes the attribute sets above through the existing IOLOGIC attribute path, which already offsets side B by one cell. Several attribute names share one fuse set, so acceptance must compare fuses, not names. The Apicula fork's IOLOGIC FCLK model reaches lanes 0 and 2 only; that is a limit of its FCLKSEL1/FCLKSEL2 encoding, not of the silicon, and it suffices while the DQS and its serializers share a lane the model can spell."
  sources:
    - "TinyVCMI tools/dq_lane_probe.py (designs and --check) and tools/fs_attribute.py"
    - "TinyVCMI docs/ddr3-open-flow.md: DQ serializers: OSER8_MEM and IDES8_MEM"
    - "Tang-PSX build/ddr3-vendor/ip/ddr3_memory_interface/ddr3_memory_interface.vo, data_lane_gen[0] OSER8_MEM and IDES8_MEM instances"
    - "Tang-PSX gateware/ddr3_vendor/tang_psx_ddr3.cst, ddr_dq, ddr_dm and ddr_dqs pins"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v, modules OSER8_MEM and IDES8_MEM"
    - "Apicula commit c85ed79, apycula/attrids.py iologic_attrids/attrvals and GW5AST-138C.msgpack.xz IOLOGIC logicinfo"
  verification: "Twenty-one Gowin EDA builds on 2026-10-23 in build/dq_lane and build/dq_lane_b: the proven IDES8_MEM and OSER8_MEM on dq[0] (side A) and dm[0] (side B), four fabric-sourced variants that Gowin refused, three OSER8_MEM parameter variants, and both primitives with FCLK pinned to each HCLK lane. tools/dq_lane_probe.py --check asserts the refusals, the exact decoded attribute set of every built design on its side's cell, every lane design's HCLK chain and no unattributed fuse against the B1 base, and passed. Only dq[0] and dm[0] were built; the other nine lane positions come from the proven pin map, not from builds. No hardware was accessed. Revised 2026-10-23: the nextpnr fork models the ten positions with fuse-free links and packs both primitives; the vendor designs place and route in the open flow with the memory-mode pins on the DQS nets bit for bit, the fabric-sourced shapes fail routing as Gowin refuses them, and per-bit builds confirmed OSER8_MEM.D<i> on IOLOGIC D<i> and IDES8_MEM.Q<i> on IOLOGIC Q<8+i>. Revised again 2026-10-23: the Apicula fork packs both primitives, and tools/dq_pack_check.py finds its IOLOGIC fuses equal to the vendor's on both sides on lane 0, on lane 2 through --fclk-lane, and outside the lane field for every parameter variant; the input's lane-0 selection is FCLKSEL5=HCLK0 and FCLKSEL3=HCLK0 and its lane-2 selection is empty, and both reset muxes must be written at 0 to keep their absence entries clear. Revised 2026-10-23: the nextpnr fork now keeps a net that feeds a DQS FCLK on its CLKDIV's HCLK lane, as the vendor does, so the serializers' lane-2 encoding was confirmed with real routing rather than a rewrite; a CLKDIV on lane 1 or 3 still splits such a net, with a warning, because IOLOGIC FCLK reaches lanes 0 and 2 only."

- record_id: TOOL-010
  topic_id: TOOL
  title: "Measured GW5AST-138C lane-0 pad shapes"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "Gowin EDA 1.9.11.03 builds lane 0's proven pad shapes on pin Y4 (dq[0]), Y3/AA3 (strobe) and AA4 (dm[0]). A bidirectional DQ pad, an IOBUF driven by OSER8_MEM Q0/Q1 with its O reaching IDES8_MEM through a static IODELAY, has IOLOGIC fuses equal to the union of the two serializers' plus three for the IODELAY: C_STATIC_DLY and the unnamed attribute 133 at value 118, fuse (11,15) of side A. Gowin also builds the pad without the IODELAY. The ELVDS_IOBUF strobe's IOLOGIC is the plain OSER8_MEM set with WRFCLKSEL=DQSW270 and its complement side is empty; the TBUF DM's is the plain set on side B. LVCMOS33 against SSTL15 changes no IOLOGIC fuse, only the pads' IOB entries and bank 6's longval BANK table in cell (90,0)."
  consequence: "Nothing beyond the single-serializer model is needed at IOLOGIC level except the IODELAY's unnamed attribute, which the packer now writes by its logicinfo index. The remaining difference between an open-flow lane and the vendor's is IOB and bank configuration for SSTL15 and SSTL15D on bank 6, which is exactly what the packer's DDR3-bank guard refuses; comparing it is part of deciding that guard."
  sources:
    - "TinyVCMI tools/dq_pad_probe.py (designs and --check), tools/dq_pack_check.py and tools/fs_attribute.py"
    - "TinyVCMI docs/ddr3-open-flow.md: Lane 0's complete pads"
    - "Tang-PSX build/ddr3-vendor/ip/ddr3_memory_interface/ddr3_memory_interface.vo, dq_iobuf_gen, dq_iodelay, dqs_iobuf_gen and dm_obuf_gen instances"
    - "Tang-PSX gateware/ddr3_vendor/tang_psx_ddr3.cst, SSTL15 and SSTL15D IO_PORT lines"
  verification: "Six vendor builds on 2026-10-23 in build/dq_pad; tools/dq_pad_probe.py --check asserts every pad's IOLOGIC attributes, the fuse-level union, that SSTL configures only the pad cells and (90,0), and no unattributed fuse against the B1 base, and passed. The open flow places and routes all six, and tools/dq_pack_check.py finds the open packer's IOLOGIC fuses equal to the vendor's outside the lane field for each. Only side A was built with an IODELAY, and the IOB and BANK fuses have not been compared against the open packer. No hardware was accessed."

- record_id: TOOL-011
  topic_id: TOOL
  title: "Located GW5AST-138C DDR3 lanes 1 to 3"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "The proven controller's four lanes are all on the left edge: lane 0 on IO rows 68 to 79, lane 1 on 95 to 106, lane 2 on 82 to 93 and lane 3 on 55 to 66, with DQS pads Y3, V9, W6 and R3. With the strobe pad moved to each lane, Gowin EDA 1.9.11.03 adds configuration only in table 58 of one cell inside the lane's rows -- (72,0) type 64, (99,0) type 257, (90,0) type 259 and (63,0) type 270 -- and the DQS's inputs land at sites (81,5) and (81,6), both type 241, for lanes 0 and 3, and in the byte-group cells (99,0) and (90,0) themselves for lanes 1 and 2. In every lane the DQS moves exactly lane 0's 24 input destinations at its site tile, and each site tile has all 24 as pip destinations."
  consequence: "Lane 3 can reuse lane 0's site shape in the twin tile (81,6), while lanes 1 and 2 need a DQS bel in their IO-column byte-group cells. TOOL-012 closes the per-port, table-58 and representative IOLOGIC measurements that this location record originally left open. The nextpnr fork carries all four sites as of 2026-10-23."
  sources:
    - "TinyVCMI tools/dq_lane_locate.py and tools/fs_attribute.py"
    - "TinyVCMI docs/ddr3-open-flow.md: Lanes 1 to 3: where they are"
    - "Tang-PSX gateware/ddr3_vendor/tang_psx_ddr3.cst, ddr_dqs, ddr_dq and ddr_dm pins"
  verification: "Six vendor builds on 2026-10-23 in build/dq_lanes, a base and a no-DQS control per lane, attributed with no unattributed fuse; the site and byte group of each lane were read from that attribution and the site tiles' input destinations compared with lane 0's. Revised 2026-10-23 after the per-port and IOLOGIC measurements in TOOL-012 closed the remaining qualification work. No hardware was accessed."

- record_id: TOOL-012
  topic_id: TOOL
  title: "Measured DQS and IOLOGIC equivalence of DDR3 lanes 1 to 3"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "Gowin EDA 1.9.11.03 gives lanes 1 to 3 the same DQS port wires as lane 0: 24 inputs on A0-A5, A7, B0-B3, C0-C2, D3-D5, D7, CLK0, CLK2, LSR0, LSR2, CE1 and CE2, and thirteen outputs on Q0, F1, Q1, Q5, F6, Q6, Q7, F2, Q2, F4, F3, Q3 and F5. Lane 2 RESET reaches LSR0 through the already-selected W212 source, so changing its upstream source moves no site fuse. The table-58 cells of types 257, 259 and 270 use the same semantic keys as lane 0's type 64 for presence, FIFO_MODE_SEL, RD_PNTR, DQS_MODE, HWL and all four FCLK lanes, with different physical coordinates. Representative A/B DQ pads AA8/AB8, R4/T4 and W2/Y2 use the same OSER8_MEM and IDES8_MEM attributes, hard-wired pins and data-bit order as lane 0, including the side-B one-cell configuration offset."
  consequence: "The nextpnr and Apicula models can extend one measured DQS port map, one table-58 key encoding and one memory-serializer encoding across all four byte lanes, changing only each lane's site, byte-group cell, pad positions and dedicated-link endpoints. This does not qualify SSTL15 or SSTL15D IOB and BANK packing, remove the DDR3-bank guard, produce a packable lane image or establish DDR3 operation on hardware."
  sources:
    - "TinyVCMI tools/dqs_map_check.py, tools/dqs_param_probe.py, tools/dq_lane_probe.py and tools/lane_open_build.py"
    - "TinyVCMI docs/ddr3-open-flow.md: Lanes 1 to 3: where they are, and Four lanes in the open flow"
    - "aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/gowin_arch_gen.py DQS_LANES and pack_iologic.cc pack_dqs"
    - "Tang-PSX commit 61974ca, gateware/ddr3_vendor/tang_psx_ddr3.cst"
    - "Gowin EDA 1.9.11.03 vendor builds under build/dqs_routed_l1 through build/dqs_b1_l3 and build/dq_lane_l1 through build/dq_lane_b_l3"
  verification: "For each of lanes 1 to 3, tools/dqs_map_check.py --lane N passed all 24 inputs and thirteen outputs; outputs were traced backward from the fixed probe pad through the exact configured route, removing the earlier zero-state and shared-hop ambiguity. tools/dqs_param_probe.py --check --lane N passed all fifteen designs with exact target-tile fuse reconstruction, the expected HCLK chain and zero unattributed fuses. The A-side serializer suite passed 33 of 33 outcomes per lane, including four expected CK2060 refusals, and the two accepted B-side designs per lane also passed with zero unattributed fuses. No hardware was accessed. Revised 2026-10-23: the nextpnr fork applies the shared port map and serializer pins to all four lanes from one lane table, and every lane-1-to-3 vendor design places and routes in the open flow with the DQS on its lane's site and every memory-mode pin on its DQS output's net (tools/lane_open_build.py). Revised again 2026-10-23: Apicula's get_DQS_fuses writes the encoding by table-58 key at each lane's byte group and its serializer handlers accept all forty positions; tools/lane_open_build.py --pack found the packer equal to the vendor by key for all 56 DQS designs and by IOLOGIC fuse state, exactly or outside the lane field, for all 132 serializer designs."

- record_id: TOOL-013
  topic_id: TOOL
  title: "Open-packer DDR3-bank IO configuration against the vendor"
  status: VERIFIED
  verified_date: 2026-10-23
  statement: "Banks 6 and 7 of the GW5AST-138C hold every DDR3 ball: bank 6 the 44 data-lane balls on left-edge rows 55 to 108, with its BANK longval table at cell (90,0); bank 7 the 28 address, command and clock balls on rows 0 to 54, with its BANK table at (18,0). Side A's IOB configuration is longval IOBA in the pad's cell and side B's is IOBB in the cell below. This die's IOB tables key IO_TYPE on SSTL15 and SSTL15D themselves, and the family codes SSTL and SSTL_D have no logicinfo entry. Packed in memory against Gowin EDA 1.9.11.03 builds of lane 0's four SSTL pad designs, the open packer's fuses equal the vendor's for the SSTL15 input strobe on Y3 and for bank 7's BANK table. They differ elsewhere. The DQ IOBUF on Y4 lacks TRI_MUX=TMDDR and SLEWRATE=FAST, (8,4) and (10,14). The DM TBUF lacks (1,12) and (5,2). The SSTL15D strobe pair lacks four fuses on each side. Every unused pad lacks two fuses the vendor sets, (1,12) and (9,13) on side A and (1,14) and (4,1) on side B. Unused bank-6 pads beside a single-ended SSTL15 pad carry (2,3) and (2,6), or (3,1) and (3,10), which the vendor leaves clear. Bank 6's BANK table lacks (20,20), (20,50) and (20,52) under SSTL15 and has (20,44) where the vendor has (20,43) under SSTL15D."
  consequence: "Before the 2026-10-23 corrections, lifting the DDR3-bank refusal would have written configuration the vendor does not write on every pad of the DDR3 rail; with them, the measured lane and bank-7 shapes match, but the full bank 7 and a whole-controller pad set are still uncompared, so no declared DDR context may yet admit an image. The unused-pad difference also appears on ordinary banks 2 and 3, 99 of 100 pads, so it is how the packer treats an unused pad on this die for every core; correcting it inside a declared DDR context for banks 6 and 7 only leaves every other core's bitstream unchanged."
  sources:
    - "TinyVCMI tools/ddr_bank_check.py"
    - "TinyVCMI docs/ddr3-open-flow.md: DDR3 banks: IO configuration against the vendor"
    - "TinyVCMI build/dq_pad/{dq_sstl,dq_nodelay_sstl,dm_sstl,dqs_sstl} vendor builds and build/open/dq_pad routed netlists"
    - "aquasock/apicula branch epic/gw5ast138c, apycula/gowin_pack.py GW5AST_138C io_type_alias, add_io_to_bank and BankDesc"
    - "Tang-PSX commit 61974ca, gateware/ddr3_vendor/tang_psx_ddr3.cst, bank and IO_TYPE of every DDR3 ball"
    - "Tang-PSX build/ddr3-vendor/ip/ddr3_memory_interface/ddr3_memory_interface.vo, OSER8, OBUF and ELVDS_OBUF instances of u_ddr_phy_cmd_lane"
    - "TinyVCMI tools/dq_pad_probe.py --lane N, tools/cmd_pad_probe.py and tools/unused_pin_probe.py"
    - "aquasock/apicula branch epic/gw5ast138c, apycula/gowin_pack.py BankDesc.add_io_bel and GW5AST_138C.get_unused_io_attrvals, get_unused_io_type, set_io_attrvals, check_io_banks and _ddr_n_half_io_type"
    - "aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/pack_iologic.cc check_iologic_placement"
  verification: "tools/ddr_bank_check.py ran gowin_pack's stages in memory with ddr_context set on one device instance and no bitstream object, and compared all 100 bank 6/7 pad tables and both BANK tables restricted to each table's own fuses on all four designs. The ordinary-bank comparison used the same packed result on banks 2 and 3. Bank 7's used pads and the SSTL pads of lanes 1 to 3 have no vendor builds yet. No image was written and no hardware was accessed. Revised 2026-10-23: lanes 1 to 3 (tools/dq_pad_probe.py --lane N) show exactly lane 0's signatures, and the used-pad pair TRI_MUX=TMDDR and SLEWRATE=FAST follows the pad's side. Bank 7 (tools/cmd_pad_probe.py) exposed two further gaps. The open flow's plain OSER8 takes both IOLOGIC halves of a cell, so the full 28-ball bank cannot be placed. BankDesc.add_io_bel tests bel.is_mipi without calling it, so a differential output's N half with no IO_TYPE sets the bank's LVDS VCCIO to 2.5 V, which programs bank 6 for 2.5 V under an SSTL15D strobe and is the (20,44)/(20,43) difference; the line is on upstream master. The unused-pin difference is DRIVE=8 and DRIVE_LEVEL=8: tools/unused_pin_probe.py found the GW5A base set equal to Gowin EDA 1.9.11.03 on Linux on 199 of 199 unused left- and right-edge pins and the fork's no-drive rule on none, under both this project's and the fork harness's build recipe and constraint conventions. That contradicts the fork's P3.T26/D108 corpus, which is on another host and was built with the harness's macOS default install; the platform and the corpus remain untested explanations. The user chose to follow these measurements for banks 6 and 7 inside a declared DDR context only. Revised again 2026-10-23: the Apicula fork now writes the vendor's configuration with ddr_context set and only on banks 6 and 7. Unused pins carry DRIVE=8 and DRIVE_LEVEL=8 under the unused default standard. A differential N half takes its P half's IO_TYPE and IOLOGIC_IOB. Outputs are SLEWRATE=FAST, serializer-tristated pads TRI_MUX=TMDDR, the SSTL15D clock drops DRIVE_LEVEL and PADDI, and the strobe is IOB_UNKNOWN51=TRIMUX with the design's PULLMODE. A bank with a single-ended SSTL15 input, a DQ IOBUF alone included, is VREF=INTERNAL, and a bank with only SSTL15D pairs is IO_TYPE=SSTL15D. tools/ddr_bank_check.py then finds all 102 tables equal on all 21 SSTL designs that place: four lanes of lane_sstl, dq_sstl, dq_nodelay_sstl, dqs_sstl and dm_sstl, plus cmd_min_sstl. With ddr_context off, seven non-DDR netlists pack to unchanged fuses. The nextpnr fork's check_iologic_placement no longer makes OSER8_MEM and IDES8_MEM claim their cell's other IOB, which lane 0's shared dq[0]/dm[0] cell needs; plain OSER8 still does, so the full 28-ball bank 7 remains unplaced and uncompared."

- record_id: TOOL-014
  topic_id: TOOL
  title: "Plain OSER8 side use and the whole DDR3 pad set"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "On the GW5AST-138C, Gowin EDA 1.9.11.03 configures a plain OSER8 on its own IOLOGIC side only: on bank-7 cell IOL35 (M1/L1) a serializer on side A sets six IOLOGIC fuses at (34,0) and none at (35,0), one on side B six at (35,0) and none at (34,0), and one on each side exactly the union. The proven controller places OSER8s on both sides of bank-7 cells. One design carrying the controller's whole pad set on its proven pins -- one DDRDLL, four DQS with SSTL15D strobe pairs, 32 DQ IOBUFs with OSER8_MEM, IODELAY and IDES8_MEM, four DM TBUFs, and bank 7's 25 address and command OSER8s, OSER8-driven SSTL15D clock pair and reset_n -- builds in the vendor tool."
  consequence: "The open model gives a plain OSER8 on this die neither the other side's IOB nor an aux cell, which wrote no fuse, so the full bank 7 places and existing designs' bitstreams do not change. With that and the lane and bank corrections of TOOL-012 and TOOL-013, the whole pad set places, routes and packs in-process to the vendor's fuses: four DQS by table key, 130 serializers' IOLOGIC outside the HCLK lane field, and all 102 bank 6/7 IOB and BANK tables. The lane fields remain compared apart because the probe clocks everything from the board pin and the IOLOGIC model offers lanes 0 and 2 only. This is fuse equivalence for the pad set, not a written image, a declared DDR context or a hardware result."
  sources:
    - "TinyVCMI tools/cmd_pad_probe.py (cmd_m1_sstl, cmd_l1_sstl, cmd_pair_sstl, cmd_full_sstl) and tools/ddr3_pad_set_probe.py"
    - "TinyVCMI tools/dq_pack_check.py, tools/dqs_pack_check.py, tools/ddr_bank_check.py and tools/lane_open_build.py"
    - "TinyVCMI docs/ddr3-open-flow.md: Bank 7 in full, and the whole controller's pad set"
    - "aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/pack_iologic.cc oser8_one_side"
    - "Tang-PSX build/ddr3-vendor/ip/ddr3_memory_interface/ddr3_memory_interface.vo, u_ddr_phy_cmd_lane OSER8 instances; gateware/ddr3_vendor/tang_psx_ddr3.cst"
  verification: "Three single-cell vendor builds decoded at both IOLOGIC configuration cells, and the open flow's single-side builds compared fuse for fuse, equal outside the lane field with nothing on the other side. After the nextpnr change all five bank-7 designs and the pad set place and route; tools/dq_pack_check.py, tools/dqs_pack_check.py and tools/ddr_bank_check.py pass on each against its vendor build. No image was written and no hardware was accessed."

- record_id: TOOL-015
  topic_id: TOOL
  title: "The declared DDR3 context"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "The aquasock/apicula fork admits a pad on GW5AST-138C banks 6 and 7 only when the design is packed with gowin_pack --ddr3-context MANIFEST, a flag no other device accepts. The manifest is checked against the die on load: every ball a bank 6/7 pad at its claimed IO site, SSTL15 on a single ball, SSTL15D on both halves of a pair that name each other in one IO cell, and settings exactly BANK_VCCIO=1.5, PULL_MODE=NONE, DRIVE=8. Inside the context each bank 6/7 pad must be a listed ball at exactly its listed standard and pair half, carry BANK_VCCIO=1.5 and PULL_MODE=NONE, DRIVE=8 on an output and no drive on an input, and no other IO attribute, and a used DDR3 bank must resolve to 1.5 V; anything else is refused by name. TinyVCMI's manifest, fpga/ddr3/ddr3_balls.json, lists the board's 72 DDR3 balls, 44 on bank 6 and 28 on bank 7 with five SSTL15D pairs, generated from the proven pin map."
  consequence: "A design that owns the DDR3 banks can now be packed through the packer's own entry point with the proven controller's pad configuration, and the measured vendor fuses of TOOL-013 and TOOL-014 apply to it; every other configuration of those banks, and every design without the flag, is still refused. This makes an image technically possible; writing one, and any hardware use of it, are separate decisions."
  sources:
    - "aquasock/apicula branch epic/gw5ast138c, apycula/gowin_pack.py CliArgs --ddr3-context, GW5AST_138C._load_ddr3_manifest, _admit_ddr3_pad and check_io_banks; tests/test_ddr3_context_138c.py and tests/test_ddr_bank_refusal_138c.py"
    - "TinyVCMI tools/ddr3_ball_manifest.py, fpga/ddr3/ddr3_balls.json and tools/ddr_bank_check.py"
    - "Tang-PSX commit 61974ca, gateware/ddr3_vendor/tang_psx_ddr3.cst"
  verification: "The fork's 26 context tests pass, covering each admission rule and each manifest refusal, the manifest tests against the built chipdb. Through the flag, tools/ddr_bank_check.py finds all 102 bank tables equal to the vendor on dqs_sstl and lane_sstl on four lanes, the five bank-7 designs and the whole pad set, and refuses the single-ended strobe probes and the LVCMOS probe by name. Without the flag, seven non-DDR netlists pack to unchanged fuse digests, both DDR designs are refused, and the full fork suite fails the same 58 pre-existing tests. No image was written and no hardware was accessed."

- record_id: TOOL-016
  topic_id: TOOL
  title: "The first written open-flow DDR3 image"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "tools/build_ddr3_pad_image.sh synthesizes, places, routes and packs the whole DDR3 pad set of tools/ddr3_pad_set_probe.py with gowin_pack --ddr3-context fpga/ddr3/ddr3_balls.json into build/ddr3_image/full_sstl.fs, SHA-256 4c24096e1666c7606b2147a6e8e71d741a21cb25442ec13e6fe947d5154df81f, reproducible across rebuilds. Decoded from the files, it equals the Gowin EDA 1.9.11.03 build of the same source on all 306 DDR3 tables: 102 IOB and BANK tables, 199 IOLOGIC tables outside FCLKSEL, four DQS table-58 configurations outside the lane field, and the DDRDLL corner cell's DLL0 table. The DLL0 equality depends on features 5, 17, 18 and 19, which the vendor sets in every build with a DDRDLL and the Apicula fork writes under a declared DDR3 context since commit c8b9622; what they configure is unattributed."
  consequence: "The open flow can write a DDR3 image whose pad, IOLOGIC, strobe and DLL configuration is the vendor's, through the packer's own entry point. This image is a measurement artifact -- its serializers run from the board clock with no memory PLL, controller or calibration -- so it establishes configuration equivalence only, and loading it onto the board would test nothing about DDR3 operation. A hardware-meaningful image still needs the memory clock through CLKDIVs, IOLOGIC FCLK on all four HCLK lanes, and controller logic."
  sources:
    - "TinyVCMI tools/build_ddr3_pad_image.sh, tools/ddr3_image_check.py and tools/ddr3_pad_set_probe.py"
    - "TinyVCMI docs/ddr3-open-flow.md: The first written DDR3 image"
    - "aquasock/apicula branch epic/gw5ast138c, apycula/gowin_pack.py get_DDRDLL_fuses"
  verification: "The image was written twice into different directories with the same digest, and tools/ddr3_image_check.py found every compared table equal; before the DDRDLL change the DLL0 table was the only difference. Without the flag the two DDRDLL probe designs pack to unchanged fuse digests, and the fork's full suite fails the same 58 pre-existing tests. The image was not converted to a loadable .bin and no hardware was accessed. Revised 2026-10-24: feature 5 is attributed, CLKIN from CLK0, which this image's DLL uses because it has no CLKDIV on its clock (TOOL-003); the packer now writes it from the route instead of as a default."

- record_id: TOOL-017
  topic_id: TOOL
  title: "DDR3 lane serializer FCLK on all four HCLK lanes"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "Gowin EDA 1.9.11.03 clocks an OSER8_MEM or IDES8_MEM at a DDR3 lane position from any of the four HCLK lanes of block 2, selecting the lane by IOLOGIC FCLKSEL fuses that are the same on every lane. OSER8_MEM side A: lane 0 (3,4) (7,3) (8,14), lane 1 (7,1) (8,13), lane 2 (3,4), lane 3 (7,1); side B (5,1) (6,13) (10,2), (5,3) (6,14), (10,2), (6,14). IDES8_MEM side A: lane 0 (0,1) (8,14), lane 1 (0,3) (5,13) (8,13), lane 2 none, lane 3 (0,3) (5,13); side B (5,1) (11,1), (5,3) (8,10) (11,7), none, (8,10) (11,7). In attribute form, fuse-equal on both sides: lane 1 OSER8_MEM FCLKSEL0=HCLK1 and FCLKSEL4=HCLK1, lane 3 FCLKSEL0=HCLK1; lane 1 IDES8_MEM FCLKSEL4, FCLKSEL5 and FCLKSEL6 =HCLK1 with FCLKSEL7=HCLK1_, lane 3 the same without FCLKSEL4. The Apicula chipdb offers IOLOGIC FCLK pips from lanes 0 and 2 only, because its FCLKSEL1/FCLKSEL2 spelling has no odd-lane rows."
  consequence: "A DDR3 lane's serializers can follow their DQS and CLKDIV onto any HCLK lane, which a controller clocking each lane through its own CLKDIV needs. The nextpnr fork models this for the 40 DDR3 lane positions only, with fuse-free lane-1/3 FCLK pips and lane-node membership, and the Apicula fork writes the measured sets; every other IO cell keeps lanes 0 and 2, and the Apicula database itself is unchanged, so its own lane-count test still fails as before."
  sources:
    - "TinyVCMI tools/dq_lane_probe.py oser_lane0..3 and ides_lane0..3 in build/dq_lane, build/dq_lane_l1..l3, build/dq_lane_b and build/dq_lane_b_l2"
    - "TinyVCMI docs/ddr3-open-flow.md: IOLOGIC clock lanes 1 and 3"
    - "aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/gowin_arch_gen.py extend_dq_lane_fclk and tests/check_dqs_site.py"
    - "aquasock/apicula branch epic/gw5ast138c, apycula/gowin_pack.py _DQ_IN_FCLK, _DQ_OUT_FCLK and get_all_pips_fuses; apycula/chipdb.py _gw5a_iologic_fclk_lanes"
  verification: "Vendor fuses were decoded per lane on side A of all four DDR3 lanes and side B of lanes 0 and 2, and an exhaustive search over the IOLOGIC table's FCLKSEL attributes found the sets above to reproduce each exactly. After the change all 48 per-lane serializer designs route with no lane-split warning and tools/dq_pack_check.py finds them equal to the vendor including the lane field; check_dqs_site.py passes eight of eight. Side B of lanes 1 and 3 is inferred from the lane-independent encoding, not built. No hardware was accessed."

- record_id: TOOL-018
  topic_id: TOOL
  title: "The open-flow DDR3 PHY bring-up on the board"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "fpga/ddr3_phy_bringup carries the proven controller's PHY clocked as it is: a 400 MHz PLL on PLL_L[0], one CLKDIV at LEFTSIDE[4] giving every lane's PCLK with every FCLK on HCLK lane 0, the DDRDLL on DDRDLLM_BL with STOP the inverse of PLL lock and its clock from that lane, the four DQS lanes and bank 7's command serializers, sequenced from the 50 MHz board clock and read over TinyTang. The DDR3 device is held in reset with ddr_reset_n and ddr_cke low from constants and every lane serializer's TX high. Built by tools/build_ddr3_phy_bringup.sh with --ddr3-context, the image equals the Gowin EDA 1.9.11.03 build of the same source on all 306 tables, bank-6 FCLKSEL and DQS lane fields exactly; bank 7's 26 serializers sit on HCLK block 0, lane 0 in the open image and lane 3 in the vendor's. On 2026-10-24 the vendor control (4,330,802 bytes, SHA-256 3c011b871a8d5ebbb02166a83d107689ebfcfdf2a780a72abad81e02781e6da3) and the open-flow image (4,330,782 bytes, SHA-256 e1f4ecbf22b13cbbc1863e53519f187544a74a369b29101875c0440a3544d3e5) both answered core ID 0x56 and returned, in every read before and after a sequence restart, state RUN, PLL lock 1, DLL LOCK 1, STEP 0x2c and both counters advancing, with every lane status byte 0. Two model gaps had to close for the comparison to pass: a serializer on a routed RESET has no reset multiplexer on its own half (LSROMUX_0 for an output, LSRIMUX_0 for an input), and the DDRDLL's CLKIN takes the CLKDIV's HCLK lane (TOOL-003). Gowin's DQS simulation model is an empty module."
  consequence: "The open flow can build a DDR3 PHY that loads and runs on this board with the DLL locked and reporting a tap code, identical in every read to the vendor's build of the same source. It says nothing yet about data: no command reached the device, no strobe or DQ toggled, and the lane status bytes are zero because nothing was read, not because a read succeeded. Gowin's OSER8_MEM model drives the lane pads low from configuration until the lanes leave reset, as the proven controller does by its netlist, never high. The next step can drive the device out of reset."
  sources:
    - "TinyVCMI fpga/ddr3_phy_bringup, tools/ddr3_phy_bringup.py, tools/build_ddr3_phy_bringup.sh, tools/sim_ddr3_phy_bringup.sh, tools/ddr3_image_check.py --exact-lanes and tools/ddrdll_port_probe.py"
    - "TinyVCMI docs/ddr3-open-flow.md: The PHY bring-up image"
    - "aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/gowin_arch_gen.py create_ddrdll_bel and DDRDLL_CLKIN_LANES, globals.cc ddrdll_clkin_pip_ok and the per-block lane check"
    - "aquasock/apicula branch epic/gw5ast138c, apycula/gowin_pack.py _lsr_attrs and get_DDRDLL_fuses; tests/test_ddr3_phy_138c.py"
    - "Gowin EDA 1.9.11.03, IDE/simlib/gw5a/prim_sim.v, modules OSER8_MEM and DQS"
  verification: "The vendor build met timing on all three clocks with no negative slack. The simulation passed against Gowin's primitive models with a stand-in for the empty DQS model. The image check passed every table after the two fixes and failed 67 tables before them. Both images were loaded with tangload and read with three status queries, a restart and two more queries each; the desktop core was reloaded afterwards and answered 0x54. Non-DDR images rebuild to their earlier digests, the DDRDLL liveness image among them, the Apicula suite fails the same 58 pre-existing tests by name, the fork's twelve new packer tests pass and ten of them fail on the previous packer, check_dqs_site.py passes nine of nine and the preflight passes six of six. tools/lane_open_build.py --pack over all four lanes found 246 of 246 designs as expected and 224 of 224 packer checks equal, 55 of them on a rerun after the first run packed against a temporarily stashed packer. No pin was probed and the device was never released from reset."

- record_id: TOOL-019
  topic_id: TOOL
  title: "The proven PHY's start-up order and the PLL output enables"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "The vendor DDR3 IP sequences its PHY in ddr_sync on the 50 MHz board clock. Simulated from the post-route netlist with Gowin's primitive models, it releases the DLL reset at the IP reset's release and the CLKDIV and lane reset (ddr_rst) three clocks later, then waits for DLL LOCK and 16392 clocks more, raises every DQS's HOLD, drives UPDNCNTL low for 4 clocks from +4, drops HOLD at +12, stops the memory clock at +27 (pll_stop low, the PLL's ENCLK2), holds ddr_rst high from +31 to +35 with the clock stopped, restarts the clock at +39 and is ready at +48; the wait counts from LOCK. On the GW5AST-138C PLL at PLL_L[0], ENCLK0 and ENCLK2 are ordinary routed inputs on wires B6 and B4 of tile (27,4): a register or VCC reaches them through a pip and no PLL fuse moves. They are rows 183 and 185 of the vendor .dat's PllIn table, whose rows 183 to 189 run B6 down to B0 in port order."
  consequence: "An open-flow PHY can follow the proven order exactly, including the clock stop that aligns the CLKDIV with every serializer's gearbox. The Apicula fork builds ENCLK0 to ENCLK6 from the .dat rows for this device and nextpnr routes them when a signal or a low tie on a used output drives them; a high tie, or a low one on an unused output, is still dropped, as every earlier open-flow PLL image ran with the pin undriven. ENCLK1 and ENCLK3 to ENCLK6 are placed from the table, not measured."
  sources:
    - "TinyVCMI tools/vendor_memsync_trace.py, tools/pll_enclk_probe.py"
    - "Tang-PSX build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo, u_ddr_phy_top/ddr_sync, stop_reg and ddr_rsti_reg"
    - "Gowin EDA 1.9.11.03 IDE/share/device/GW5AST-138C/GW5AST-138C.dat, PllIn rows 183 to 189"
    - "aquasock/apicula branch epic/gw5ast138c, apycula/chipdb.py _gw5a_pll_extra_inputs; aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/pack.cc drop_idle_output_enables"
  verification: "The netlist cut has 106 cells and five inputs; its trace is the same with LOCK 20 us or 100 us after the DLL reset, shifted by the lock time. Four vendor builds in build/pll_enclk were diffed tile by tile. With the ports modelled, the DDRDLL liveness and open-flow smoke images rebuild to their earlier digests and the PHY bring-up image to equal tables, its ground net breaking one routing tie differently at X93Y27."

- record_id: TOOL-020
  topic_id: TOOL
  title: "The open-flow DDR3 read path on the board"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "fpga/ddr3_mpr brings the PHY up in the order of TOOL-019, runs the JEDEC power-up at DDR3-800 (RESET# 200 us after ready, CKE 500 us later, MR2 0x0000, MR3 0x0000, MR1 0x0044, MR0 0x0520, ZQCL), enables MPR with MR3 0x0004 and streams READs to bank 0, never writing. Built by tools/build_ddr3_mpr.sh it equals its Gowin EDA 1.9.11.03 build on all 306 tables with bank-6 lanes exact, and both meet timing. On 2026-10-24 the vendor control (SHA-256 cfa1705832ca47d4f2006a9afbadfc42d72cf3fca5e448327672f148d9712b59) and the open-flow image (SHA-256 bfced70834f9f7dbf59435c1b732b43487216fb5aaa69c6bb67ab76f036d9a5a) each initialized the device and read 0xAA on all 32 DQ in 65535 of 65535 PCLK cycles on every lane at every RCLKSEL from 0 to 7, with RVALID high. Moving each lane's read delay down from its default with RMOVE, capture first failed at -8 to -9, -13, -18 to -19 and -22 to -23 steps in the vendor image and at -17 to -18, -23, -23 and -27 to -28 in the open-flow image, repeatable within one step; up to +140 only lane 3 failed, at +43 in both, on one DQ bit."
  consequence: "The open flow's DDR3 read path works on this board: the device obeys the open-flow PHY's commands and every DQ is captured live through the open-flow DQS and IDES8_MEM. The default read delay sits close to the lower edge in both builds, so a controller must calibrate it per lane. TOOL-021 subsequently established writes and refresh, and TOOL-022 added live read gating, calibration, write leveling and broad bank/row/pattern coverage; TOOL-022 also identifies the differing bank-7 HCLK00 route that correlates with the phase offset."
  sources:
    - "TinyVCMI fpga/ddr3_mpr, tools/ddr3_mpr.py, tools/build_ddr3_mpr.sh, tools/sim_ddr3_mpr.sh, tools/ddr3_mpr_probe.py"
    - "TinyVCMI docs/ddr3-open-flow.md: MPR read-back"
  verification: "The simulation decoded every command at every CK edge against Gowin's models and passed, and a separate testbench checks the pattern counter, which on the first load read 0 on every lane because a fully matching 65536-cycle window overflowed it; the window is 65535 cycles since. With reads off the strobes stop and the deserializers hold their last word, so liveness rests on the read-delay edges, not on the count. The desktop core was reloaded afterwards and answered 0x54. tools/lane_open_build.py --pack over all four lanes passed after the PLL change. Revised 2026-10-24: TOOL-022 records the later route comparison and calibrated data tests."

- record_id: TOOL-021
  topic_id: TOOL
  title: "Open-flow DDR3 writes on the board"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "fpga/ddr3_write streams WRITEs of an 8-beat pattern P (even DQ) and ~P (odd DQ) across row 0 of bank 0 with the strobes and DQ driven continuously, ODT high and refresh every 7 us, then streams READs back and counts per lane the cycles in which all eight DQ words are one rotation of P and its inverse. Built by tools/build_ddr3_write.sh it equals its Gowin EDA 1.9.11.03 build on all 306 tables and meets timing. On 2026-10-24 the open-flow image (SHA-256 58ceeb3d9a3738a29700ef4679122ba518b503a6576a4c276174c9d5b73db3af) matched on all four lanes in every eligible cycle at every WSTEP from 0 to 248 in steps of 8 except single settings 104, 112 and 248, and the vendor control (SHA-256 447b41ad5ce197df254dcfa6fe22111e0fc241a3bbe67caa3d5f15a787397887) except 72, 80 and 248, with no write leveling. Changing P without writing read 0 on every lane, and writing 0x6B and then 0xC5 read back the full count each time. On the vendor control's first start-up, lanes 0 and 2 read individual bits one or two clocks out of frame at every WSTEP, RCLKSEL and read delay; a restart of the core's start-up sequence aligned all lanes in four of four tries, and the open-flow image was aligned from its first start. The write-leveling count read 0 throughout because the core holds READ low outside read mode, so the read FIFO never clocks."
  consequence: "Data can be written to and read from the DDR3 array through the open flow on all 32 DQ, and the board's strobe-to-clock skew is small enough that writes land without leveling. TOOL-022 supersedes this image's calibration limits: the later image adds the settled-PLL wait, per-bit CALIB, read gating, delay sweeps, measurable write leveling and wider bank/row/pattern coverage, while raw whole-byte rotation still requires controller normalization."
  sources:
    - "TinyVCMI fpga/ddr3_write, tools/ddr3_write.py, tools/build_ddr3_write.sh, tools/sim_ddr3_write.sh, tools/ddr3_write_probe.py"
    - "TinyVCMI docs/ddr3-open-flow.md: Writes"
    - "Tang-PSX build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo, the four DQS instances' WSTEP, WLOADN, WMOVE and WDIR"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v, module IDES8_MEM, CALIB"
  verification: "The simulation passed after the bus-release fix; the board session ran the write-delay sweep on both images, the pattern-change controls and repeated re-reads of stored data on the open-flow image, four restarts of the vendor control and three of the open-flow image. The desktop core was reloaded afterwards and answered 0x54. No fork changed in this cycle. Revised 2026-10-24: TOOL-022 records the completed calibration cycle and replaces the open limitations named here."

- record_id: TOOL-022
  topic_id: TOOL
  title: "Open-flow DDR3 read calibration and broad data test"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "The calibrated fpga/ddr3_write image waits for 16384 stable system clocks of PLL lock before releasing the DLL reset, exposes all 32 IDES8_MEM CALIB inputs independently, asserts DQS READ during write leveling, gates normal reads in configurable groups with a configurable command-to-READ delay, and selects all eight banks and 15-bit rows. Its host calibration alternates patterns with disjoint rotation sets while sweeping each lane from -128 through +127 RMOVE steps, rejecting held data. On the Tang, the vendor image's longest observed live pass intervals began at -4, -10, -14 and -16; two open-image runs began at -14/-16, -20/-22, -22/-24 and -26/-28, with every interval still passing at +127. The open image passed all 336 combinations of eight banks, six rows and seven patterns, about 25100 eligible cycles per case on all four lanes, and ten complete controller restarts returned per-bit-aligned live data. CALIB aligns outlier DQ framing, but the raw whole-byte rotation changes between snapshots and read epochs independently by lane. Write leveling now returns a circular high/low transition on every lane."
  consequence: "The open-flow PHY has a repeatable per-bit framing operation, observable write leveling and broad live read/write coverage, but an eventual controller must normalize each lane's byte rotation at a trained read-valid boundary; raw IDES8_MEM words do not yet form a fixed-order controller interface. The signed sweep only finds the lower eye edge because every lane still passes at +127; TOOL-040 found that the read delay stops moving at the top of its range well before +127, so that midpoint sat at the top of the range, at the eye's edge, and calibration now centres between the lower edge and the top. The open lower edges are 8 to 12 steps later than the vendor's. The data-bank HCLK20 route is identical, while the bank-7 CK/command route differs at HCLK00: the open flow reaches HCLK_MUX_ALPHA00 through L2HCLK00, HCLK_MUX_BETA00 and HCLK_BUF_BO00, and the vendor selects CLKDIV2_O00. That route difference is the likely cause of the phase offset, but is a correlation rather than a direct propagation-delay measurement."
  sources:
    - "TinyVCMI fpga/ddr3_write, tools/ddr3_write.py, tools/build_ddr3_write.sh, tools/sim_ddr3_write.sh and tools/ddr3_write_probe.py"
    - "TinyVCMI tools/ddr3_image_check.py --exact-lanes"
    - "TinyVCMI docs/ddr3-open-flow.md: Read calibration"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v, module IDES8_MEM CALIB behavior"
  verification: "The final simulation passed with 4876 writes, 3922 reads, 29 refreshes and a maximum refresh interval of 7.6 us. Vendor and open builds met timing and all 306 DDR3 configuration tables compare equal; the open .fs SHA-256 is e203be212469830d4bd3316a797a912be73ad1f7dd576793bed6b55b5d5b9535, its .bin is 89f917f6ec0d684331563e51246665473bd3a96fa930066a1f016a2d882dac6f, and the vendor .bin is d594feb2f923d65f4b53049f88eb07ff79e504e1cd708d0b86e3f1296b29fda2. The board run exercised CALIB, two complete open-image eye sweeps, a coarse write-level sweep, five aligned read sessions, 336 bank/row/pattern cases and ten restarts. tools/ddr3_image_check.py decoded the four differing HCLK mux selections at block (27,0). The desktop tinytang.bin was restored and answered 0x54. No fork changed in this cycle. Revised 2026-10-25: the consequence read the passing +127 end of the sweep as the eye still open there; TOOL-040 showed the delay stops moving at the top of its range, so the sentence was rewritten."

- record_id: TOOL-023
  topic_id: TOOL
  title: "Read word framing moves at every read interruption with the gate at offset 0"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "With every READ's DQS gate opened at the first memory clock of its delayed PCLK -- the only gate the image had until TOOL-026 -- the open-flow DDR3 read capture does not hold one word frame. In fpga/ddr3_write with the DQS READ gating in use, the whole-word rotation is constant while the read stream is continuously live and moves exactly once per interruption, first being observed at the first live cycle after a gated gap. The move is the same in all four lanes and preserves their relative offsets. Its size is a fixed function of the IDES8_MEM read delay and does not depend on the gap length: -2 at delays 2 to 7 and +4 at delays 0 and 1 for the measured image, with ten consecutive samples at delay 3 reporting -2 every time. Moves were measured 510, 319 and 40 PCLK apart at read-run/gap 255/255, 255/64 and 32/8, each equal to the group period, and about 700 PCLK apart (the refresh period) at 255/1, where a one-cycle gap is too short to re-frame. RBURST reads low on every lane at every PCLK sample; its true edge rate was measured later and is far below the burst rate (TOOL-024), so it offers no per-burst framing here. A pattern whose eight rotations are not distinct cannot identify a frame and never trains."
  consequence: "TOOL-026 supersedes the cause: the move is set by the gate's memory-clock offset, and at read delay 1 with offset 2 or 3 the stream frame holds. For the gate at offset 0: a fixed rotation lock is invalid across interruptions, and a per-burst marker is unnecessary: a move all four lanes make together, held for eight live cycles, can be followed by moving the locks with it. A lane that leaves its lock while the others do not is a fault, not a slip. Byte order within a burst is recoverable this way; the association of a burst with the READ command that requested it, and the read latency, are still the controller's to establish. Any change to the read delay changes the slip size, so a controller must retrain after changing it. Interruptions shorter than a few cycles do not re-frame, which is why only refreshes matter when the gating gap is one cycle."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_align.v, wr_core.v and tools/ddr3_write_probe.py (phase, align and alignsweep)"
    - "TinyVCMI docs/ddr3-open-flow.md: Read-data alignment"
    - "Direct observation on the Tang Console 138K, GW5AST-LV138PG484AC1/I0 revision C, 2026-10-24"
  verification: "The phase monitor counted moves in the core over 15 to 20 ms host samples: at read-run/gap 255/255 the PCLK delta between the last two moves was 510 with step [6,6,6,6]; at 255/64 it was 319 and at 32/8 it was 40, with the same step; at 255/1 it was about 757 while the move count advanced about once per 700 PCLK; at 32/8 with read delay 0 and 1 the step was [4,4,4,4] and with delays 2 to 7 it was [6,6,6,6]. The at-gap counter equalled the total move count in every configuration, so no move was first seen mid-stream. A sticky skew flag reads one because the first move is compared against a zeroed previous phase; the recorded steps are equal, so this is instrumentation, not a lane difference. Revised 2026-10-24: the RBURST claim was narrowed after ip/ddr3_write began detecting its edges in the memory-clock domain -- the signal is not dead, but its edges are too rare to mark bursts (TOOL-024). rd_align following these moves gave six of six read sessions with err and drift clear and every presented burst in pattern order (26151 to 26391 bursts each; the 'about 48800 moves followed' first recorded here was read four bits off a 1020-bit status frame truncated to 1016 bits and is known only modulo 4096, about 3050), a 240-case bank/row/pattern sweep passed twice with no failures, and training at 255/255 followed by 32/8 without leaving read mode stayed at 100 percent (10309 of 10309). The open .bin deployed was 40ddf0256d7a03d38678528c07ada37bf8ea02adf9ea312c0211ce66a4f51d79 and the image equalled its Gowin build on all 306 DDR3 tables. The desktop tinytang.bin was restored and answered 0x54. Revised again 2026-10-24: the gate-offset sweep of TOOL-026 found the move per interruption is 6, 4, 2 and nearly 0 beats at gate offsets 0 to 3 for delays 2 to 7, and none at delay 1 with offset 2 or 3, so the move belongs to the gate's alignment, not to the PHY; the relock count above was corrected; the phase-monitor bytes 110 to 119 it rests on were below the misdecoded region and stand."

- record_id: TOOL-024
  topic_id: TOOL
  title: "RBURST edges do not mark each read burst; the proven controller samples RBURST as a level"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "The DQS block's RBURST output is generated in a domain faster than the memory clock: the upstream LiteDRAM GW5 PHY samples it in the fast domain and notes that in X4 mode it can rise and fall between system clock edges. fpga/ddr3_write detects its edges in the memory-clock domain, toggles one bit per edge there and counts the toggles in PCLK. The per-RCLKSEL edge rates first recorded here are invalid: the image's status concatenation was 1020 bits in a 1016-bit wire, so the four per-lane counters were read four bits off, each reported byte holding nibbles of two lanes (lane 0's rates were always multiples of 64 per second), and the 8-bit counters also wrapped within the 250 ms host-timed window, so a rate near one edge per burst could not have been told from a low one. RVALID per RCLKSEL, read from a byte below the misdecoded region, stands: RCLKSEL 3 and 4 held RVALID high on all four lanes. The image now counts for exactly 2^n PCLK per command 0x24 n, saturating at 255, with the status field fixed."
  consequence: "RBURST edges do not frame a burst, so a controller cannot count them to bind read data to the READ command that asked for it. That does not make RBURST useless: the hardware-proven vendor controller samples it per lane as a level and steers its per-lane READ gate and RCLKSEL by it (TOOL-033), so it is a calibration signal whose meaning in isolated reads has not been measured here; every count above was taken on streams with one READ gate and one RCLKSEL shared by all lanes. Changing RCLKSEL while the read stream runs leaves RVALID low at several settings, so any sweep of RCLKSEL must re-enter read mode per setting."
  sources:
    - "TinyVCMI fpga/ddr3_write/top.v (RBURST edge detection in the memory-clock domain), fpga/ddr3_write/wr_core.v (windowed count, status byte 119) and tools/ddr3_write_probe.py burst"
    - "Tang-PSX third_party/litedram/litedram/phy/gw5ddrphy.py, RBURST fast-domain capture comment"
    - "Verilator --lint-only WIDTHTRUNC on the committed wr_core.v status assignment, and an iverilog $bits check reporting 1020 bits"
  verification: "The first measurement deployed SHA-256 24ed798874de9ee4d5a781e601b788701b09d2f1d622d2d82ad88bb88066a707 and read the counters twice 250 ms apart per RCLKSEL. Revised 2026-10-24: the status width was confirmed by two tools, the decoding of bytes 120 to 126 was reworked from the concatenation, and the rates were withdrawn. Settled 2026-10-24 on the board with the fixed counting: over exactly 2^16 PCLK per lane the edges were 0,0,0,0 at RCLKSEL 0, 161,0,161,0 at 1, 0,0,0,0 at 2 and 3, 162 on all four lanes at 4, 0,163,0,163 at 5, 0,1,0,0 at 6 and 0,0,0,0 at 7 where lane 0's RVALID was low, against about 8,192 expected in that window if every READ marked its burst; each sweep step re-entered read mode. The desktop core was restored afterwards and answered 0x54. Revised 2026-10-24: the vendor netlist trace of TOOL-033 found the proven controller's per-lane calibration taking RBURST as a level, high at a PCLK rising edge and at two consecutive falling edges, so the consequence was narrowed from RBURST not framing a burst to its edges not doing so."

- record_id: TOOL-025
  topic_id: TOOL
  title: "Upstream LiteDRAM's GW5A DDR3 design is primitive-compatible but not flow-compatible"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "LiteX's own apicula backend refuses GW5 devices by name, so the upstream Tang Console DDR3 design has never been placed by an open toolchain. Generating that design for GW5AST-138C with DDR3 at 1:4 and no CPU produces Verilog using only primitives this project already places and packs: 26 IODELAY, 20 OSER8_MEM, 16 IDES8_MEM, 16 IOBUF, 2 DQS, 2 ELVDS_IOBUF, 1 DDRDLL, 1 CLKDIV, 1 PLL and 1 ELVDS_OBUF. Yosys synthesises the whole design with the open-flow cell library. Placement then stops at three constraint and clock-routing gaps: nextpnr rejects create_generated_clock, it does not treat a differential IO_LOC pair as constraining both pads, and it rejects the PLL's sys4x_clk driving OSER8.FCLK as an invalid sink. The same netlist also fails the vendor flow, but on an unrelated platform pin conflict in bank 5. The upstream platform also wires only one of the board's two x16 DDR3 devices, 16 of the 32 DQ pins this project uses."
  consequence: "Adopting LiteDRAM's PHY and controller is not a drop-in step: it needs a constraint translator, nextpnr support for generated clocks or equivalent SDC rewriting, a clock-routing rule for OSER8 FCLK, and a platform for the full x32 array. The PHY itself is not the obstacle, since every primitive it instantiates is already supported. Until those gaps close, fpga/ddr3_write remains the only hardware-proven DDR3 path on this board."
  sources:
    - "Tang-PSX third_party: litex, litedram, litex-boards and migen"
    - "Tang-PSX third_party/litex/litex/build/gowin/apicula.py, GW5 refusal"
    - "Tang-PSX third_party/litex-boards/litex_boards/targets/sipeed_tang_console.py and platforms/sipeed_tang_console.py"
    - "TinyVCMI tools/litex_ddr3_gate.sh and docs/ddr3-open-flow.md"
  verification: "tools/litex_ddr3_gate.sh regenerates the design, rewrites the SDC and CST, synthesises and places, and reproduces the same verdict from a clean output directory: generation succeeds, synthesis succeeds, and nextpnr exits 2 with 'Net sys4x_clk has an invalid sink port OSER8_1.FCLK'. The vendor flow was run on the same netlist with Gowin EDA 1.9.11.03 and stopped at CT1136, a bank-5 VCCIO conflict from the platform's fan_en pin. The primitive counts above are from the generated Verilog. No hardware was accessed for this record."

- record_id: TOOL-026
  topic_id: TOOL
  title: "The READ gate's memory-clock offset sets the frame move at a read gap"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "fpga/ddr3_write opens each READ's DQS gate k memory clocks into its delayed PCLK: READ[i] follows the delayed READ of this PCLK for i >= k and of the previous one for i < k, bit 0 being the earliest clock, as upstream LiteDRAM's GW5 PHY uses the four bits. Streaming pattern 1d at read-run 32, gap 8, the word-frame move per read interruption, the same on all four lanes, was, in beats modulo 8: at read delays 2 to 7, 6, 4 and 2 at every gap for k = 0, 1 and 2, and 2 at only 77 to 461 of about 25,000 gaps in 5 ms for k = 3; at delay 1, 4 and 6 at every gap for k = 0 and 1 and no move at all for k = 2 and 3; at delay 0, 4, 6, 2 at 77 gaps, and 2 at every gap. Every lane matched in every eligible cycle at delays 0 to 5 and lost about 3 to 11 percent at delays 6 and 7."
  consequence: "The move TOOL-023 recorded is the gate opening at the wrong memory clock, not a property of the PHY: the step changes by 2 beats, one memory clock, per unit of k, and whole PCLK of delay only change which offsets are clean. At delay 1 with k = 2 or 3 a stream keeps one frame across interruptions, so a controller can fix byte order once instead of following slips. This is measured on streams of one pattern; single READs are TOOL-027."
  sources:
    - "TinyVCMI fpga/ddr3_write/wr_core.v (gate_win, command 0x25) and tools/ddr3_write_probe.py gate"
    - "Tang-PSX third_party/litedram/litedram/phy/gw5ddrphy.py, dqs_read = Cat(dqs_re_d, Replicate(dqs_re, 3)) for X4 DLL-on (BSD-2-Clause)"
    - "Direct observation on the Tang Console 138K, 2026-10-24"
  verification: "The open-flow image (SHA-256 466979d693fba0c147af379ca17ccb010ae4b4d6d167d1b080c4fc5eda18a0cd), equal on all 306 DDR3 tables to its Gowin build, was loaded with tangload and answered core ID 0x56; the in-core phase monitor counted moves for each of the 32 positions after a re-arm, every move being first seen at a gap. The single move counted at delay 1, k = 2 and 3 is the monitor's first comparison against a zeroed phase. The desktop tinytang.bin was restored afterwards and answered 0x54."

- record_id: TOOL-027
  topic_id: TOOL
  title: "Single closed-page READs do not yet return their burst whole"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "In fpga/ddr3_write's random mode, an ACTIVATE of one of sixteen rows -- banks 0 to 7, rows 0 and 1, each written across the whole row with its own aperiodic pattern -- then a READ with auto-precharge three PCLK later, one access every 8 PCLK, was checked by rd_check.v, which tests whether all four lanes hold the READ's pattern in any rotation with consistent even/odd pins, at each of 32 offsets after the READ. After every DQ bit was aligned with CALIB in a stream, no offset held the right pattern in at least 98 percent of READs at any of the 32 gate positions, about 2.4 million READs each. At delay 1, k = 2, the stream-stable position of TOOL-026, the right pattern was on all lanes at offset 10 -- the burst on the IDES8_MEM outputs 7 PCLK after the READ left the core -- in 12.5 percent of READs and at no more than 0.8 percent elsewhere. Failing captures kept each lane's pin consistency but carried other patterns, differing between lanes."
  consequence: "The open-flow PHY is still not usable by a controller issuing single READs, but the straddle is now measured rather than inferred and its fix is in the image: with the two-word reassembler of TOOL-029 the best position reconstructs 25.4% of READs at the expected rotation against 5.5% without it, so a burst genuinely does cross two captured words. What remains is not, as first read, a choice between two positions: TOOL-030 shows that closed-page scatter reads reach the capture at all only in a small and session-dependent minority, so the two-position split describes that minority and binding a burst to its command cannot repair the rest."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_check.v, tb_check.v and tools/sim_rd_check.sh"
    - "TinyVCMI fpga/ddr3_write/wr_core.v (R_RAND) and tools/ddr3_write_probe.py prewrite and random"
    - "Tang-PSX third_party/litedram/litedram/phy/gw5ddrphy.py, BitSlip on each IDES8_MEM output"
    - "Direct observation on the Tang Console 138K, 2026-10-24"
  verification: "The checker's unit simulation passes latency, lock, frame-jump, predicted-move and mis-framed-pin cases; the image simulation checks every random READ's bank timing. On the board the same image ran random --prewrite --sweep-gate, and a direct run at delay 1, k = 2 recorded the histogram. Revised 2026-10-24: the straddle was measured by a raw capture around a single READ (TOOL-029), the reassembler was built and its unit test passes, and the shipped image was measured at the stream-stable position with slips 1,526,697 of 6,013,517 READs, 25.4%, every reconstruction at the expected rotation, against 328,494 of 6,013,518 with the reassembler disabled; offset 19 passes 9.7% and the other 30 positions no more than 8%. The remaining two-position split is a measurement from the same histogram, not yet closed. Revised 2026-10-24: TOOL-030 swept the cadence and every gate position and found the scatter path captures a burst in under 2% of READs at any setting, so the split describes a small survivor population; the single-READ question is open as a capture failure, not as a framing choice."

- record_id: TOOL-028
  topic_id: TOOL
  title: "GowinSynthesis packs setting synchronizers into LUT-RAM shift registers"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "Gowin EDA 1.9.11.03 synthesis maps fpga/ddr3_write's two-flop synchronizers of link settings into the PCLK domain (x_p1 <= x; x_p2 <= x_p1) to counter-addressed LUT-RAM shift registers, whose read and routing put about 3 ns on PCLK paths whose timing report names the address counter's flop, pclk_cnt_0, as source. The Gowin build of the committed write image of 2026-10-24 (de5d085) misses PCLK at 89.9 MHz against 100 MHz with 14 failing endpoints and -8.6 ns total negative slack, which tools/build_ddr3_write.sh did not check. With (* syn_srlstyle = \"registers\" *) on wr_core, kept copies of the captured DQ words for rd_align and rd_check, and shorter single cycles in rd_align, the Gowin control of this cycle closes PCLK at 100.51 MHz with no negative slack; the open flow closes it at 126.29 MHz."
  consequence: "A Gowin control can miss timing silently, so build_ddr3_write.sh now fails when the Gowin report shows any negative slack. Earlier claims that the write image's Gowin build met timing were not checked by the build and should not be relied on for builds after the aligner was added."
  sources:
    - "TinyVCMI tools/build_ddr3_write.sh step 6 and build/ddr3_write/vendor/impl/pnr/probe_tr_content.html"
    - "TinyVCMI fpga/ddr3_write/wr_core.v, rd_align.v and rd_check.v"
  verification: "The committed source was rebuilt with Gowin in a scratch directory for the baseline; each change was followed by a Gowin rebuild and its timing report, and the final control passed the new gate inside tools/build_ddr3_write.sh."

- record_id: TOOL-029
  topic_id: TOOL
  title: "A single read burst straddles two captured words, and a per-lane beat slip reassembles it"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "A raw capture of all four lanes' DQ words for 24 PCLK after one isolated closed-page READ shows the burst not falling inside one IDES8_MEM word: for the first random READ, pattern 0x0d, the earliest capture cycle at which all four lanes reconstruct the pattern is cycle 11, lanes 0 to 2 needing beat slip 0 and lane 3 beat slip 4, which joins the last 8-s beats of the older word to the first s beats of the newer one exactly as upstream LiteDRAM's GW5 PHY BitSlip does. fpga/ddr3_write/rd_check.v implements that as runtime state: it registers the previous DQ word, forms {current, previous} per pin and shifts by a 3-bit per-lane slip, and command 0x2A v sets lane v[4:3] to v[2:0] with v[7] enabling the reassembler; it is disabled out of reset so nothing earlier changes, and tools/ddr3_write_probe.py random defaults to slips 0,0,0,4."
  consequence: "Single READs can be checked against the pattern their own READ asked for, which a stream could not show because neighbouring bursts carried the same pattern and a straddled word was still one of its rotations. The reassembler is a diagnostic path, not the controller interface: it raises the best-position pass rate by a factor of 4.6 but does not remove the second burst position, so a controller still has to bind a burst to the READ command that asked for it."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_check.v (dq_prev, dq_slipped, slip_enable, slip), fpga/ddr3_write/tb_check.v case 7 and fpga/ddr3_write/wr_core.v command 0x2A"
    - "TinyVCMI tools/ddr3_write_probe.py (set_slips, --slips) and docs/ddr3-open-flow.md: Reassembling a burst from two words"
    - "Tang-PSX third_party/litedram/litedram/phy/gw5ddrphy.py, per-IDES8_MEM BitSlip"
  verification: "The capture that established the cycle-11 and slip-4 result was a temporary 768-bit buffer whose 24-way enable drove the vendor control to 91.772 MHz with 768 failing endpoints; it was removed once read and is not committed, so those numbers stand as a measurement rather than a reproducible tool. The committed reassembler passes tb_check's seven cases, including slips 0,2,4,7 at 300 of 300 simulated READs, and the shipped image passes the image simulation. On the board at delay 1, k = 2, offset 11, 1,526,697 of 6,013,517 READs reconstructed at the expected rotation with slips 0,0,0,4 against 328,494 of 6,013,518 with the reassembler disabled; offset 19 passes 9.7%. The same image trains the read aligner in five of five sessions at read-run 255 and gap 255, presenting 26,000 to 26,201 bursts each in pattern order with err and drift clear, and does not train at read-run 32 and gap 8 while the vendor build of the same source does, which is the CK route difference of TOOL-022."

- record_id: TOOL-030
  topic_id: TOOL
  title: "Closed-page scatter reads do not reach the read capture, in the open and the vendor build alike"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "In fpga/ddr3_write's closed-page random mode -- ACTIVATE, then a READ with auto-precharge, one access every read_gap PCLK -- almost no READ's burst is captured at any point in the read window. With all sixteen pattern rows freshly written and every DQ bit calibrated, 4,820,348 READs at delay 1 and gate 2 classified as 0.07% at both known positions, 1.6% at 11 only, 0.47% at 19 only and 97.9% at neither, and every class's refresh phase spanned 0 to 1023. Sweeping the cadence through the existing read_gap moves nothing: 1.17% at gap 8, 1.14% at 16, 1.05% at 32, 0.95% at 128 and 0.64% at 255. Sweeping all 32 (delay, gate) positions at gap 255 peaks at 0.40%. The device and the address path are not at fault: memtest passes 12 of 12 cases over banks 0 to 3 and rows 0 to 2 on every lane, and a continuous stream through the same lanes at the same calibration matches 24,989 of 24,988 cycles. The sub-population that does arrive arrives at whole-word offsets -- 975 at 11, 438 at 19 and 80 at 27 in an unsaturated 0.04 s window -- so the failures are not a burst in the wrong position. The Gowin build of the identical source fails the same way: at delay 1 and gate 2 it classified 0 of 59,705,132 READs at either position, and over all 32 (delay, gate) positions at gap 255 no histogram offset held the READ's pattern in more than 39 of 189,708 READs, while the open build loaded in the same session classified 5.6% at delay 1 and gate 2. RCLKSEL, which every earlier scatter run left at 0, does not recover them either: over all 256 shared RCLKSEL, delay and gate settings of the open build the best pass rate was 3.0%, and the per-lane RVALID and RBURST levels sampled in random mode did not follow the pass rate. Failing READs mostly return clean patterns of other rows rather than mixtures -- 0x57, the last row prewrite writes, more than any other, and 0x35, 0x2d and 0x3b -- sometimes a different row's pattern on each lane of one READ, with lanes 0 and 1 and lanes 2 and 3 moving in pairs as the two x16 devices do."
  consequence: "The failure is in the RTL both flows build from, not in the open flow: TOOL-022's CK-route difference cannot be its cause. Neither a trained fixed latency, the two-word reassembler of TOOL-029 nor a shared RCLKSEL addresses it. Streams of one repeated pattern cannot show which READ a burst came from, so the stream results that pass prove only that bits arrive, and the controller work of TOOL-031 and TOOL-032 has no proven read path under it until isolated READs return their own data. The two structural differences from the proven controller are the per-lane READ gate and RCLKSEL with RBURST-level training of TOOL-033; the clean other-row patterns are consistent with lanes delivering an earlier READ's burst, which is a hypothesis to be measured by checking each capture against the last few READs' patterns. The session-to-session rate at identical settings has ranged from 0.4% to 25%, so it is not a stable marginal case that a retrain could absorb."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_check.v (burst-position classifier, frame 0x2B), fpga/ddr3_write/wr_core.v (rand_wait from read_gap) and tools/ddr3_write_probe.py (pos, random --sweep-gate)"
    - "TinyVCMI fpga/ddr3_write/tb_pos.v and tools/sim_rd_check.sh"
    - "TinyVCMI docs/ddr3-open-flow.md: Which position a lone burst lands in; Scatter reads fail in the vendor build too"
    - "TinyVCMI tools/ddr3_scatter_sweep.py"
  verification: "Measured on the Tang Console 138K on 2026-10-24 with the image whose .bin is c15996cbcd87b4c42e6939fdc7f1d6b5150ee70fbe36f9dc8953d062e8d7816d, equal on all 306 DDR3 tables to its Gowin build. calibrate aligned all 32 DQ bits on every lane at 24,957 of 24,958 eligible cycles before the classifier ran. The cadence sweep used the core's own rand_wait derivation rather than a new register, so it needed no rebuild. One sweep was discarded: a memtest over banks 0 to 3, rows 0 to 2 overwrote three of the sixteen pattern rows the classifier compares against, and the gate sweep taken next read 2.03%; it was repeated after prewrite, and only the clean 0.40% figure is recorded. The desktop core was restored afterwards and answered 0x54. Revised 2026-10-24: in one board session the Gowin build of the same source, .bin SHA-256 4de328a1b9c4d4f11fffe89bfa5617fb246134b01cda44f64c2fa7a6e7c71cf6, whose build/ddr3_write/vendor copies of rd_check.v and rd_align.v are identical to the committed files, and the open image c15996cb were each loaded with tangload, answered core 0x56, calibrated every lane to within one cycle of all eligible cycles, and ran pos and random --sweep-gate; tools/ddr3_scatter_sweep.py then swept the open image over RCLKSEL 0 to 7, delays 0 to 7 and gates 0 to 3 at 0.1 s each. The failing words were classified against the sixteen row patterns by rotation. The desktop core was restored and answered 0x54. Revised 2026-10-24: the lag classifier of TOOL-034 measured the earlier-READ hypothesis directly; lanes do hold recent READs' bursts, but at any per-lane gate and RCLKSEL a lane holds its own in at most about half of READs, because the deserializer word is valid only on some cycles, which TOOL-033's RVALID-written FIFO selects."

- record_id: TOOL-057
  topic_id: TOOL
  title: "The per-burst fill at the trained write alignment, at every pace"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "With command 0x30 setting the idle PCLK between the training fill's WRITEs, and the fill writing each burst's own address data at the alignment command 0x36 encodes as 10 (d 1 b 2, the alignment the image's own write search trains on this PHY), rd_check's READ log gives 1024 of 1024 closed-page READs holding their own address's data on all four lanes at paces 0, 1, 4, 16, 63 and 255, the last writing one burst every 2.56 us, with the pace-0 control repeated to the same figure. At the alignment encoded as 8 (d 1 b 0) the same fill gives 609 of 1024 at pace 0 and 0 of 1024 at paces 1, 4, 16, 63 and 255, and those five paced logs are byte-identical to one another."
  consequence: "The fill's column path is exact from back-to-back bursts to a burst every 2.56 us, so no column fault is being hidden by the fill's rate and TOOL-056's displacement belongs to the alignment rather than to the address. A paced row outlives TREFI -- 128 bursts a PCLK plus the pace each, about 13 us at a pace of 4 against 7.8 us -- so the fill refreshes mid-row when a gap is in effect and reopens the row at its column; the pace-0 path is unchanged. Any fill measurement must name the alignment, and tools/ddr3_fill_attrib.py now takes it from the image's training unless --wstep overrides it."
  sources:
    - "TinyVCMI commit 772f321, fpga/ddr3_write/wr_core.v (command 0x30, R_FILL steps 2, 5 and 6)"
    - "TinyVCMI tools/ddr3_fill_attrib.py, and .ai/core-log.md entry 86"
    - "TinyVCMI fpga/ddr3_write/tb_wr.v and tools/sim_ddr3_write.sh (the paced fill check)"
  verification: "Measured over one session on the seed-6 controller image (SHA-256 c989019307e79c32c1d51279a15f3aaf379dd6b2fa5f4c7380f44d3743fec5b3, pclk 100.01 MHz, 306 DDR3 tables equal to its vendor reference) loaded in TinyTang mode, powered from the host's 5 V over USB-C OTG (BRD-002) with the cooldown not recalled. The fill ran with address data on, READ spacing 12 PCLK, and the first 1,024 logged READs attributed; the paced logs were compared entry by entry. The same result is required in simulation at paces 0, 4 and 16 with one beat offset across paces, and the refresh interval holds there."

- record_id: TOOL-058
  topic_id: TOOL
  title: "The doubled-write image's test failures are reads, not the mask"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "On the seed-6 controller image (SHA-256 c9890193..., which trains to error 0 and d 1 b 2 in 422 trials and hands the bus over), the memory test fails steadily on lanes 1 and 2 and not at all on lanes 0 and 3, about 0.45 and 0.14 per cent of checked words. The first failing word is 0x8e, mask 0x00001000: the suppressed byte, lane 0 beat 3, holds the first write's pattern as the mask requires, 30 of 32 bytes hold the second write's, and one byte, lane 1 beat 2, holds neither pattern and belongs to no word within four addresses. Failures saturate DQ 9 and 11 on lane 1 and DQ 23 on lane 2, with DQ 17 at 9,970 and DQ 22 at 794, and sit at lane 1 beat 2 and lane 2 beat 6. Six of eight logged failures re-read correctly, so the words were written right and read wrong. Of read offsets 7, 8 and 9 only 7 reads at all, and moving one lane's read delay trades one lane against the other."
  consequence: "The mask path suppresses correctly on this image, so the mask is not the cause of these failures, and entry 81's reading that DM suppresses nothing does not hold for this build. The failures are read-side and appear only in the image whose test writes each word twice and reads it back at once: the qualified image eb59ee08, loaded on the same board in the same session with the same supply, trains to the same settings and runs 21 passes with zero lane errors. The doubled write and the address adder's new data patterns arrived together and are not yet separated, so the next experiment must vary the turnaround between the masked write and its read on its own."
  sources:
    - "TinyVCMI tools/ddr3_write_probe.py (ctrl --diag, --classify, --rd-off, margin)"
    - "TinyVCMI fpga/ddr3_ctrl/ddr3_bist.v, ctrl_glue.v (the doubled write, the error log, DM)"
    - "TinyVCMI .ai/core-log.md entries 81, 86 and 88"
  verification: "Measured on the Tang in one session, several minutes apart, on the seed-6 image c9890193... and the qualified image eb59ee08..., both loaded with tangload in TinyTang mode, powered from the host's 5 V over USB-C OTG (BRD-002), the cooldown not recalled. Lane errors were read from the status frame over 15 to 20 s of test per reading, and the classification, the per-DQ and per-beat counters and the re-read flags come from the test's own diagnostic pages. Read offsets 8 and 9 were set and cleared with the probe's counters reset between readings."

- record_id: TOOL-059
  topic_id: TOOL
  title: "The doubled write, not the data, is what the test failures belong to"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "Command 0x3C 0x50 + m sets two variables in ddr3_bist, m[0] folding the address with XOR and shifts only and m[1] writing each word once instead of twice, each latched at a pass boundary. On the seed-1 image (SHA-256 d31a2639...) in TinyTang mode, with the counters cleared per reading and 33,554,430 words checked, modes 0 and 1 (doubled write) give about 31 and 37 per cent lane errors on lanes 0 and 2 and about 2 per cent on lanes 1 and 3, while modes 2 and 3 (one write) give about 1.1 to 1.4 per cent on every lane; mode 0 repeats to within one per cent. On the seed-4 image (a8f043bb...) the test fails essentially every word on every lane at read offsets 6, 7, 8 and 9, while the entry-88 image c9890193 on the same board in the same session fails about 0.5 per cent of words on lanes 1 and 2."
  consequence: "The second write is what the failures belong to, roughly a factor of thirty, and the address fold is not separable from noise, so the data patterns are not implicated. The mask's suppression was already exonerated (TOOL-058). A residual of about 1.1 per cent survives with one write per word on this placement, against the qualified image's clean twenty-one passes, so either the halved write traffic matters or that placement is simply worse. Timing closure and read capture are independent: 106.19 MHz closed well and read nothing, which is why an image's clock speed is not evidence that it reads."
  sources:
    - "TinyVCMI fpga/ddr3_ctrl/ddr3_bist.v (tm_mode, pmode, the gen() fold argument, the merge-with-all-ones expectation)"
    - "TinyVCMI fpga/ddr3_ctrl/ctrl_glue.v (the 0x3C 0x5m decode) and tools/ddr3_write_probe.py (ctrl --tmode)"
    - "TinyVCMI .ai/core-log.md entries 88 and 90"
  verification: "Measured on the Tang in one session: both images loaded with tangload over the TinyTang console at ffff:5454, training error 0 and d 1 b 2 in 422 trials in each case, the test stopped, the mode set, the counters cleared and the test restarted so pmode latched at S_IDLE, then a four-second reading. Mode 0 was read twice and agreed. The same sequence covers simulation: tb_ctrl runs a pass in each mode and requires no lane error, and tools/sim_ddr3_ctrl.sh passes with its six mutants."

- record_id: TOOL-060
  topic_id: TOOL
  title: "The gap netlist places but its write-alignment search no longer passes"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "Six placements of the netlist carrying `S_WG` and an eight-bit gap, built from seeds 13 to 18, closed three at `pclk` 102.48, 100.63 and 101.72 MHz, each with 469 `DFFN` and 18 `DFFNS` on the CLKDIV, no LUT on a clock and all 306 DDR3 tables equal to the vendor reference, and refused three at 91.85, 93.74 and 94.33 MHz. On the Tang, seed 13 (`.bin` SHA-256 df117afd7c1adfdf1ae0f51b4b4c9dd28f36b825ffdf73301d9731f8ebc2cd32) and seed 16 (fad495a1f9514c9a840c93cea4518a3488649640d4059b616f746e82adccd20e) each train all four lanes but end `error 3` after 390 trials with no write alignment, 3 CALIB pulses a lane and windows of 52, 58, 46 and 50 taps centred at 28, 31, 25 and 27, and 53, 57, 46 and 50 centred at 28, 30, 25 and 27; with no write alignment neither image hands over, so the memory test never runs. The netlist before the gap, d31a2639..., trains `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane on the same board in the same session and runs the test."
  consequence: "The failing images are not evidence about the gap's logic, because the logic that trains is unchanged: `wr_core.v`, which holds `R_FILL` and the write-alignment search, is byte for byte the same file in d31a2639 and in both failing images, and the gap added only `S_WG`, `gap_cnt`, `tm_gap` and two decodes inside `ddr3_bist` and `ctrl_glue`, where `ddr3_bist` is held in reset by `ld_rst = !ctrl_own` until hand-over, its outputs are muxed away unless `ctrl_own`, `dm` is forced to zero meanwhile, and `S_WG` is entered only at a non-zero `tm_gap` whose reset value is zero. What the failures fit instead was read as a marginal capture on these placements, on the strength of 3 CALIB pulses a lane against the control's 7; that reading is withdrawn by TOOL-062, which shows the failing image returning a coherent wrong-address word, and by TOOL-064, which shows the failure repeating identically on five placements while the synthesised training cone differs from the pre-gap netlist's. The gap still cannot be measured, because no image of this netlist has handed over."
  sources:
    - "TinyVCMI commit af0d7a7, fpga/ddr3_ctrl/ddr3_bist.v (S_WG, gap_cnt, tm_gap) and ctrl_glue.v (0x3C 0x60 and 0x3C 0x70)"
    - "TinyVCMI build/gap/s13 and build/gap/s16 (nextpnr logs, image check), not committed"
    - "TinyVCMI build/tmode2/s1/ctrl.bin, the d31a2639 image of .ai/core-log.md entry 90"
    - "TinyVCMI docs/ddr3-open-flow.md: The gap netlist places, and its write search does not"
  verification: "Six seeds built six abreast with TINYVCMI_SKIP_SIM=1 from tools/build_ddr3_ctrl.sh at seeds 13 to 18, results in build/gap; seeds 19 to 24 were stopped in placement at the operator's direction. Two of the three closed images were loaded with tangload in TinyTang mode on the Tang powered from the host's 5 V over USB-C OTG (BRD-002) with the cooldown not recalled, and their training and test state read with tools/ddr3_write_probe.py ctrl; the control image was loaded between them in the same session. The board was restored to tinytang-lora.bin afterwards and answered core ID 0x54 (PROT-002). Not established: why these placements fail to train, and whether the gap works at all. Revised 2026-10-30, before the same cycle closed: the first version of this record read the two failing placements as excluding placement and putting the fault in the gap's change. Reading the sources withdrew that, because the training module is identical in the passing and failing images and the added logic is inert during training, so the record now states the placement reading as a hypothesis and the failing images as no evidence about the gap. The A/B has since run, without a rebuild, on the pre-gap images that already existed: a8f043bb, seed 4, trains error 0 to d 1 b 2 in 422 trials with 7 CALIB pulses a lane and hands over, while f5dbcd51, seed 6, fails -- error 3, lanes locked 0111, 2304 trials, no write alignment, and 3 CALIB pulses on the three lanes that locked -- loaded between the post-gap images on the same board in the same session. The pre-gap netlist therefore fails to train on some placements too, so the gap is not needed to explain the post-gap failures and training success is a property of the placement in both netlists; 3 CALIB pulses a lane after training marks a failing image and 7 marks a passing one, in both netlists. Three post-gap and three pre-gap placements, two of the three pre-gap ones training, is too small a sample to say either netlist trains less often. Every load was powered from the host's 5 V over USB-C OTG (BRD-002) with the cooldown not recalled, and the board was returned to tinytang-lora.bin answering 0x54 (PROT-002). Revised again 2026-10-30 (entry 4): five placements of this netlist now fail identically at 390 trials with 3 CALIB pulses a lane, so this is deterministic rather than a marginal placement, and the capture reading above is withdrawn -- see TOOL-062 and TOOL-064. Revised a fourth time 2026-11-22 (entry 7): the pre-gap netlist fails with the same 390 trials and 3 CALIB pulses a lane at seed 18 and trains at seed 25, so the identical failure is not specific to this netlist and the deterministic-synthesis reading is withdrawn in TOOL-064; whether the gap netlist trains less often is open."


- record_id: TOOL-061
  topic_id: TOOL
  title: "Route delay across the untimed DDR3 boundary does not separate placements that train"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "`tools/bnd_delay.py`, a nextpnr `--post-route` hook, reports `getNetinfoRouteDelay` from each DDR3 I/O cell to its fabric sink and back, which no timing report covers (TOOL-050). Inbound capture, `IDES8_MEM.Q` to the fabric, 512 crossings a placement: passing seed 1 median 1.926, p95 3.656, max 4.378 ns; passing seed 4 median 1.728, p95 3.530, max 4.816 ns; failing seed 6, of the same netlist as those two, median 2.454, p95 4.114, max 5.400 ns; failing seed 13, gap netlist, median 2.163, p95 3.656, max 4.727 ns. `DQS` `RVALID` and `RBURST` back into the fabric: median 3.141 and 2.693 ns on the passing pair against 3.652 and 2.719 on the failing pair. Each rerun reproduced its image's `pclk` exactly, 107.78, 106.19, 106.50 and 102.48 MHz."
  consequence: "The failing placement of the pre-gap netlist is worse than both passing ones on every statistic, by 27 to 42 per cent at the median, but the other failing placement sits between the passing two, so no threshold on these delays separates training from not training. The untimed boundary is real and its magnitude is not what decides the outcome, so measuring it further is not the way to make training reliable."
  sources:
    - "TinyVCMI tools/bnd_delay.py"
    - "TinyVCMI build/gap/s13/ctrl.json and a pre-gap netlist synthesised from commit a01b18c, placed at the recorded seeds with the hook"
    - "TinyVCMI docs/ddr3-open-flow.md: Why one placement trains and another does not"
  verification: "Four nextpnr runs, seeds 13 of the gap netlist and 1, 4 and 6 of the pre-gap netlist, each reproducing its image's recorded `pclk` so the placement measured is the one on the board. `$PACKER_VCC` and `$PACKER_GND` tie-offs were excluded, being constants rather than crossings. The two failing placements are known to fail from their own board loads (TOOL-060 and the pre-gap seed 6 load). Not measured: clock skew, which nextpnr models as equal at every sink so it cannot report it. Revised 2026-11-23 (entry 8): seven placements of 59443aa's netlist, three clean and four failing the memory test, measured the same way and per net, are not separated either (TOOL-067); what separates placements is fabric logic nextpnr never timed (TOOL-065)."

- record_id: TOOL-062
  topic_id: TOOL
  title: "A placement that fails to train returns a coherent wrong-address word, and the fill cannot name the address"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "On seed 13, a gap placement that fails training with `error 3`, the search's own checker (frame 0x27) held its pattern on 11 of 6,261 READs and its first failure was bank 0, row bit 1, burst 44, expecting `0x13`, with all four lanes disagreeing and all four holding `6b 94 6b 94 6b 94 6b 94`. Within each lane the pins agree and the odd pins are the inverse of the even, and the word is a rotation of fill pattern 26, `0x5B`, while `0x13` is pattern 8. The fill's pattern is chosen from the thirty aperiodic 8-bit necklaces by a fold of the address (`AD_PATTERNS`, `adata_pattern`), so 16,384 locations share 30 patterns: `0x5B` covers 512 of them, `0x13` covers 1,024, and in bank 0 row 1 alone bursts 28, 37, 95 and 102 all yield `0x5B`."
  consequence: "The failure is functional, not a marginal eye: the capture framed, the pins agree, and the data is valid address data from somewhere else, so the read delivered another location's word coherently on all four lanes. It cannot be attributed to an address with this instrument, because 512 locations produce that same pattern and a wrong burst matches by accident about one time in thirty, which also means the search's own pass is weak evidence. Giving the fill's per-burst data enough bits to name a location, as the memory test's `gen()` was given (TOOL-054), is what would make a failing search readable."
  sources:
    - "TinyVCMI tools/ddr3_write_probe.py: adata_pattern, AD_PATTERNS, ctrl --check"
    - "TinyVCMI fpga/ddr3_write/wr_core.v: the fill's address data and the check's class comparison"
    - "TinyVCMI docs/ddr3-open-flow.md: Why one placement trains and another does not"
  verification: "Measured on seed 13, `.bin` SHA-256 df117afd7c1adfdf1ae0f51b4b4c9dd28f36b825ffdf73301d9731f8ebc2cd32, loaded with tangload in TinyTang mode, powered from the host's 5 V over USB-C OTG with the cooldown not recalled; frame 0x27 read after training ended `error 3`. The aliasing was computed host-side from the RTL's own generator, and it reproduces the hardware's expectation exactly: bank 0, row bit 1, burst 44 gives `0x13`. Not established: which address the returned word belongs to, which this data cannot show."

- record_id: TOOL-063
  topic_id: TOOL
  title: "error 3 is post-framing, lane_cal is search latency, and the framing header describes dead code"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "In `wr_core.v`, `err` is 1 or 2 for a framing failure and 3 for no write alignment, so an image reporting `error 3` has already framed every lane. `lane_cal`, the CALIB count the probe prints per lane, is written once from `cal`, the index of the step-4 search's RCLKSEL sweep at the gate where the lane locked, so 3 against 7 is how many search rounds a lane needed and not how many framing pulses were sent. Framing's own pulses are counted by `pc` and never reported. The framing header comment describes pulsing each pin until it agrees with its first pin that holds a rotation, but the reference is pin 0 unconditionally (`wref = snap[64*li +: 8]`, pin 0 never pulsed), and the value computed for that first pin, `tgt_w`, is written and never read."
  consequence: "This project's log has read 3 CALIB pulses as hard framing and treated framing as the differing stage; both readings are wrong, and the difference between a placement that trains and one that does not lives after framing, in the write-alignment search. The reference-pin retry that the header implies does not exist, so a lane whose pin 0 captures badly aborts the whole training with `err 2` rather than trying another reference, which is a real fragility worth fixing even though it is not this failure."
  sources:
    - "TinyVCMI fpga/ddr3_write/wr_core.v: err declaration and comments, S_FR0 to S_FR8, wref/wnorm/wsel, tgt_w, cal, lane_cal"
    - "TinyVCMI tools/ddr3_write_probe.py: the per-lane CALIB reporting"
  verification: "Read from the source at commit 1829ef5, with the module header's own definition of `err` and grep confirming `tgt_w` has no reader. Cross-checked against the board: every failing image reports `error 3`, which this reading says means framing passed, and their recorded per-lane read windows match the passing images' to within a tap."

- record_id: TOOL-064
  topic_id: TOOL
  title: "The gap netlist's identical training failure also occurs in the pre-gap netlist"
  status: VERIFIED
  verified_date: 2026-11-22
  statement: "Five placements of the gap netlist fail training with the same numbers: seeds 13, 16, 18, 25 and 28 each report `error 3` after 390 trials, lanes locked `1111`, 3 CALIB pulses a lane, and passing windows of 52 to 53, 57 to 58, 45 to 46 and 49 to 50 taps centred at 25 to 28, 30 to 31, 24 to 25 and 26 to 27. Counting cells in the two synthesised netlists shows that Yosys did not map `wr_core` the same way although its source is byte-identical: inside the `core.` cone LUT3 falls from 6,597 to 5,906, LUT4 rises from 11,137 to 11,561, MUX2_LUT5 falls from 2,915 to 2,349 and DFF rises from 14,388 to 14,390, and over the whole design LUT2 falls 3,412 to 2,889, LUT3 9,999 to 8,837 and LUT4 rises 13,955 to 15,379. The pre-gap netlist, resynthesised on 2026-11-22 from commit a01b18c and reproducing those counts exactly, was placed at the gap netlist's failing seeds: seed 25 closes `pclk` at 102.07 MHz and trains `error 0` to `d 1 b 2` in 422 trials with 7 CALIB pulses a lane and hands over, on two loads; seed 18 closes at 103.39 MHz and fails exactly as the gap netlist does, `error 3` after 390 trials, lanes locked `1111`, 3 CALIB pulses a lane, windows of 54, 57, 47 and 51 taps centred at 29, 30, 25 and 27, its checker holding the pattern on 58 of 6,260 READs and all four lanes returning `a4 5b` repeated, pins agreeing; seed 16 closes at 100.57 MHz and was not loaded; seed 28 is refused at 90.50 MHz. The pre-gap netlist's earlier failure, seed 6, is a different mode, 2,304 trials with lane 3 unlocked. On seed 25 the memory test after hand-over fails almost every word on every lane at read offset 7."
  consequence: "The identical numbers on the gap netlist's five placements are what a failed write-alignment search reports, and the pre-gap netlist reports them too, so they are not a fingerprint of the gap netlist's synthesis and this record's earlier conclusion -- that the failure is deterministic and arrives through synthesis rather than placement -- is withdrawn. What remains is a rate: the gap netlist has trained on none of five placements and the pre-gap netlist on two of four (seeds 4 and 25 train; 6 and 18 fail), and samples this small cannot show the netlists differ. The matched pair also cannot isolate the netlist, because nextpnr's placement depends on the netlist and the two differ by 796 cells, so an equal seed is not an equal placement. The lower closing frequency is not the netlist's either, since the pre-gap netlist closes 100.57 to 103.39 MHz at these seeds and misses at seed 28. The fill's 30-pattern address data (TOOL-062) still prevents naming the location a failing search's data came from, and seed 25's near-total test failure after hand-over is another instance of TOOL-059's placement that fails every word."
  sources:
    - "TinyVCMI .ai/core-log.md entries 3, 4 and 7, and the seed logs in build/gap, not committed"
    - "TinyVCMI build/gap/pre: the pre-gap netlist from commit a01b18c's fpga/ddr3_ctrl/ctrl_glue.v and ddr3_bist.v with every other source at HEAD, synthesised by tools/build_ddr3_ctrl.sh's Yosys command, placed at seeds 16, 18, 25 and 28, not committed"
    - "TinyVCMI docs/ddr3-open-flow.md: Why one placement trains and another does not; The matched pair"
  verification: "The gap netlist's five loads were made in TinyTang mode on the Tang, each read through tools/ddr3_write_probe.py ctrl, with the desktop restored after each. The cell counts come from counting `cells` by `type` in the two Yosys JSONs, restricted to names beginning `core.` for the cone figure. Revised 2026-11-22 (entry 7): the pre-gap images were loaded to SRAM in one-wire mode with openFPGALoader -c ft2232 (TOOL-053) and read with tools/ddr3_write_probe.py --port /dev/ttyUSB1 --baud 2000000 ctrl, seed 25 twice (`.fs` SHA-256 9a0f836343cffc99f4b72c585760b465a6845c838b3de322e908a0fe3bc66a44) and seed 18 once (1251b81c9ef08aa7540d049e5138959b29986d60a9f69ff992576ddc44ad72ee), each passing the 469 DFFN and 18 DFFNS boundary check and the 306-table check against the vendor reference, powered from the host's 5 V over USB-C OTG (BRD-002) with the cooldown not recalled; the board was left in one-wire mode with seed 25 in SRAM and the desktop not restored. Seed 18 was first read 3 s after its load while training was still busy and read again once done. Not established: whether either netlist trains more often than the other, and why a placement makes the search fail."

- record_id: TOOL-065
  topic_id: TOOL
  title: "nextpnr times no path through a LUT1, LUT2 or LUT3"
  status: VERIFIED
  verified_date: 2026-11-24
  statement: "The nextpnr fork's `himbaechel/uarch/gowin/gowin_arch_gen.py` (`/run/media/vash/GIT/nextpnr-mathieufro` at 16237b0f, the source of the binary in use) adds a cell timing variant for `LUT4` (line 2454) and none for `LUT1`, `LUT2` or `LUT3`, while `synth_gowin` emits all four. A cell with no timing entry gets `timing_index` -1 and `get_port_timing_class_default` returns `TMG_IGNORE`, so no arrival time crosses it and every register-to-register path through one is checked for neither setup nor hold, without a warning. The baseline netlist of commit 59443aa holds 1,330 LUT1, 2,774 LUT2 and 8,300 LUT3. In the routed default image's `--report --detailed-timing-report` only 13,727 endpoints are timed against about 30,000 flops: none of the 445 `DFFN` and 18 `DFFNS` boundary registers, whose D is a LUT2, LUT3 or LUT4 fed through LUT3s, and 7 of the 15 bits of `ddr3_ctl`'s registered DRAM address, exactly the LUT4-driven ones. With every LUT1 to LUT3 rewritten as a LUT4 of the same function by `tools/lut4ify.py`, six placements of the same netlist close `pclk` at 52.70 to 59.76 MHz and the 50 MHz `core.rx.clk` at 43.5 to 47.6 MHz, against the 100.28 to 108.74 MHz the same netlist reported before. Fully timed, seed 1's report fails 687 `ddr3_ctl` endpoints by up to 7.49 ns (bank timer through row-open, read/write turnaround and refresh flags into a bank timer's enable, 16.74 ns over 14 levels), 1,281 `ddr3_bist` endpoints including its status and log outputs by up to 6.70 ns, 112 training endpoints on `core.rx.clk` by up to 4.43 ns and about 166 on `pclk` by up to 2 ns, and none of `dfi_phy`'s 283 or the boundary's 360."
  consequence: "Every open-flow image's timing figure so far covered only paths built from LUT4, the wide muxes and ALUs, so `PASS at 100 MHz` never meant the design met 100 MHz; fully timed it meets about 55, as Gowin's own timer said of its build (50.516 MHz). Untimed logic placed differently on every seed is the placement dependence that TOOL-049, TOOL-059, TOOL-060, TOOL-061 and TOOL-064 chased, and Yosys's differing LUT3 and LUT4 counts between netlists (TOOL-064) change what is untimed. Until the fork gives LUT1 to LUT3 the LUT4's arcs, every netlist must pass through `tools/lut4ify.py` before nextpnr, and an image is acceptable only if it closes fully timed. The I/O cells themselves stay untimed (TOOL-050), but their fabric side, the falling-edge boundary, meets its half PCLK."
  sources:
    - "nextpnr-mathieufro 16237b0f: himbaechel/uarch/gowin/gowin_arch_gen.py create_timing_info; himbaechel/arch.cc get_port_timing_class_default; common/kernel/timing.cc"
    - "TinyVCMI tools/lut4ify.py"
    - "TinyVCMI build/baseline (worktree at 59443aa): build/rep/default/report.json, build/lut4/s1 to s6 and build/lut4/rep1/report.json, not committed"
    - "TinyVCMI tools/ddr3_sta.py; build/timing/h1, h5, i1 and i2 dumps, not committed"
  verification: "The missing variants were read from the generator and confirmed on a design: the report lists LUT4-driven endpoints and omits those behind LUT1 to LUT3. `tools/lut4ify.py` was checked by evaluating all 16 inputs of each of the 12,404 rewritten cells against its original, all equal, with no other cell changed. The fully timed placements are seeds 1 to 6 of the baseline netlist with `--timing-allow-fail`. Not yet established on the board: that a fully timed image which closes at 100 MHz runs the memory test cleanly on every placement. Revised 2026-11-24 (entry 9): with `ddr3_ctl`'s decision pipelined and `ddr3_bist`'s check and log pipelined, a full report of one placement showed `ddr3_ctl`'s failing endpoints fall from 687 to 10, by 1.60 ns at worst, and `ddr3_bist`'s to 266, before the row table moved to registers and the check's compare and log write were registered; the final five placements close `pclk` at 73.56 to 82.37 MHz with their worst paths in the training's own logic in `wr_core`, no full report having been taken of them and with `core.rx.clk` at 42.90 to 46.60 MHz and some `mclk` read-burst toggles short; those five images run the memory test with no error on every placement (TOOL-068), so the controller no longer depends on placement while the training's paths remain unclosed. Revised 2026-11-24 (entry 10): `tools/ddr3_sta.py` was written because nextpnr reports one path per clock pair; as a `--post-route` hook it dumps every net's routed delays and offline it times every register endpoint with the chipdb's C1/I0 arcs, reading 5 to 10 per cent more route delay than nextpnr's report, so it errs pessimistic. On entry 9's seeds 1 and 5, which reproduced their images byte for byte, it found 220 and 214 failing `core.rx.clk` endpoints, nearly all `wr_core`'s link command decoder feeding `exec_cmd`, and 179 and 166 failing `pclk` endpoints, the worst in `ddr3_ctl`'s command decision, `hit` and timers, then `ddr3_bist`'s `cmd_valid`, `rd_check`, `rd_align` and `wr_core`'s command FSM, so entry 9's reading that the worst paths were the training's in `wr_core` was wrong for `pclk`. A first round of fixes closed `core.rx.clk` at 62 to 66 MHz and `mclk` at 761 to 798 MHz with no failing endpoint and raised `pclk` to 85.9 to 92.5 MHz on seeds 1, 3 and 5, with 122 to 276 `pclk` endpoints still failing, among them falling-edge boundary registers behind the single `ctrl_own` select and `ddr3_bist`'s pass compares. Revised 2026-11-24 (entry 11): the LUT1 to LUT3 arcs are now in a chipdb built by tools/nextpnr_arcs.sh (TOOL-070), with which raw netlists time as their tools/lut4ify.py rewrites do and the rewrite is no longer needed; ALU's I2, which the fork also leaves without an arc, is tied to a constant on all 6,780 ALUs of this design.  Fully timed on that chipdb, the restructured controller image closed pclk at 100.25 MHz, core.rx.clk at 62.84 MHz and mclk at 798.08 MHz (TOOL-072).  tools/ddr3_sta.py, which also times SDP block RAM outputs, still reports 32 pclk endpoints failing on that image, the worst in ddr3_ctl's m_n_r by 1.50 ns, where nextpnr's worst into the same registers is inside the period; the two agree hop by hop on routes but for 0.5 ns on the FIFO pointer's high-fan-out net, and why the tool finds a path nextpnr does not is not yet established."

- record_id: TOOL-066
  topic_id: TOOL
  title: "A failing placement fails deterministically, on named DRAM address pins"
  status: VERIFIED
  verified_date: 2026-11-23
  statement: "Loaded three times each, two failing images give a bit-identical first error, error XOR and eight-entry log. Baseline unpinned seed 2 (`.fs` SHA-256 76045eee1530e845d89eae9ebcb3b71e6edc10026f04278202f91e1f532bfec7) first fails word 0x2 with XOR `0x00840462` in all eight beats, then words 0x102, 0x202, 0x282, 0x2ab, 0x302, 0x382 and 0x402, each re-reading right; B1 seed 1 (`4fe7f9c6abf1cf4cdfa4b4add8ab5efc9ce8460b47ad843f1e2e63b496ae016e`) first fails word 0x0 with XOR `0x29008400` in all eight beats. At commit 59443aa `gen()` is an xorshift of `{a, k} ^ s ^ c_k` and so linear over GF(2): the XOR of two addresses' data is L((a ^ a') << 3), the same in every beat and every pass. Searching all 2^25 address differences, `0x00840462` has the single solution 0x4, column bit 2, so the READ of word 0x2 returned word 0x6 with DRAM A5 high, and `0x29008400` the single solution 0x1220010, row bits 7, 11 and 14 and column bit 4, DRAM A7, A11 and A14. On seed 2, A5's phase-0 route from `bnd_lo[7]` to the address serializer is 1.37 ns, inside the clean images' range, and its fabric source `glue.c_addr` is six tiles from the boundary register."
  consequence: "The placement-dependent failure is a deterministic logic fault on specific address bits, not a marginal analogue eye, and it lies upstream of the I/O boundary, in `ddr3_ctl`'s command decision, which TOOL-065 shows was untimed and 7.49 ns too slow. Training never sees it because its own address is nearly constant. A first error's XOR names the faulty address bits whenever the test's data is linear in the address; the adder `gen()` gained later (TOOL-054) gives that up, so this inversion applies to 59443aa's test."
  sources:
    - "TinyVCMI fpga/ddr3_ctrl/ddr3_bist.v at 59443aa: gen(); ddr3_ctl.v: go_a, q_a, cur"
    - "TinyVCMI tools/ddr3_write_probe.py ctrl --diag at 59443aa: err_addr, err_diff and the log"
    - "TinyVCMI build/baseline/build/bnd/free_s2/bnd.tsv, not committed"
  verification: "Each image loaded three times in one-wire mode with openFPGALoader -c ft2232 (TOOL-053) and read after hand-over through the probe's ctrl status and diagnostic pages; the clean default image, loaded as a control, logged no error. The address differences were found by evaluating L over all 2^25 differences and keeping those equal to the error XOR. Not established: which untimed path within `ddr3_ctl` produces each bit."

- record_id: TOOL-067
  topic_id: TOOL
  title: "What does not explain or cure the placement-dependent controller failures"
  status: VERIFIED
  verified_date: 2026-11-23
  statement: "On the baseline netlist of 59443aa, whose default seed is eb59ee08 (`.fs` SHA-256 38e6c2430260e66e8c273b0e7d51a26474510b38068b11051452643e535acaad), every image trains identically and the memory test after hand-over runs clean on 3 of 8 placements (the default seed, unpinned seed 6, pinned seed 4), with B1, the mask path re-applied, clean on 0 of 5 and B1 with DM tied low on 0 of 1. Pinning 1,302 boundary cells of a clean image with `tools/ddr3_pin_boundary.py` holds every pin and leaves the outcome placement-dependent. Re-running seven tested placements with the route-delay hook reproduces each placement and routing exactly, and no boundary delay, per net or by class, separates the clean three from the failing four, nor does the difference between the controller's and the training's capture routes. Decoding three bitstreams with Apicula's `gowin_unpack` and comparing against nextpnr's intent finds every LUT INIT and ALU function equal, every flop configured as Gowin's own bitstream configures it, every routed pip present after naming aliases and edge reflection, and no unexplained extra pip. Building without LUT RAM (`synth_gowin -nolutram`) gives 0 clean of 3 placements. An 8 ns `pclk` constraint gives a bit-identical image to the 10 ns one. Slowing the memory clock to 375 MHz cures baseline seed 2 and not B1 seed 1."
  consequence: "None of the I/O boundary's delays, boundary pinning, the bitstream's encoding of nextpnr's intent, LUT RAM, or a tighter timing target is the cause or a cure; the cause is TOOL-065's untimed fabric logic, and these are negative results to keep. Two caveats stand: a bitstream round-trip uses the same chip database on both sides, so it cannot catch a database that is wrong about the silicon, and this fork's placer and router do not respond to the SDC target, so a guard band cannot be bought by tightening it."
  sources:
    - "TinyVCMI tools/ddr3_pin_boundary.py, tools/ddr3_pin_seed.sh, tools/bnd_delay.py"
    - "apicula-mathieufro 495661a: gowin_unpack"
    - "TinyVCMI build/baseline, build/b1, build/b1g and build/nolr worktrees, not committed"
  verification: "All images loaded in one-wire mode (TOOL-053) and read with the probe's ctrl status for 60 to 90 s after hand-over, powered from the host's 5 V over USB-C OTG (BRD-002). The unpacker's naming of a falling-edge CLS as `REGMODE` LATCH with `CLKMUX_CLK` SIG was checked against Gowin's own bitstream of the same design, which decodes the same way. Rates of 3 in 8 and 0 in 5 are small samples."

- record_id: DDR3-004
  topic_id: DDR3
  title: "An open-flow DDR3 controller runs on the Tang Console 138K in DLL-off mode at 200 MT/s"
  status: SOURCED
  verified_date: 2026-11-24
  statement: "github.com/e-karge/gowin-ddr3 (Apache-2.0, created 2026-10-22, last pushed 2026-10-26) runs the Tang Console 138K's DDR3 in DLL-off mode with ODDR, IDDR and IODELAY primitives rather than the DDR3 serializers, sampling DQ on both clock edges and ignoring DQS on reads: at a 100 MHz CK, 200 MT/s, tested over 4 MB, at 50 MHz over 4 MB, and with a slow PHY at 50 MT/s over 16 MB, passing also at 120 and 130 MHz CK; its README notes that DLL-off mode is outside the guaranteed range of some parts. The GW5A builds need its own apicula and nextpnr branches (gw5a-iob-regs, gw5a-iodelay, gw5a-pll). Its core derives from nand2mario/ddr3-tang-primer-20k, a GW2A DDR3-800 design built with the Gowin IDE."
  consequence: "A slower open-flow route to working DDR3 on this board exists and is a fallback if DDR3-800 cannot be made robust; it shows nothing about 800 MT/s, the serializers or this project's toolchain forks."
  sources:
    - "github.com/e-karge/gowin-ddr3 README and repository metadata, read 2026-11-23 and 2026-11-24"
  verification: "Read from the repository's README and metadata only; not built or run here. Revised 2026-11-24 (entry 13): its README re-read through the GitHub API, adding the tested sizes, the other rates and the fork branches; unchanged since 2026-10-26."

- record_id: DDR3-005
  topic_id: DDR3
  title: "Open-flow DDR3 before this project, and what is new here"
  status: SOURCED
  verified_date: 2026-11-24
  statement: "On Lattice ECP5, LiteDRAM's ECP5 DDR3 PHY (ported by David Shah) has been built in the fully open Yosys, Project Trellis and nextpnr flow since about 2020, and LiteX boards such as the Versa ECP5 and the OrangeCrab use DDR3 that way; on Xilinx 7-series, LiteX with LiteDRAM is built with F4PGA (SymbiFlow) on boards such as the Arty, whose architecture tests include a LiteX DDR design, though no end-to-end DDR3 report was found. On Gowin, e-karge/gowin-ddr3 is open flow but DLL-off at up to 200 MT/s with DQS ignored (DDR3-004); nand2mario's DDR3-800 controller and Juste-Leo2/tang-primer-20k-ddr3-axi4, which uses OSER8_MEM, IDES8_MEM and DQS, both need the Gowin IDE; Apicula's primitive table lists no support for DQS, IDES8_MEM or OSER8_MEM, and Prokuma/Setsuna issue 5 reports a missing GW2A DQS BEL blocking a DDR3 PHY in nextpnr. No public open-flow Gowin DDR3 design using the hard DDR3 primitives or running DDR3-800 was found."
  consequence: "Open-flow DDR3 with an open controller is not new in general: ECP5 had it years earlier. What this project appears to be first to do, as far as a public search found, is DDR3-800 with the DLL on, in the JEDEC-rated mode, on a Gowin FPGA in a fully open flow, through the GW5A's hard DDRDLL, DQS, OSER8_MEM and IDES8_MEM, with its own controller and training, timed at 100 MHz on every path and tested over the whole 1 GiB warm and cold. Claims are to be worded as the first known, not the first."
  sources:
    - "github.com/enjoy-digital/litedram README (ECP5 DDR3 PHY); github.com/enjoy-digital/linux-on-litex-vexriscv (versa_ecp5 with Yosys+Trellis+nextpnr); groups.google.com/g/linux-litex/c/P1nRNzy6MlM (LiteDRAM's ECP5 port); FOSDEM 2024 'Using the ECP5 for Libre-SOC prototyping' slides (OrangeCrab DDR3L with LiteDRAM)"
    - "f4pga-examples.readthedocs.io xc7 LiteX demo; symbiflow-arch-defs xilinx/xc7/tests/soc/litex/mini_ddr_eth"
    - "github.com/e-karge/gowin-ddr3; nand2mario.github.io/projects and /guides; github.com/Juste-Leo2/tang-primer-20k-ddr3-axi4; github.com/YosysHQ/apicula/wiki/Supported-primitives; github.com/Prokuma/Setsuna/issues/5, all read 2026-11-24"
  verification: "Web searches and the cited pages only, on 2026-11-24, at the user's request before the v0.1.0 release; nothing was built or run. The ECP5 result is well attested but its exact first date and the 7-series end-to-end result were not pinned down. Absence of an earlier Gowin result is the absence of what a search found, not proof."

- record_id: TOOL-068
  topic_id: TOOL
  title: "The PHY cannot read a READ issued two PCLK after a READ"
  status: VERIFIED
  verified_date: 2026-11-24
  statement: "With `dfi_phy.v` of 59443aa trained to `d 1 b 2`, read offset 7 and rotations 0 on every lane, a READ that reaches the DFI exactly two PCLK after the previous READ returns not its burst but one beat pair repeated four times, the bus between two bursts, while READs one PCLK apart and three or more apart read whole. A controller issuing one command per two PCLK failed every odd in-order word identically on five placements, word 1 returning word 0's beats 0 and 1 three times and then word 2's; with same-row bursts streamed one per PCLK, five placements failed identically 1,627 words a lane in 45 s, every one a random READ that hit a row already open in another bank, about 1 in 32,768 READs, each returning one beat pair repeated and re-reading right; with no READ or WRITE ever two PCLK after the last, the same five placements ran 81 passes of the 1 GiB test in 60 s with no error."
  consequence: "`ddr3_ctl.v` issues a READ or WRITE either one PCLK after the last (a same-row stream) or three or more after it, never two, and `tb_ctrl.v` fails any controller that does, since the simulation's PHY model reads such a READ correctly and missed both failures. WRITEs two PCLK apart were not separately measured and are kept out by the same rule. TOOL-030's closed-page scatter READs that fail may be this spacing."
  sources:
    - "TinyVCMI fpga/ddr3_ctrl/ddr3_ctl.v: cas_last; tb_ctrl.v: the two-PCLK check"
    - "TinyVCMI build/baseline/build/pipe2, pipe3 and pipe5 seeds, not committed"
  verification: "Each image loaded in one-wire mode (TOOL-053) and read with tools/ddr3_write_probe.py ctrl and ctrl --diag; the returned words were reconstructed from the logged error XOR and 59443aa's linear gen(), as in TOOL-066. The bench check was confirmed to fail the controller without the rule and pass it with the rule. Not established: why the read capture misses this one spacing."

- record_id: TOOL-069
  topic_id: TOOL
  title: "Yosys merges copied flops despite keep; instantiated DFF primitives survive"
  status: VERIFIED
  verified_date: 2026-11-24
  statement: "With the Yosys in `/home/vash/oss-cad-suite` and `synth_gowin -family gw5a`, behavioural registers given identical D inputs are merged into one flop even when declared `(* syn_preserve = 1, keep = 1 *)`: seven copies of `wr_core`'s `ctrl_own` written as a `(* keep *) reg [6:0]` came out as the single `core.ctrl_own_DFF_Q`; `dq_r` and its `keep` copy `dq_ra`, both `<= dq_q`, came out as 256 flops named `dq_ra`, not 512; and `rd_align`'s 64-bit `rot_pat_r`, eight rotations of one 8-bit pattern each a permutation of the same bits, came out as 8 flops. Seven Gowin `DFF` primitives instantiated with `(* keep *)` under `ifdef SYNTHESIS`, all with the same D, came out as seven separate `DFF` cells beside the original."
  consequence: "A register can be replicated to cut fan-out or to let copies land near their loads only by instantiating primitives, so the comments in `wr_core.v` (dq_ra) and `rd_align.v` (rot_pat_r) that describe kept copies describe no copy, and any timing fix that relies on a behavioural duplicate does nothing. `ctrl_own`'s copies for ctrl_glue's bus mux are `DFF` primitives for this reason, with a behavioural register in simulation."
  sources:
    - "TinyVCMI fpga/ddr3_write/wr_core.v: g_own, own_cp, dq_ra; fpga/ddr3_write/rd_align.v: rot_pat_r"
    - "TinyVCMI build/timing/synchk/ctrl.json and build/timing/i2/ctrl.json, cell names and types counted, not committed"
  verification: "Cells of type DFF* whose names contain the copied registers were counted in the synthesised JSON of the same sources with the behavioural copies and then with the primitives. Not established: which Yosys pass merges them (opt_merge is the likely one) or whether an attribute on the cell rather than the wire would stop it."

- record_id: TOOL-070
  topic_id: TOOL
  title: "nextpnr times no path into a LUT RAM's data inputs"
  status: VERIFIED
  verified_date: 2026-11-24
  statement: "In the fork's `himbaechel/uarch/gowin/gowin_arch_gen.py` (16237b0f, line 2492) the RAM16SDP4 cell variant's data-input setup check is added as `sram.add_setup_hold(\"CLK\", f\"DI[{di}\", ...)`, with no closing bracket, so the arcs name ports `DI[0` to `DI[3` that do not exist and no path into a LUT RAM's DI is timed or weighted by the timing-driven placer; the RAD-to-DO and CLK-to-DO arcs beside it are correct. The line, like the missing LUT1 to LUT3 variants of TOOL-065, comes from upstream nextpnr commit ccdc2f6f1 (2023-10-05) and is inherited by the mathieufro and aquasock forks; whether current upstream still has either was not checked. `tools/nextpnr_arcs.sh` regenerates the GW5AST-138C chipdb from the unmodified generator, requires it to equal the installed chipdb byte for byte (it does), then applies `tools/nextpnr_arcs.patch` -- the bracket and LUT1 to LUT3 variants taking the LUT4's arcs -- and installs the result (SHA-256 ec0b7e93f94bdd93...) beside a copy of the binary in /home/vash/tools/nextpnr-tinyvcmi-arcs, leaving the installed toolchain and the fork untouched."
  consequence: "Every open-flow timing figure before this chipdb, the 96 to 99 MHz figures of entry 10's cycle included, left out the controller's request FIFO writes and its owed-read FIFO, whose paths ran 4 to 5 ns of routing from the memory test's address; with it nextpnr's figure covers them, and closure is measured on it. Images that matter are built with NEXTPNR_HIMBAECHEL pointing at the patched copy until the fork itself carries the patch, which needs the user's approval."
  sources:
    - "nextpnr-mathieufro 16237b0f: himbaechel/uarch/gowin/gowin_arch_gen.py create_timing_info; git blame ccdc2f6f1"
    - "TinyVCMI tools/nextpnr_arcs.sh, tools/nextpnr_arcs.patch"
  verification: "The unpatched regeneration was compared with cmp against the installed chipdb and the patched one diffed at the .bba level, 260 added lines of timing tables. The script was rerun into a fresh directory and produced the same patched chipdb. With it, round eight's netlist timed 82.34 MHz through lut4ify and 89.29 MHz raw at seed 4, against 83.38 MHz on the old chipdb. Not checked: upstream nextpnr's current generator."

- record_id: TOOL-071
  topic_id: TOOL
  title: "The heap placer's legaliser fails near the DDR3 I/O at default density"
  status: VERIFIED
  verified_date: 2026-11-24
  statement: "With the controller image at 24 per cent of LUT4s and 23 per cent of flops, nextpnr's heap placer stopped with `Unable to find legal placement for all cells` on three of five, two of eight and five of seven seeds in successive rounds, after `total_iters_noreset` passed max(5000, 8 x cells) in `placer_heap.cc`. A `--debug` run of a failing seed showed the legaliser re-placing plain DFFs of the 256-bit data paths that meet at the DDR3 I/O (rd_check's ex_prev, ddr3_bist's ck_got and c0_got, ddr3_ctl's dfi_wrdata and wr_hold, dfi_phy's rs2 to rs4, wr_core's dq_ra) about 180,000 times in 200,000 attempts. On three refused seeds `--placer-heap-no-ctrl-set` failed again; `--placer-heap-beta 0.7` (the spreader's maximum density, default 0.9) placed all three at 85.21 to 93.76 MHz, and 0.6 placed two at 81.47 and 85.98 MHz and refused one. Adding 256 flops beside those paths made it fail more often and removing them less."
  consequence: "The refusals are local crowding, not capacity, and builds use --placer-heap-beta 0.7. A change that adds wide registers near the DDR3 I/O raises the refusal rate and is better made another way."
  sources:
    - "nextpnr-mathieufro 16237b0f: common/place/placer_heap.cc legalise_cell, cfg.beta, disableCtrlSet"
    - "TinyVCMI build/timing/i3, i7w, i7b6, i7b7, i7n and i3/dbg3, not committed"
  verification: "Counted from the logs of every seed of rounds three to fourteen; the debug tail kept the last 200,000 legalisation lines of seed 3. Not established: a setting that never refuses."

- record_id: TOOL-072
  topic_id: TOOL
  title: "Delay-driven LUT mapping closes the controller at 100 MHz fully timed"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "synth_gowin ends with `abc9 -maxlut 8 -W 500`. On the same sources, round four's -W 1500 gave 91.17 and 91.86 MHz where -W 500 gave 84.44 and 81.38 MHz on the same seeds. On the fully timed chipdb (TOOL-070) and with the restructured sources of entry 11, round fourteen's -W 3000 -D 9000 mapping placed five seeds at 100.25, 95.13, 90.64, 92.00 and 88.23 MHz and the -W 1500 mapping four at 93.92, 94.38, 95.85 and 93.10 MHz; seed 1 of the former (`.fs` SHA-256 56981a03543437999b7a63a7f16034038949a052db74d1eed59fe24bed2a3a0c) closed pclk at 100.25 MHz, core.rx.clk at 62.84 MHz and mclk at 798.08 MHz, all 306 DDR3 tables equal to the vendor reference. Across rounds, one netlist's seeds spread about 10 MHz."
  consequence: "tools/ddr3_ctrl_sweep.sh builds with -W 3000 -D 9000, --placer-heap-beta 0.7 and the patched chipdb, and images are chosen by seed among those that close; a source change is judged by its median over several seeds, not its best one. Mapped as LUT4 only (-maxlut 4) the design did not place at all."
  sources:
    - "TinyVCMI tools/ddr3_ctrl_sweep.sh; build/timing/i4, i4w, i13, i13d, i14 and i14d, not committed"
  verification: "Frequencies are nextpnr's final figures after routing. Seed comparisons are paired on identical netlists except for the mapping. Small samples: five and four seeds in round fourteen. Revised 2026-11-24 (entry 12): tools/ddr3_ctrl_sweep.sh regenerated seed 1's netlist and image byte for byte, and twelve further seeds, 6 to 17, closed pclk at 87.89 to 97.14 MHz, none at 100, so over seventeen seeds the median is 93.11 MHz, the mean 93.60 MHz with a standard deviation of 3.30 MHz, and one seed in seventeen closes; mclk passed on all, at as little as 402.74 MHz. Their critical paths were ddr3_ctl's m_n_r from the FIFO read pointer on five seeds, wr_core's pause bookkeeping on four, rd_check on two and ddr3_bist's rcnt enable on one. The closing image trained and ran clean from a cold start (core-log entry 12). Revised 2026-11-25 (entry 16): the AE350 image (fpga/ae350_ddr3, built by tools/ae350_ddr3_sweep.sh with the same mapping and settings) spread the same way: with ddr3_ctl's FIFO head row and cmd_ready registered, 32 seeds of one netlist closed pclk at 87.56 to 100.28 MHz, median 96.41 MHz, mean 95.46 MHz, standard deviation 3.51 MHz, and one seed in 32 (seed 25) closed; 15 seeds of the netlist before those two registers had a median of 92.22 MHz and none closed, nine of them failing on m_n_r from fq_r. With them the failing paths no longer share one cause: ddr3_bist's retry and log decisions, rd_check, ddr3_bist's expected data, the CPU port's cmd_valid into ddr3_ctl and wr_core's pause bookkeeping."

- record_id: TOOL-073
  topic_id: TOOL
  title: "nextpnr times an asynchronous clear as a path through the register"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "In the fork's Gowin timing, as built by tools/nextpnr_arcs.sh, a DFFCE's CLEAR input has a combinational arc to Q, 1.43 ns in the C1/I0 report, so a path is timed from the reset source through the register. In the AE350 image's second trial (core-log entry 15, seed 1) the bus_clk critical path therefore began at the reset generator's flop in ae350_sys, ran through a LUT1 inverter into the CLEAR of ahb_ram's sd_addr and out of its Q, and on through the bridge's line-buffer compare into the CE of x_wd, 14.51 ns at 68.92 MHz, where the same path from sd_addr's clock is about 9.5 ns. With every fabric register on bus_clk reset synchronously instead, which Yosys maps onto DFFRE's reset pin, 47 placements of two netlists closed bus_clk at 82.73 to 95.22 MHz against 75."
  consequence: "Every asynchronously reset register puts its reset source at the head of every path through it, so such a reset makes a design look slower than it is, and nothing here showed that the release of such a reset is checked. Fabric logic in this project takes a synchronous reset, generated once per clock domain with an asynchronous assert and a synchronous release; an asynchronous clear is kept only where the clock may be stopped, such as the reset generator itself, whose CLEAR arc from cpu_run then appears as a pclk-to-bus_clk path."
  sources:
    - "TinyVCMI build/ae350/a2/s1/nextpnr.log, bus_clk critical path; build/ae350/a3, a4 and a5 seed logs, not committed"
    - "TinyVCMI fpga/ae350_ddr3/ae350_sys.sv, ahb_ram.sv, ahb_ddr3.v, ahb_boot_rom.sv and exts_uart.sv"
  verification: "Read from nextpnr's own critical-path report, where the CLEAR-to-Q hop is listed as logic. The 1.43 ns figure is the report's, not read from the chipdb, and whether the generator models any recovery check was not looked for in its source. The netlists were counted: under soc, entry 15's second trial held 975 DFFCE and 13 DFFPE, asynchronous clear and preset, beside 638 DFFRE, and the synchronous-reset netlist holds none, 1,638 DFFRE and 16 DFFSE."

- record_id: TOOL-074
  topic_id: TOOL
  title: "Only one CLKDIV clock can be global, and the router's error then names the wrong arcs"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "The aquasock Apicula fork lets the CLKDIV escape wires 105 to 112 enter the centre clock mux only at (54,88) SPINE18, into CBRIDGEOUT_BOTTOM2 (TinyNES DEV-017). The AE350 image's DDR3 PHY clock pclk comes from the CLKDIV at LEFTSIDE[4] (escape wire 105), and a pixel clock from a CLKDIV at RIGHTSIDE[4] (escape 111) made a second: in every one of 49 placements of that netlist, whichever of the two the global router took second got no dedicated route to any sink -- pclk's 25,036 sinks or pix_clk's 632 -- whatever the routing order, NPNR_GOWIN_CLK_FIRST, the placement region or the nextpnr binary (the fork's stock build or tools/nextpnr_arcs.sh's). router1 then reported 'Failed to find a route for arc N of net pclk' (or pix_clk) and stopped, and the fork's final check named the first arc left unrouted, the HDMI serial clock into an OSER10's FCLK or the ground tie into hdmi_pll27's CLKFB, which the image without the second CLKDIV routed every time."
  consequence: "A design here may have one CLKDIV-derived clock on the global network, and the DDR3 PHY's pclk is it; any other clock must come from a PLL output (TOOL-075). When nextpnr fails with an unrouted arc, count the global router's 'Failed to route net' warnings per net before believing the arc it names: a clock with thousands of them has fallen off the global network, and the named arc is collateral."
  sources:
    - "TinyNES .ai/core-reference.md DEV-017 (the fork's single CLKDIV entry)"
    - "TinyVCMI build/ae350/v1, v1o, v2, v4a, v4b and stock nextpnr logs, not committed"
  verification: "Counted from the logs of every placement; the unroutable sinks were named by a --pre-route probe as ordinary pclk flip-flops across the die (rd_check, the video FIFO, ddr3_ctl's write data), not cells near the HDMI bank. The fork's Python bindings have no getWireByName, getBelName or getGridDimY, so the probe used locations and users. Not established: whether another centre entry for CLKDIV clocks is safe, which DEV-017 says is unmeasured."

- record_id: TOOL-075
  topic_id: TOOL
  title: "Which PLL outputs reach the global network, and a pixel clock on general routing"
  status: VERIFIED
  verified_date: 2026-11-25
  statement: "In the AE350 image, CLKOUT0 of the DDR3 PLL at PLL_L[0] (mclk) and of the CPU PLL at PLL_R[0] (bus_clk) route on global resources only, while the CPU PLL's CLKOUT1 (core_clk to the AE350) has no dedicated route, as in TinyNES. hdmi_pll at PLL_R[3] reached the global network from neither output: the pixel clock on its CLKOUT1 and then on its CLKOUT0 got no dedicated route to any of its 632 sinks on 14 and 13 seeds, and went on general routing. So routed, it timed at 91.86 to 107.15 MHz against 74.25 with no hold violation reported, and seed 3 (.fs f9574b4f...) showed the whole picture right on the board (VIDEO-003)."
  consequence: "The pixel clock is taken from hdmi_pll's CLKOUT0 (VCO / 20) with the serial clock on CLKOUT1 (VCO / 4), and runs on general routing; tools/ae350_clock_check.py accepts that, an empty bridge set, beside TinyNES's two measured spine sets. A clock on general routing has more skew than a global one, so a seed is still accepted only on nextpnr's full timing, holds included, and a picture fault when hot would point here first."
  sources:
    - "TinyVCMI build/ae350/v5 and v6 nextpnr logs, not committed; tools/ddr3_write.py HDMI_PLL"
    - "TinyNES build/ae350_soc/nextpnr.log (core_clk's dedicated route)"
  verification: "From the global router's messages in every seed and the routed design of seed 3 (no CBRIDGEOUT pip on pix_clk). Why PLL_R[3]'s CLKOUT0 has no global route when PLL_R[0]'s does was not looked for in the chipdb. Measured on the board once, warm."

- record_id: TOOL-076
  topic_id: TOOL
  title: "The xPack toolchain has no C++ threads; GCC 15.2.0 rebuilt with POSIX threads runs them on the A25 over a cooperative pthread layer"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "xPack riscv-none-elf-gcc 15.2.0-1 was configured --disable-threads --disable-tls with newlib 4.5.0.20241231: 'Thread model: single', and its rv32imc/ilp32 libstdc++ leaves _GLIBCXX_HAS_GTHREADS undefined, so std::thread, std::mutex and std::condition_variable do not exist, and libgcc's emulated TLS keeps one copy of every thread_local. newlib declares the pthread functions only with _POSIX_THREADS and clock_gettime and CLOCK_MONOTONIC only with _POSIX_TIMERS and _POSIX_MONOTONIC_CLOCK, none defined for riscv, and its libc provides gettimeofday but no clock_gettime, nanosleep, sched_yield, usleep, sleep or sysconf. GCC 15.2.0 built from its signed tarball with --enable-threads=posix --disable-tls for rv32imc_zicsr_zifencei/ilp32 against a copy of the xPack's newlib whose sys/features.h defines those options gives 'Thread model: posix' and _GLIBCXX_HAS_GTHREADS; libstdc++'s configure, unable to link-test in a cross build, enables nanosleep, sched_yield and the clocks only for target OSes it lists, which bare-metal elf is not, so without a configure case this_thread::yield() compiles to nothing. Its crtbegin.o and crtend.o carry a .tm_clone_table section the xPack's lack. crtbegin's __EH_FRAME_BEGIN__ starts the frame table the unwinder registers, so a .eh_frame linked before crtbegin.o is never found: with the runtime's objects ahead of it, the first exception thrown through pthread_once (built -fexceptions) called terminate, and with crtbegin.o first it unwound. On the board firmware/apps/thread_test, built so on firmware/rt/pthread.c, passed threads and joins, mutex exclusion with yields inside, a 1,000-item condition-variable queue, recursive_mutex, shared_mutex with up to four readers at once, per-thread thread_local values and destructors, call_once retried after a throw, promise and future, sleep_for 50 ms in 50.00 ms and wait_for 20 ms in 20.01 ms, independent exceptions in two threads, detached threads, and 1,000 create-join rounds in 3.4 ms with no heap growth; std::thread::hardware_concurrency() returns 0."
  consequence: "VCMI's threads, locks and thread_local variables can be compiled and run as they are, provided the engine and every C++ library it links are built with the threaded toolchain (rt.mk's RT_THREADS) against its sysroot, since mutex and attribute layouts follow that sysroot's feature options. Threads are cooperative (AE350-005): a thread runs until it waits or yields, and errno and newlib's heap and streams are shared, which is safe only because nothing switches inside them. The first thread keeps crt0's 64 KiB block-RAM stack; others get 8 MiB from the heap, as glibc gives on Linux, unless their attributes ask otherwise, with a guard of 64 words at the bottom checked at every yield and finish. thread_local destructors depend on firmware/rt/pthread.c running key destructors newest key first, since libgcc's emutls frees the storage from an older key. hardware_concurrency() is unused by VCMI 1.7.5's client, lib, server and AI; oneTBB asks sysconf, which says 1."
  sources:
    - "xPack riscv-none-elf-gcc 15.2.0-1: 'riscv-none-elf-g++ -v' (Configured with ... --disable-threads --disable-tls --with-newlib), riscv-none-elf/include/c++/15.2.0/riscv-none-elf/rv32imc/ilp32/bits/c++config.h, distro-info/licenses (newlib-4.5.0.20241231), nm of lib/rv32imc/ilp32/libc.a"
    - "GCC 15.2.0 source: libstdc++-v3/acinclude.m4 GLIBCXX_ENABLE_LIBSTDCXX_TIME, include/std/mutex (call_once without TLS), src/c++11/mutex.cc (__once_proxy); libgcc/crtstuff.c (__EH_FRAME_BEGIN__)"
    - "TinyVCMI tools/build_toolchain_threads.sh, firmware/rt/pthread.c, firmware/rt/thread_switch.S, firmware/rt/rt.mk, firmware/rt/link.ld, firmware/apps/thread_test; build/board/thread_test-1.log, thread_test-2.log and thread_test-regress.log, not committed; core-log entry 49"
  verification: "Built on the host on 2026-11-28 (core-log entry 49); thread_test run on the board twice under TinyTang c46548b in 2-wire mode, seed 8 of build/ae350/e1, both TinyVCMI THREADS OK, 0 wrong, after a first run that showed the missing sched_yield and the unwinding failure; card_test, atomic_test and sdl_test, built by the xPack toolchain with the new link order, passed again. Preemption, a thread that never yields, and the cost of the engine's own locking are not measured. Revised 2026-11-28 (core-log entry 52): the toolchain now targets rv32imfdc_zicsr_zifencei with the ilp32 calling convention, so libgcc, its unwinder and libstdc++ use the A25's FPU while newlib's soft-float rv32imc libraries link unchanged; rt.mk builds threaded programs the same way (RT_FPU), tv_thread_switch also keeps fs0 to fs11 and fcsr, loading fcsr twelve instructions before writing it (AE350-013), and crt0 turns the FPU on and clears fcsr. thread_test, deps_test, card_test and the new fpu_thread_test (four threads each holding its own rounding mode and fs3 across 20,000 yields, with the profiler interrupting at 10 kHz) passed on the board. Revised 2026-11-28 (core-log entry 51): the default stack went from 1 MiB to 8 MiB and gained the guard after VCMI, with 1 MiB threads, jumped into the middle of the trap handler and spun there just after creating its SDL renderer, and ran past that point with 8 MiB; and the toolchain now defines int32_t and uint32_t as int and unsigned int (TOOL-078), after which thread_test, deps_test and card_test passed again on the board."

- record_id: TOOL-077
  topic_id: TOOL
  title: "VCMI's libraries build and run on the AE350 with the threaded toolchain, given what newlib and a bare-metal target lack"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "zlib 1.3.1, minizip-ng 4.0.10, libsquish 1.15, Boost 1.90.0 and oneTBB 2022.3.0 (MiSTer-VCMI's versions, tarballs equal to MiSTer's copies by SHA-256) build for rv32imc_zicsr_zifencei/ilp32 with GCC 15.2.0 with POSIX threads (TOOL-076). What stood in the way: newlib for riscv implements no lstat, utime, statvfs, posix_memalign (declared, absent from libc.a), semaphores or dlfcn, and its <dirent.h> is an #error stub; a bare-metal riscv-none-elf compiler defines no OS macro, so Boost.Config selects no platform and Boost.Container's mutex takes its Win32 branch, and oneTBB stops with 'Unknown platform/compiler' and two 'Unknown OS' errors; without the A extension GCC defines __GCC_ATOMIC_*_LOCK_FREE as 1, and Boost.Atomic's lock pool then refuses the target ('native atomic operations not implemented for bytes'); in a cross build CMake feature checks only compile, so Boost.Filesystem took fdopendir, declared but not implemented, as present; Boost.Locale depends on Boost.Thread, Boost.Container's dlmalloc includes sys/mman.h unless HAVE_MMAP is 0, oneTBB enables resumable tasks (ucontext, mprotect), IPO and PIC by default, and -fPIC code needs a .got the linker script must place. Given firmware/rt's posix.c, dlfcn.h, semaphore.h and wrapping sys/stat.h, sys/statvfs.h and sys/utime.h, a force-included tinyvcmi_target.h defining TINYVCMI_AE350 and BOOST_PLATFORM_CONFIG (Boost's own generic-unix feature detection), the atomic lock-free macros set to 2, Boost built without Locale and with fdopendir set absent, and oneTBB patched in four places, firmware/apps/deps_test on the board round-tripped 64 KiB through zlib, a 20,000-byte entry through an in-memory zip, produced libsquish's DXT1 block 50d1301f55ffaa00 as the host build does, listed /card/data/Data through Boost.Filesystem (7 files, 273,733,593 bytes, the host copy's total), parsed options, did date arithmetic, and ran oneTBB's parallel_for, parallel_reduce, task_group, task_arena, global_control and its concurrent vector, hash map, unordered set and queue with max_concurrency 1 in 25.4 ms."
  consequence: "The engine's libraries are ready, built by tools/build_vcmi_deps.sh into build/deps/prefix, and VCMI must be compiled with the same flags (tools/cmake/ae350-threads.cmake, or rt.mk with RT_THREADS) so that it agrees with them on platform and atomics. Setting the lock-free macros to 2 is true only because the A25 is one hart and atomic.c masks interrupts; it changes no generated code, and rt.mk still rejects AMO, LR and SC. VCMI needs its own conversion of the game's Windows code-page text, since Boost.Locale is not built, and its own event loop, since Boost.Asio needs sockets. oneTBB runs every algorithm on the calling thread and starts no worker, so it adds no concurrency and no spinning thread. SDL2 and its add-ons built by the xPack toolchain link into a threaded program unchanged."
  sources:
    - "TinyVCMI tools/build_vcmi_deps.sh, tools/cmake/ae350-threads.cmake, firmware/deps/onetbb-2022.3.0-ae350.patch, firmware/rt/posix.c, firmware/rt/pthread.c (semaphores), firmware/rt/include (dlfcn.h, semaphore.h, sys/stat.h, sys/statvfs.h, sys/utime.h, tinyvcmi_target.h, tinyvcmi_boost_platform.hpp), firmware/apps/deps_test"
    - "Boost 1.90.0: libs/config/include/boost/config/detail/select_platform_config.hpp, libs/atomic/src/lock_pool.cpp and include/boost/atomic/detail/platform.hpp, libs/filesystem/CMakeLists.txt (check_cxx_source_compiles), libs/locale/CMakeLists.txt, libs/container/src/dlmalloc_2_8_6.c; oneTBB 2022.3.0: include/oneapi/tbb/detail/_export.h and _config.h, src/tbb/rml_tbb.cpp, src/tbb/allocator.cpp, src/tbb/semaphore.h, CMakeLists.txt"
    - "MiSTer-VCMI scripts/env.sh and scripts/build-deps.sh; build/board/deps_test-2.log, sdl_test-threads.log, thread_test-deps.log and card_test-deps.log, not committed; core-log entry 50"
  verification: "Built on the host on 2026-11-28 (core-log entry 50), every library from scratch by the script in 13.5 s; deps_test, built with RT_THREADS, run on the board under TinyTang c46548b in 2-wire mode to TinyVCMI DEPS OK, 0 wrong, after a run whose two failures were the test's own (a guessed DXT1 bound, replaced by the host's exact block, and one error_code shared by the iterator and the calls inside the loop). The libraries' own test suites were not run, and only the parts deps_test touches are exercised."

- record_id: TOOL-078
  topic_id: TOOL
  title: "VCMI 1.7.5 builds, links and reaches its main menu on the AE350"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "VCMI 1.7.5 at 6901839, with its client, in-process server, EmptyAI, StupidAI, BattleAI, Nullkiller and Nullkiller2, built static with MiSTer-VCMI's option set by tools/build_vcmi.sh and linked with firmware/rt into firmware/apps/vcmi, is an 881 MB ELF whose loadable image is 17.6 MB of text and 0.3 MB of data ending at 0x41184c10, with no AMO, LR or SC. What it took: GCC gives every newlib target int32_t and uint32_t as long, where glibc's ILP32 targets use int, and VCMI static_asserts its identifiers' underlying type is int32_t and binds int32_t to int references, which failed 599 of its sources until the threaded toolchain's newlib-stdint.h set STDINT_LONG32 to 0 (newlib's C library, built with long, links unchanged, the two being the same size and calling convention on rv32); Boost.Locale was replaced by a table converter for CP1250 to CP1254 and CP1257 that equals Python's codecs on every byte; Boost.Asio's sockets by an event loop of handlers and timers under a mutex and condition variable; Global.h needed a platform, VCMIDirs a directory class (reading /card/data, writing /ram), the client its server in-process and SDL_Init video alone; the runtime needed mkdir, rmdir, unlink, rename, ftruncate, truncate, fsync, getcwd, readlink, flockfile and _times, and a writable in-memory tree; SDL needed its dummy joystick, haptic and sensor drivers compiled although those subsystems are disabled, and SDL_mixer its mp3utils.c for WAV ID3 tags; and Boost needed BOOST_HAS_GETTIMEOFDAY for microsec_clock. On the board, VCMI read its filesystem and config from the card, initialised its library in 626.8 s, its graphics and message handler in 56.8 s and all together in 726.9 s, and drew its main menu on HDMI; with the texture over the shown page, its per-frame SDL_RenderClear blanked the page between frames and the whole menu flickered, which MiSTer-VCMI's draw-into-texture patch removed, leaving the background steady. The five menu buttons still flicker: CMenuScreen::show calls showAll every frame (VCMI's own 'TODO: avoid excessive redraws'), repainting the background over the buttons and then the buttons, and with one page shown while it is drawn the raster catches the buttons between the two."
  consequence: "The engine runs to its menu with the board's current link and memory, so what remains is input, speed and persistence rather than porting. Drawing into the shown page is visible: any screen VCMI repaints in place every frame (the main menu, and likely the adventure map's objects over its terrain) flickers where the intermediate state differs, so the driver needs two pages and a flip, at the cost of a full-frame copy each frame since VCMI redraws only what changed, or VCMI must stop repainting unchanged areas. Its load time, 12 minutes, is the first cost to measure: the content handler alone takes over 10 minutes. Every C++ library linked into a threaded program must be built by this toolchain, since int32_t is int only there; the xPack toolchain's C libraries link with it unchanged, but C++ built by the xPack toolchain does not mangle the same. An ELF this large cannot be sent whole: tools/tang_ae350run.py sends it without debug sections (23 MB). What VCMI writes is lost at power-off."
  sources:
    - "TinyVCMI tools/build_vcmi.sh, firmware/vcmi/vcmi-1.7.5-ae350.patch, firmware/vcmi/tinyvcmi_text.h, firmware/vcmi/tinyvcmi_codepages.h, firmware/vcmi/tinyvcmi_network.cpp, tools/gen_codepages.py, firmware/apps/vcmi, firmware/rt/ramfs.c, firmware/rt/files.h, firmware/rt/syscalls.c, firmware/rt/posix.c, firmware/rt/pthread.c, tools/build_toolchain_threads.sh, tools/build_sdl2.sh, tools/build_sdl2_addons.sh, tools/tang_ae350run.py, tests/host/ramfs_test.c"
    - "VCMI 1.7.5: lib/constants/IdentifierBase.h, lib/texts/TextOperations.cpp, lib/texts/Languages.h, lib/network, lib/VCMIDirs.cpp, Global.h, client/renderSDL/ScreenHandler.cpp, clientapp/EntryPoint.cpp; GCC 15.2.0 gcc/config/newlib-stdint.h; MiSTer-VCMI patches/0003-software-renderer-draw-into-texture.patch"
    - "build/runs/vcmi-51-run2.log to vcmi-51-run5.log, not committed; core-log entry 51"
  verification: "Built on the host on 2026-11-28 (core-log entry 51); run on the board under TinyTang c46548b in 2-wire mode on seed 8 of build/ae350/e1, trained error 0, lanes 1111, 422 trials, d 1 b 2, and handed over with 50 or more memory-test passes clean. The user saw the main menu on HDMI flickering whole on run 4, and on run 5, with the draw-into-texture change, the background steady and only the five buttons flickering; ramfs passed 64 host checks under AddressSanitizer and UBSan, with seven planted faults each failing. Input, frame time, the AI and saving are not exercised."

- record_id: TOOL-079
  topic_id: TOOL
  title: "Where VCMI's time goes on the A25: the card while loading and in the AI's first turns, SDL blits while drawing"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "firmware/rt/profile.c samples a program's pc and ra at 1 kHz from the PLMT's timer interrupt (AE350-005), aggregates them on the board and writes them to the UART in windows with the card layer's per-operation counts and the SDL driver's frame count; tools/profile_report.py names functions from the ELF and archives from the link map. Checked on firmware/apps/profile_test, a 70/30 split of two loops measured 69.3/30.7 with every sample delivered. On VCMI 1.7.5: of the first 843 s of a soft-float run, loading and a minute of the main menu, 86.4% of samples were waiting on the card, 11.3% SDL drawing, under 1% VCMI's code, 0.01% soft-float; startup read about 106 MB in 64 KiB READs at about 300 ms each (about 170 KB/s), and a STAT took 14 to 18 ms. In the menu 98.8% was SDL's colour-key blits (BlitNtoNKey 91%), the menu repainting itself whole each frame. With the FPU build spectating AI players on Arrogance, the map took about 40 MB more; the AI's first turns were 95% card wait as sprites were read from H3sprite.lod, about 120 MB, while Nullkiller2, FuzzyLite and BattleAI took under 0.2%, and Nullkiller2 logged its first-turn analysis at 4,492 ms; the battle screen then ran at 16.0 fps (about 487 frames each 30.4 s), 75% SDL blitting and 57% Blit1to4, VCMI's 8-bit images converted to 32 bits on each blit. The tinyvcmi driver's present had not waited for vertical blank, so with VCMI's default vsync setting its main loop never slept and presented about 4,200 frames a second, and, the threads being cooperative, the server thread never built the game; the present now waits for the next vertical blank, yielding, and gives up after 50 ms (no wait gave up in these runs)."
  consequence: "The A25 runs the game's logic within MiSTer-VCMI's figures, and its first-order costs are card I/O and drawing, not the CPU's arithmetic: a larger card cache (4 MiB now, with 950 MB free), reading less and the link at 5 Mbaud address the first, fewer and cheaper blits the second. The adventure map's frame rate in motion is unmeasured: the spectated game's first battle ended on a result window waiting for a click, so a spectating run needs --spectate-skip-battle-result."
  sources:
    - "TinyVCMI firmware/rt/profile.c, firmware/rt/profile_entry.S, firmware/rt/include/tv_profile.h, firmware/rt/card.c (per-operation stats), firmware/sdl/SDL_tinyvcmivideo.c (frame count, vsync), tools/profile_report.py, firmware/apps/profile_test, firmware/apps/vcmi (PROFILE_HZ, VCMI_ARGS)"
    - "VCMI 1.7.5 client/gui/FramerateManager.cpp (sleeps only with vsync off), client/mainmenu/CMainMenu.cpp (CMenuScreen::show repaints whole); MiSTer-VCMI README and docs/release-notes/0.1.0.md (30 fps menus, 55 to 59 fps map, 4 to 8 s AI turns at 800x600)"
    - "build/runs/vcmi-52-soft.log, vcmi-52-fpu-map2.log and vcmi-52-fpu-map4.log with their ELFs and maps, not committed; core-log entry 52"
  verification: "Measured on the board on 2026-11-28 (core-log entry 52) under TinyTang c46548b in 2-wire mode, seed 8 of build/ae350/e1, in three runs: soft-float to the menu, FPU on Arrogance before the vsync fix (stuck on the loading screen, which the profile explained), and FPU on Arrogance after it (game started, four Nullkiller2 players, a battle). Frame rates come from the driver's count over 30 s windows. Not measured: the adventure map in motion, later turns, input, sound."

- record_id: TOOL-080
  topic_id: TOOL
  title: "A card cache keyed by path took VCMI's start from 734 s to 153 s, and left drawing as the AI's turns' cost"
  status: VERIFIED
  verified_date: 2026-11-28
  statement: "card.c's old cache held 64 blocks of 64 KiB keyed by each open and asked the card for a STAT at every open. VCMI opened data/Data/H3sprite.lod 2,952 times in its start and first map turns (4,179 by day 2) and H3bitmap.lod 109, so its blocks were read again at every open: TOOL-079's runs fetched 253 MB in 4,527 READs and made 5,294 STATs. Keyed by path, with STAT answers kept and up to 384 MiB of blocks, the same start and map fetched 28 MB (H3sprite.lod 13.6 MB in 208 block misses against 9,104 hits, H3bitmap.lod 7.5 MB, the three Noto fonts 2.1 MB, every translation of VCMI's own mod about 2 MB though only English is used) in 916 READs and 892 STATs, 5,767 STATs answered from kept answers. VCMI initialised in 152.6 to 155.5 s against 726.9 to 734.2 s, its library in 103 s against 629 s, its graphics in 13.7 s against 56.8 s, and Nullkiller2's first analysis took 258 to 267 ms against 4,492 ms. A READ still costs about 280 ms whatever its length, so the link's per-request cost, not its bandwidth, is what remains of loading. With battles skipped, four Nullkiller2 players played day 1 and began day 2 in about a minute a turn; in those turns the card was 5.8% of samples, the AI 2.6% (BattleAI 2.2%, Nullkiller2 0.4%), and the rest the client drawing the heroes' moves at about 2 fps: memcpy from SDL_BlitCopy 22.8% (the map view's cache copied to the screen), Blit1to4Key 7.4%, blit8bppAlphaTo24bpp 4.8%, the bonus system, and sprites decoded again from the archive through zlib. The tinyvcmi driver's present must yield once every frame: with a frame longer than one vertical blank its wait found the blank gone, never yielded, and starved the server and AI threads again."
  consequence: "Loading is solved enough to work: about 2.5 minutes to a running game, which the link at 5 Mbaud and fewer requests would shorten further. The AI's turns, a minute each against MiSTer-VCMI's 4 to 8 s, are bound by drawing, so the next cost to attack is the map view's rendering (MiSTer-VCMI's patches 0004 and 0005 address the same path), the 8-bit blits and the double buffering entry 51 left. VCMI's spectator mode has bugs a player-less interface meets: getPlayerState for the spectator is null (guarded in the quest-log shortcut), a battle's attacking hero can be null while the map is drawn (guarded), and the battle window closes and reopens at every creature's turn and once drew a stack queue whose battle had been freed (not fixed; runs use --spectate-skip-battle)."
  sources:
    - "TinyVCMI firmware/rt/card.c, firmware/rt/include/tv_card.h, firmware/rt/profile.c, firmware/sdl/SDL_tinyvcmivideo.c, firmware/vcmi/vcmi-1.7.5-ae350.patch (MapRendererContext.cpp, AdventureMapShortcuts.cpp), tools/profile_report.py"
    - "build/runs/vcmi-53-cache.log, vcmi-53-cache2.log, vcmi-53-cache3.log, vcmi-53-skip.log and vcmi-53-skip2.log with their ELFs and maps, card_test-53a.log and card_test-evict-53a.log, not committed; core-log entry 53"
  verification: "Measured on the board on 2026-11-28 (core-log entry 53) under TinyTang c46548b in 2-wire mode on seed 8 of build/ae350/e1, five VCMI runs on Arrogance with the new cache, the first three ending in a stalled battle and two spectator crashes that the patch now guards, the last playing day 1 through into day 2 without a fault. The user watched a battle and judged its frame rate good, and reported the battle window reopening at every creature's turn. Turn times are read from 30-second profile windows, so each is known to about 30 s."

- record_id: TOOL-031
  topic_id: TOOL
  title: "LiteDRAM's control layer builds in the open flow without its PHY"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "Instantiated against a stub PHY that provides only a PhySettings object and a DFI interface, LiteDRAM's control layer -- DFI injector, controller, crossbar, bank machines and refresher -- generates as one Verilog module, synthesises for GW5AST-138C with the open-flow cell library and places and routes with nextpnr-himbaechel at 1,958 LUT4, 883 DFF and 308 ALU cells. None of TOOL-025's three gaps reappears: no generated clock, no differential IO_LOC pair and no OSER8.FCLK sink exists in the control layer, so all three belong to the upstream PHY and its constraints. Generated at this board's geometry the core has 8 banks, 15 row bits, 10 column bits and a DFI of 64 bits over 4 phases, because LiteDRAM's own GW5 PHY sets dfi_databits to (8 // nphases) * databits; four phases then carry the 256 bits of one BL8 burst, which is what the hand-written PHY captures per PCLK."
  consequence: "Porting the control layer is a flow-viable path and does not require the three constraint gaps to be closed first, which makes it a candidate for the controller in place of a hand-written one. The cost moves to the PHY boundary: the hand-written PHY writes a single eight-bit pattern broadcast to all 32 DQ pins, has no write-mask path, and its read calibration locks rotations of a known pattern rather than arbitrary data. A controller therefore needs a per-pin write burst, a DM mask, and a start-up calibration whose frozen result is applied statically to later traffic."
  sources:
    - "TinyVCMI tools/litedram_ctrl_spike.sh and tools/litedram_ctrl_gen.py"
    - "TinyVCMI fpga/ddr3_ctrl/{dfi_adapter,ddr3_phy,ddr3_init,ddr3_sync,ddr3_wdata,ddr3_derot,ddr3_cmdmux}.v with their testbenches"
    - "Tang-PSX third_party/litedram, litex, migen and litex-boards"
    - "TinyVCMI docs/ddr3-open-flow.md: The controller path"
  verification: "The spike generated the core against a stub, synthesised it and placed it with nextpnr-himbaechel for GW5AST-LV138PG484AC1/I0. The generator then emitted the core at board geometry with the DFI at its ports and synthesised it clean. Each hand-written piece has a passing unit simulation: dfi_adapter (commands on any phase, burst slicing, write data, underflow), ddr3_init (power-up order), ddr3_sync (start-up order), ddr3_wdata (all 256 burst bits by one-hot walk), ddr3_derot (every rotation 0 to 7), ddr3_cmdmux (arbitration and op encoding). The extracted PHY synthesises standalone and again with its write path repointed. No image was written and no hardware was accessed."

- record_id: TOOL-032
  topic_id: TOOL
  title: "The controller did not route because its build placed the PHY clocking with unmatched constraints"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "Assembling the controller top level -- the extracted PHY, the start-up and JEDEC sequencers, the three-tier command mux, the boot trainer, rd_align, the rotation latch, the derotator, the write fan-out, the DFI adapter and LiteDRAM's control layer -- synthesises for GW5AST-138C without warnings, but nextpnr did not route it: `Net ddr.sys4x_clk has no route to the FCLK of phy.ck_ser (sink wire X0Y30/FCLKA)`, deterministically at every seed. tools/build_ddr3_ctrl.sh reuses fpga/ddr3_write/top.cst and open.sdc, whose INS_LOC lines name the cells ddr_pll, dll and fdiv and whose clocks name the nets mclk and pclk, while the controller's flattened netlist calls them phy.ddr_pll, phy.dll and phy.fdiv. nextpnr reported `Cell ddr_pll not found`, `Cell dll not found` and `Cell fdiv not found` only as Info lines and `get_nets argument 'mclk' matched no objects` and the same for pclk as warnings, so the PLL was placed at X1Y81 instead of PLL_L[0] at X1Y27, and from there every bank-7 serializer FCLK sink and the DDRDLL's DDRDLL_CLKIN failed dedicated routing from X1Y81/MPLLCLKOUT0. The database does have the bank-7 pip: the hardware-proven write image routes mclk into X0Y30/FCLKA through X0Y30/FCLKA/HCLK00 with the PLL at X1Y27, using global resources only. The fork experiments of the same cycle were still informative as negative results: adding lane membership for every IO tile with FCLK pips makes nextpnr segfault, narrowing it to the bank-7 rows leaves the bba byte-identical because those rows are absent from hclk_pips, and both changes were reverted, the fork regenerating unchanged at 95,407,417 bytes."
  consequence: "No nextpnr fork change is needed for bank-7 FCLK; the controller needs its own constraint files naming the flattened cells and nets, and its build must fail on any INS_LOC cell that is not found as it already fails on an unmatched clock constraint. Whether the controller then routes and meets timing is untested. Every timing figure from the failed builds is meaningless, because PCLK was unconstrained."
  sources:
    - "TinyVCMI fpga/ddr3_ctrl/top.v, tools/build_ddr3_ctrl.sh lines 18 and 19, fpga/ddr3_write/top.cst"
    - "TinyVCMI build/ddr3_ctrl/seed1/nextpnr.log and build/ddr3_ctrl/top.json (cells phy.ddr_pll, phy.dll, phy.fdiv)"
    - "TinyVCMI build/ddr3_write/open/wr-routed.json (net mclk, pip X0Y30/FCLKA/HCLK00; ddr_pll at X1Y27/PLL, fdiv at X0Y81/CLKDIV_0, dll at X1Y108/DDRDLL_BL)"
    - "aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/gowin_arch_gen.py extend_dq_lane_fclk and hclk_pips"
  verification: "Eight seeds, run eight at a time, all failed on the same named arc; the warning census of one seed was 586 repetitions of `Failed to route net 'adapter.pclk' ... using dedicated routing`, one `mclk feeds a DQS FCLK but is carried on 2 HCLK lanes` warning, and one `get_nets argument 'pclk' matched no objects`, after which tools/build_ddr3_ctrl.sh was made to fail on an unmatched clock constraint. The broad generator change and the narrow one were both reverted, and the fork's check_dqs_site.py passes six of six against the reverted tree. No image was packed and no hardware was accessed. Revised 2026-10-24: the first version of this record concluded that bank 7 had no modelled FCLK pips; reading the same build's log found the three unmatched INS_LOC cells and the PLL at X1Y81, and the routed write image showed the bank-7 pip in use, so the statement and consequence were rewritten. The constraint fix has not been built."

- record_id: TOOL-033
  topic_id: TOOL
  title: "The proven controller gates and clocks each lane's reads separately and trains them on RBURST"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "In the hardware-proven vendor DDR3 controller's post-route netlist each of the four DQS blocks has its own READ[3:0] (u_ddr_phy_top/read [4n+3:4n]), its own RCLKSEL[2:0] (rclk_sel [3n+2:3n]) and its own HOLD, while RLOADN, the inverse of ddr_sync's pause, is shared. A lane's READ is a registered mux over the read-command pipeline -- cmd_rd_q from the command lane, then read_line1, read_line2, read_line3 and later taps -- selected by that lane's 4-bit read_calibration_logic_gen[n].read_i. Simulated with Gowin's primitive models, read_i 0 to 12 open a window of four memory clocks per READ that slides one memory clock per step across PCLK boundaries, 1111 at 0, then 1110 followed by 0001 at 1, 1100 and 0011 at 2, 1000 and 0111 at 3, 1111 one PCLK later at 4, and so on to 12, with 13 to 15 opening nothing, and read_adj does not change the window. Each lane's calibration block holds read_i, read_adj, cal_cnt, ides_calib_cnt and read_cal_done, and it takes RBURST as a level: rburst_t is the AND of RBURST sampled at a PCLK rising edge and at two consecutive falling edges. Read data is not taken from the deserializers on every cycle: each lane registers its IDES8_MEM outputs (iserdes_dq_Z, CE tied high) and its DQS RVALID (rvalid_Z) once on PCLK, and its fabric read FIFO fifo_ctrl_gen[n] advances its write pointer only from rvalid_Z, so a word enters the FIFO only on a cycle whose RVALID was high; the controller's read-data valid, phy_rdbk_data_valid[n], is that FIFO not being empty after initialization."
  consequence: "The window shape and the bit order are the same as fpga/ddr3_write's (delay, k) gate, so the gate's form is not what separates the two designs. What does is that the proven controller trains the gate position and RCLKSEL per lane against an RBURST level, while fpga/ddr3_write and the extracted fpga/ddr3_ctrl PHY drive one READ and one RCLKSEL into all four lanes and have never read RBURST as a level during isolated reads. A read path that is to serve single READs should give each lane its own READ and RCLKSEL and observe RBURST the way the vendor samples it, and it must take a lane's word only where that lane's registered RVALID is high, as the vendor's FIFO does; fpga/ddr3_write ignores RVALID and reads the deserializers on every cycle, which a stream of one pattern cannot distinguish. The vendor's training order and acceptance rule are not yet decoded."
  sources:
    - "Tang-PSX build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo: DQS instances u_ddr_phy_wds/data_lane_gen[0..3]..u_dqs, u_ddr_init/read_calibration_logic_gen[0..3], u_ddr_phy_wds/u_ddr_phy_cmd_lane/read_d_*"
    - "TinyVCMI tools/vendor_read_gate_trace.py"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v"
  verification: "tools/vendor_read_gate_trace.py cuts lane 0's READ cone back to the read pipeline taps, read_i and read_adj, 19 cells with no undriven input, and simulates it with iverilog against Gowin's models for both read_adj values and all sixteen read_i. The per-lane READ, RCLKSEL and HOLD buses and the shared RLOADN were read from the four DQS instances' port lists, and the RBURST sampling from the cone of rburst_t, a LUT3 with INIT 8'h80 over rburst_pos on clk_out and rburst_neg and rburst_neg_r on its inverse. No hardware was accessed for this record. Revised 2026-10-24: the cone of phy_rdbk_data_valid[0] leads to fifo_ctrl_gen[0].fifo_ctrl/if_Empty_reg, whose block's only data-side inputs are rvalid_Z[0] (DFFCE on clk_out from the lane's DQS rvalid_wire), if_fifo_rd_flg[0] and the reset, and the lane's iserdes_dq flops are DFFCE on clk_out with CE tied to VCC."

- record_id: TOOL-034
  topic_id: TOOL
  title: "Isolated READs: each lane holds its own READ's burst in at most about half of READs, at any per-lane gate and RCLKSEL"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "fpga/ddr3_write with a per-lane READ gate delay, gate offset and RCLKSEL and rd_check's lag classifier -- which READ's pattern each lane holds at the check offset, its own, one of the three before it, or none, counted only for READs whose four recent patterns are distinct -- was run on closed-page single READs. At an access period of 8 PCLK and the old shared setting (delay 1, gate 2, RCLKSEL 0) the lanes differed sharply: lane 3 held a recent READ's burst in 87 to 97% of READs at most offsets, its answer stepping by exactly one READ every 8 offsets and split about evenly between two adjacent READs, lane 2 in about half, lane 0 in pockets of up to 28% and lane 1 in none at most offsets. At an access period of 40 PCLK, after a reload that changed which lane behaved best, the best lane held its own READ's pattern in 51.2 to 51.5% of READs from offset 14 onwards at two offsets out of every three and in 2.7% at the third, a period of three PCLK locked to the READ, where a captured burst that persisted until the next one would give near 100%. Over all 256 settings of delay 0 to 7, gate 0 to 3 and RCLKSEL 0 to 7, set alike on every lane and read per lane at offsets 12, 16, 20, 24 and 28, each lane's best own-READ share was 51.6, 51.4, 51.5 and 44.6%, reached at different settings per lane and never exceeded; the Gowin build of the same source reached 51.2, 51.2, 51.1 and 50.0% over 48 of those settings with the same three-PCLK pattern. RBURST sampled as the vendor samples it was high for 76.1% of random-mode PCLK at period 8 and 95.2% at period 40 on every lane alike in the open build, about two PCLK low per READ, and 0% in the Gowin build at the same setting."
  consequence: "Per-lane gating and RCLKSEL move where a lane's best share appears but do not lift it, so they are not the missing piece on their own. The deserializer output after an isolated burst is not a held word: it is valid only on some PCLK, in a pattern locked to the READ, which is exactly what the proven controller's RVALID-written read FIFO of TOOL-033 selects and what fpga/ddr3_write never does. The next read path takes a lane's word only on cycles where its registered RVALID is high and checks isolated READs again, before any per-lane training is designed. In the open build RBURST as a level follows the READ gate rather than the data and is no training signal yet; the open/vendor difference in it is unexplained."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_check.v (lag classifier, lag_eval, lag_cnt), fpga/ddr3_write/wr_core.v (commands 0x2C to 0x2F, rb_lvl, status4), fpga/ddr3_write/tb_check.v cases 8 and 9, fpga/ddr3_write/tb_wr.v"
    - "TinyVCMI tools/ddr3_write_probe.py lag and tools/ddr3_lag_sweep.py"
    - "TinyVCMI docs/ddr3-open-flow.md: Which READ each lane returns"
  verification: "The open image, .bin SHA-256 2360774bc9c45a40f0ef7db3148edd0f6603df33d822c5803bc7dbf15cc73b45, closing PCLK at 126.98 MHz and equal on all 306 DDR3 tables to its Gowin build, and that build, .bin SHA-256 a6822db8e33357a9abcdf1ad450643e7872871219106c7b083d7351cd4dd8bcf, closing PCLK at 109.973 MHz with no negative slack, were loaded on the Tang Console 138K on 2026-10-24, answered core 0x56 and were calibrated, with every lane within one cycle of all eligible cycles, and the sixteen rows prewritten. Mid-session the FPGA was found answering core 0, configuration lost for a reason not determined, and the open image was reloaded, recalibrated and rewritten before the period-40 runs. The unit bench's lag cases pass and a mutant with lags 1 and 2 swapped fails them; the image simulation compares 635 per-lane gates and confirms per-lane RCLKSEL and frame 0x2F. The desktop core was restored and answered 0x54."

- record_id: TOOL-035
  topic_id: TOOL
  title: "RVALID-held capture returns isolated READs whole on a lane, but which settings do so changes from one FPGA load to the next"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "fpga/ddr3_write's rd_check now registers each lane's deserializer word and RVALID before any selection and, with command 0x29 set, checks a word held from that lane's last RVALID-high cycle, as the proven controller's read FIFO takes it (TOOL-033); frame 0x2F reports each lane's share of PCLK with RVALID high. The input register makes the checker's PIPE 4, so every offset is one higher than the same arrival recorded before this record. On the open image, closed-page single READs every 40 PCLK at delay 1, gate 2, RCLKSEL 0 gave lanes 1 and 2 at most 51.5% own-READ without the hold and 100.0% with it at offsets 20 and 26, 98% at 14, none classified as none, while lane 0, whose RVALID was high in 2.4% of cycles against 67.4% on the others, reached 18.8% and lane 3 57%. Over all 256 per-lane delay, gate and RCLKSEL settings with the hold, at offsets 18 to 23, lane 0 reached 100.0% at six settings, among them RCLKSEL 3 delay 1 gate 3, lane 1 at three, among them RCLKSEL 3 delay 1 gate 1, lane 2 at two, among them RCLKSEL 3 delay 1 gate 0, and lane 3 at most 60.4%; every full score came with that lane's RVALID high in two of every three cycles, and the full score falls at one offset in three. Applying those settings together, lane 1 held 100.0% at offsets 17, 20, 23, 26 and 29, lane 2 only at 17 and 29, and lane 0 23%, and lane 2's RVALID share changed between random-mode entries at identical settings, 2.4%, 67.4% and 100%. The Gowin build of the same source with the hold, at the old shared setting, reached at most 17% with RVALID high in 59.4% of cycles on every lane."
  consequence: "Taking a lane's word only where RVALID is high is the missing mechanism: it turns a lane that never exceeded half of isolated READs into one that returns every READ's own burst. What remains is that the RVALID pattern a lane settles into is fixed at the start of a read session and differs from one session to the next, so a per-lane setting found in one session does not hold in the next; the DQS read FIFO's pointer relationship needs to be put into a known state at each session, which the proven controller's init_rmove and rpoint/wpoint logic is the reference for, before per-lane training can produce a stable result. Settings found on one build do not carry to the other."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_check.v (dq_in, rv_in, dq_held, rv_enable, PIPE 4), fpga/ddr3_write/wr_core.v (command 0x29, rv_cnt, status4), fpga/ddr3_write/tb_check.v case 10"
    - "TinyVCMI tools/ddr3_write_probe.py lag --rvalid and tools/ddr3_lag_sweep.py --rvalid"
    - "TinyVCMI docs/ddr3-open-flow.md: Taking a word only when RVALID says so"
  verification: "The open image, .bin SHA-256 bb809c5b80dc83b3d26c15776e679431c6974c76cad2233baa6cfae7d93e5605, closing PCLK at 110.93 MHz, and its Gowin build, .bin SHA-256 d55b007fb30b598e5fc1400f3f3f2c1627a1600954c5c2b6ef8c5b5febc3c750, closing PCLK at 104.469 MHz with no negative slack, equal on all 306 DDR3 tables, were loaded on the Tang Console 138K on 2026-10-24 and calibrated, every lane within one cycle of all eligible cycles. The first calibration attempt of the open image stopped with no reply to command 0x0f and the FPGA was then found unconfigured; after a reload it held configuration idle for 30 s of status polls and calibrated cleanly. TinyTang's own fpga query gets no answer while the probe holds the fpgapipe link, so it was not used mid-session. The checker bench's case 10 holds a burst valid for one PCLK with RVALID marking it in 300 of 300 READs and fails all 300 without the hold. The desktop core was restored and answered 0x54. Revised 2026-10-24: tools/ddr3_boot_repeat.sh repeated the check over three Tang reboots and four completed loads of the same image. Within each load five random-mode re-entries at one offset gave identical per-lane results, but which lanes reached 100% changed from load to load at identical settings, including between two loads in one boot: at the old shared setting none, lanes 0 and 1, and lane 2; at one per-lane combination lanes 0 and 2, lane 1, and none. The right setting is therefore fixed per FPGA load and PHY start-up, not per read session or Tang boot, and the earlier reading of a per-session change is superseded. In two of the three boots the first load after the reboot stopped answering mid-calibration, no reply to command 0x07 then no core, and a reload recovered; the cause is not determined."

- record_id: TOOL-036
  topic_id: TOOL
  title: "The proven controller's read calibration: one RVALID cycle and one RBURST pulse per READ, found by sweeping RCLKSEL and then the gate per lane"
  status: VERIFIED
  verified_date: 2026-10-24
  statement: "Simulated with Gowin's primitive models, the hardware-proven vendor controller's u_ddr_init block, 1,518 cells cut from Tang-PSX's post-route netlist, runs read calibration after write leveling as follows. A calibration step issues four BL8 READs five PCLK apart, and a batch is 30 steps, read_cmd_cnt ending at 30. During a batch each lane counts, after filtering the first burst, PCLK cycles with its registered RVALID high (rvalid_cnt) and falling edges of its RBURST level, high at a PCLK rising edge and two consecutive falling edges (rburst_cnt), and the lane passes only when both equal 116, which is 29 steps of four READs: exactly one RVALID-high cycle and one RBURST pulse of at least about one and a half PCLK per READ. A model answering every READ with RVALID for one PCLK and RBURST for one PCLK never passes; with RBURST held two PCLK it passes. The block sweeps lane 0's RCLKSEL upward from 0 at read_i 0 and stops at the second passing setting in a row: with every setting passing it finished at RCLKSEL 1, with only 3 to 5 passing at 4, and with only 6 and 7 at 7. With no setting passing it repeated the RCLKSEL sweep about eight times at each gate position before stepping read_i, eight sweeps at read_i 0 and nine at each of 1 to 4. The FIFO pointers are not reset by the fabric: RPOINT and WPOINT go straight to the deserializers, and RMOVE only steps the read delay (init_rmove from the DLL code, eye_calib around the eye)."
  consequence: "The proven controller does not make a read session stable by re-aligning the FIFO; it searches gate position and RCLKSEL per lane until RVALID behaves as exactly one valid cycle per READ and RBURST as one pulse per READ, and only then uses the RVALID-qualified words of TOOL-033. That is the condition fpga/ddr3_write has never selected for: its 100% settings of TOOL-035 had RVALID high two cycles in three, a state the vendor would reject, while the one-in-forty RVALID share seen on some lanes at an access period of 40 is the vendor's accepted state. The next read path counts RVALID cycles and RBURST pulses per READ per lane and trains gate and RCLKSEL to one of each, then checks whether that state holds across read sessions."
  sources:
    - "Tang-PSX build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo: u_ddr_init (read_cal_state, read_cmd_cnt, rvalid_cnt, rburst_cnt, rvalid_cnt_check, rburst_cnt_check, filter_first_burst, read_calibration_logic_gen[n]), u_init_rmove_mod, u_eye_calib_rmove_mod"
    - "TinyVCMI tools/vendor_read_cal_trace.py and tools/vendor_read_cal/tb_read_cal.v"
    - "Gowin EDA 1.9.11.03 IDE/simlib/gw5a/prim_sim.v"
  verification: "The acceptance constants were read from the LUT INITs, rvalid_cnt_check[0] true only at rvalid_cnt 116 and rburst_cnt_check[0] only at rburst_cnt 116, the batch end from read_cal_next_state at read_cmd_cnt 30, and the counting conditions from their cones: rvalid_cnt counts rvalid_Z with filter_first_burst set during calibration, rburst_cnt counts rburst_t low after rburst_t_r high. tools/vendor_read_cal_trace.py reproduces the four windowed runs and the never-passing run, which stops at the bench's 8 ms limit at read_i 5; in each run the block's commands were decoded from phy_cs_n, phy_ras_n, phy_cas_n and phy_we_n of its last command slot. The other modules the block waits on were modelled as answering done 200 PCLK after their start, so their own timing is not part of this record. No hardware was accessed."

- record_id: TOOL-037
  topic_id: TOOL
  title: "The vendor's read-calibration state is reachable on two lanes per load, but in it the RVALID word often carries another READ's burst"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "fpga/ddr3_write now counts, in random mode since the arm, the READs issued and per lane the PCLK with RVALID high and the RBURST pulses sampled and counted as the proven controller does, returned in frame 0x31, and tools/ddr3_write_probe.py train applies the vendor's search of TOOL-036: gate positions 0 to 31 from earliest, RCLKSEL 0 to 7 on every unlocked lane, a lane passing when both counts equal the READs within two, locked at the second pass in a row. On the open image about 81,000 isolated READs per setting at period 40 gave passing lanes exactly 1.00 RVALID cycle and 1.00 RBURST pulse per READ, so the vendor's accepted state exists on this board; lanes 2 and 3 locked at delay 1, offset 1, RCLKSEL 4 and kept passing at every later setting, while lanes 0 and 1 never passed in 256 settings, often with RBURST at 1.00 per READ and RVALID at 14 to 42 cycles per READ. The counts moved in jumps between a few fixed values at particular setting changes and then held, not following the setting. The Gowin control, rebuilt with place option 3 and route option 1, locked lanes 0 and 1 and never lanes 2 and 3. In the accepted state the lanes did not return their own data: with RVALID-held capture the open image's lanes 2 and 3 held their own READ's pattern in 18.8% and 11.5% of READs and the Gowin control's lanes 0 and 1 in 31.2%, every share a whole number of sixteenths, while a lane left in the two-in-three RVALID state held 100% at its offsets. Moving lanes 2 and 3's read delay over plus and minus 40 steps changed nothing, re-aligning per-bit framing on a stream changed nothing, and the failing words were consistent across all eight pins of a lane at one rotation but were clean bursts of another row's pattern."
  consequence: "Exactly one RVALID cycle and one RBURST pulse per READ is necessary for the vendor but not sufficient here: in that state the word under the RVALID cycle is often another READ's burst. It is not a fixed number of READs back: TOOL-038 deepened the lag classifier to eight READs and found lags 1 to 8 flat at chance level, with which READs succeed set by the READ sequence alike on every trained lane."
  sources:
    - "TinyVCMI fpga/ddr3_write/wr_core.v (rb_fall, tr_reads, status5, command 0x31) and fpga/ddr3_write/tb_wr.v"
    - "TinyVCMI tools/ddr3_write_probe.py train"
    - "TinyVCMI tools/ddr3_write.py --vendor --place-option 3 --route-option 1"
    - "TinyVCMI docs/ddr3-open-flow.md: Eight READs back: no fixed offset (the revision)"
  verification: "The open image, .bin SHA-256 49fc517b642db04d4d5a90da0392fe4b7adec57efba8212931e72b4d499a7e0c, closing PCLK at 113.38 MHz, and its Gowin build, .bin SHA-256 74bf2ed439c5b8d59ed88cdd03471e9a39f5d3507a16a1073ee2e7004cfe644e, closing PCLK at 105.429 MHz with no negative slack after Gowin's default options had missed at 90.883 MHz, equal on all 306 DDR3 tables, were each loaded on the Tang Console 138K on 2026-10-24, calibrated within one cycle of all eligible cycles on every lane and trained. The read-delay sweep moved lanes 2 and 3 together with RMOVE in single steps and returned them to their starting point. The image bench checks that the training counters follow the random READs and that frame 0x31 carries them. The desktop core was restored and answered 0x54. Revised 2026-10-25: the consequence read the failing words as an in-order capture offset by some number of READs; the eight-READ lag classifier of TOOL-038 found no fixed offset on any trained lane, so the consequence was rewritten."

- record_id: TOOL-038
  topic_id: TOOL
  title: "In the vendor's accepted read state there is no fixed READ offset; which READs succeed follows the READ sequence, identically on every trained lane"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "fpga/ddr3_write's lag classifier now names, per lane at the check offset, the READ's own pattern, those of the eight READs before it, or none, counting only READs whose nine patterns are distinct, about 6% of random READs; frame 0x2F carries the 40 counters in 206 bytes. Trained with tools/ddr3_write_probe.py train and checked at offsets 14 to 25 with about 21,600 classified READs per offset at period 40 and RVALID-held capture, three loads of the open image and two of the Gowin control gave: open load 1, lane 3 in the vendor's state at delay 0, offset 3, RCLKSEL 4, holding its own READ's pattern in 13.6% of READs, 2.5 to 3.1% at each lag 1 to 8 and none in 65%; open loads 2 and 3, no lane in the vendor's state over 256 settings; control load 1, lanes 0 and 2 at RCLKSEL 4 with gate positions 6 and 4, and control load 2, lanes 0, 1 and 3 at gate positions 6, 4 and 6, every one of those five trained lanes at 31.0% own, 2.4 to 2.8% at each lag 1 to 8 and 48.5% none, the same to 0.1% in all ten classes and at every offset. Random mode reseeds its address generator, XS_SEED in wr_core.v, on every entry, so every run issues the same READ sequence. Lanes left untrained at delay 1, offset 2, RCLKSEL 0, with RVALID high in 2.4 to 100% of cycles, held their own READ's pattern in 11 to 31% at their best offset and the READ one before in up to 23.6%."
  consequence: "The offset hypothesis of TOOL-037 is falsified for lags 1 to 8: the lags are flat at chance level, so an in-order read FIFO has no fixed per-lane offset to absorb. The per-READ property shared by every trained lane is the READ's pattern: TOOL-039 found every trained lane's word one memory-clock slot wrong, so a READ looks right only when its pattern's two affected beat pairs are equal. The open image reaches the vendor's state far less often than the control: on one lane in three loads against two or three lanes per load."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_check.v (LAGS, prev_mask, prev_ok, lag_cnt), fpga/ddr3_write/wr_core.v (status4, frame), fpga/ddr3_write/tb_check.v case 8, fpga/ddr3_write/tb_wr.v (frame 0x2F over the link)"
    - "TinyVCMI tools/ddr3_write_probe.py (LAGS, lag, lag_line, train) and tools/ddr3_boot_repeat.sh"
    - "TinyVCMI docs/ddr3-open-flow.md: Eight READs back: no fixed offset"
  verification: "The open image, .bin SHA-256 ba985ab51c873a9f9ab90f9147951fb84191fab259c68729f9669ee0ea0bc1d7, closing PCLK at 117.00 MHz, and its Gowin build, .bin SHA-256 1dbb6ae84b64a89900a43f2bae02b009331323cc1278ff443fb750da353ba20f, built with place option 3 and route option 1 and closing PCLK at 101.381 MHz with no negative slack, equal on all 306 DDR3 tables with lanes exact, were placed on the card as ddr3_lag8.bin and ddr3_lag8_vendor.bin and loaded on the Tang Console 138K on 2026-10-25 by tools/ddr3_boot_repeat.sh, three times and twice, in one Tang boot; every load calibrated all 32 bits within one cycle of all eligible cycles and none stalled. The checker bench classifies lanes at lags 0 to 3 and 4, 5, 7 and 8 exactly, a lane at lag 9 as none in 70 of 180 READs as chance predicts, and mutants with lags 1 and 2 or 7 and 8 swapped fail it; the image bench receives all 210 bytes of frame 0x2F over the simulated link equal to status4, and the probe's decoder reads that dump back to the bench's per-lane settings. The desktop core was restored after every load and answered 0x54. Revised 2026-10-25: the consequence named location, column, spacing or position as the deciding property; the READ log of TOOL-039 showed it is the READ's pattern under a one-slot slip, so the consequence was rewritten."

- record_id: TOOL-039
  topic_id: TOOL
  title: "A trained lane's word has one memory-clock slot wrong; two IDES8_MEM CALIB pulses at the trained setting make it whole"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "fpga/ddr3_write's rd_check now logs 1024 READs at the check offset after passing over log_skip x 1024, each with its location, burst, refresh phase and, per lane, the least rotation held, whether its pins agreed and its rotation (commands 0x32 to 0x34). In the vendor's read-calibration state of TOOL-036, one RVALID cycle and one RBURST pulse per READ, a trained lane's held word is fixed per location: 100% or 0% own, every word pin-consistent. One rule fits all sixteen locations: at the lane's framing rotation every held bit equals its own beat except one 2-beat pair, one memory clock, which is a copy of the next pair -- on the control's lane 1 in two loads at different settings, burst beats 2 and 3 replaced by beats 4 and 5, and on the open image's lane 3 beats 0 and 1 replaced by 2 and 3. The locations that read as own are exactly the patterns whose two affected pairs are equal, five of sixteen. In the proven controller's post-route netlist each lane's read_calibration_logic_gen[n].read_adj, registered as u_ddr_phy_wds/data_lane_gen[n].u_ddr_phy_data_lane/u_ddr_phy_data_io/ides_calib_d by ides_calib_d_s0, drives CALIB on all eight of the lane's iserdes_gen[0..7].u_ides8_mem; read_adj pulses once after every RCLKSEL sweep that left the lane unconfigured, a 4-bit ides_calib_cnt counts 0 to 8 and only at 8 lets read_i advance, and a lane's read_cal_done also requires its read-back data to equal a fixed pattern, 64'h55AA33CCACD6E3D9 per 64-bit lane slice, whose bit 8q + p is lane pin p at IDES8_MEM output Qq, so beats 0 to 7 read D9, E3, D6, AC, CC, 33, AA, 55. While start-up owns the PHY, u_ddr_phy_top's write-data mux forces 256'h55555555_AAAAAAAA_33333333_CCCCCCCC_ACACACAC_D6D6D6D6_E3E3E3E3_D9D9D9D9, and in the cut u_ddr_init simulation the calibration writes it as one BL8 burst to bank 0, row 0x1000, column 0 before each RCLKSEL trial, then reads it with 30 groups of four BL8 READs. On the board, CALIB pulses on a trained lane's eight DQ at its trained setting moved the slip and, after exactly two, gave the identity beat map with every READ its own burst and the vendor's state kept: control lane 2 in the sweep load, lane 1 in control load 1, lanes 1 and 2 in control load 2 and lanes 0 and 3 in open load 1, the sweep load's lane by its 256-READ log at 100.0% own and the lag check of the four --calib-fix loads then reading 100.0% own on every trained lane but open lane 3, at 80% own and 20% none at every offset. Training reached the vendor's state on no lane in open load 2. Sweeping a trained lane's gate by up to three memory clocks and RCLKSEL lost the vendor's state, which then did not return at the trained setting, and many points read whole bursts only in the many-RVALID state of TOOL-035."
  consequence: "Isolated READs return their own data on a trained lane once its deserializer framing is corrected after the gate and RCLKSEL are trained: the missing step was CALIB inside the search, with read-back data as a pass condition, which the proven controller has and fpga/ddr3_write's training did not. Two pulses at the trained setting is what this board needed in every case seen, but the vendor's rule is a search over gate, CALIB and RCLKSEL with a data check, and a training that copies it is the robust form. Still open: training reaches the vendor's state on only some lanes per load and on none in some open loads, the state is lost when settings are visited out of order, and open lane 3 needs its read eye centred. The acceptance gate before controller work resumes is now within reach on trained lanes."
  sources:
    - "TinyVCMI fpga/ddr3_write/rd_check.v (log_mem, lw_skip, log_buf), fpga/ddr3_write/wr_core.v (commands 0x32 to 0x34, status6), fpga/ddr3_write/tb_check.v case 11, fpga/ddr3_write/tb_wr.v (frame 0x34 over the link)"
    - "TinyVCMI tools/ddr3_write_probe.py (train --log, --calib-fix, --sweep, logreport, beat_map) and tools/ddr3_boot_repeat.sh (TRAIN_EXTRA)"
    - "Tang-PSX build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo: u_ddr_init/read_calibration_logic_gen[0..3] (read_adj_s0, ides_calib_cnt, read_cal_done), u_ddr_phy_wds/data_lane_gen[0..3].u_ddr_phy_data_lane/u_ddr_phy_data_io (ides_calib_d_s0, iserdes_gen[0..7].u_ides8_mem)"
    - "TinyVCMI docs/ddr3-open-flow.md: The READ log: one memory clock off, and CALIB puts it right"
  verification: "The open image, .bin SHA-256 7864144d88abd4f93561fdbe6faa4525ae93aae1371c705084828e6c89bff681, closing PCLK at 118.95 MHz, and its Gowin build, .bin SHA-256 71ca168124e99909315dc9fa5bf00be61849d1a325ab8ad3dfb4559885022431, with place option 3 and route option 1 and closing PCLK at 103.195 MHz with no negative slack, equal on all 306 DDR3 tables with lanes exact, were placed on the card as ddr3_log.bin and ddr3_log_vendor.bin and loaded on the Tang Console 138K on 2026-10-25 nine times by tools/ddr3_boot_repeat.sh, each calibrating all 32 bits within one cycle of all eligible cycles; the beat maps came from logreport and the --calib-fix and --sweep runs. The checker bench passes over 1024 READs, keeps 1024 and reads two pages back entry by entry, and a log that skips one READ fewer fails it; the image bench receives frame 0x34 over the simulated link equal to status6 with an entry equal to the log RAM. The netlist reading of read_adj, ides_calib_cnt, the CALIB rule and the read-back constant was made by a second agent, Codex, from LUT equations and instance connections; the ides_calib_d drive of all eight u_ides8_mem CALIB pins of a lane and its ides_calib_d_s0 flop were checked here in the netlist, and the rest is that agent's reading. The same agent took the read-back layout and the forced write constant from the netlist, and the write's address and count from tools/vendor_read_cal_trace.py's cut simulation run in its own temporary directory with command observation added, 142,596 KiB peak; that run is not committed. The desktop core was restored after every load and answered 0x54."

- record_id: TOOL-040
  topic_id: TOOL
  title: "The read delay stops at the top of its range; the vendor-style search trains whole lanes, but about one per load"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "tools/ddr3_write_probe.py train --vendor-search searches as the proven controller does (TOOL-036, TOOL-039): gate positions 0 to 31 outer, nine RCLKSEL 0 to 7 sweeps per position with one CALIB pulse on a lane's eight DQ after each sweep that leaves it unlocked, a lane passing a setting only with one RVALID cycle and one RBURST pulse per READ and whole bursts in its 256-READ log -- the identity beat map and at least 99% own -- and locking at the second pass in a row. Over twelve loads, six of each image, it trained 3, 0, 1, 2, 0, 0, 1, 0, 0, 1, 1 and 1 lanes, 10 of 48 lane-loads: control lanes 1, 2 and 3 in one load and lane 1 or 3 in others, open lane 3 in two loads and lanes 1 and 2 in one. RMOVE stops moving a lane's read delay at the top of its range: a trained lane's delay moved by none of 64 up steps in one load and by 25 of 64 in another, counted by stepping down to the lower edge again. The stream calibration's sweep from -128 to +127 passes up to its last position on all sixteen lane calibrations of four loads, and walking down from the top the lower edge is 44, 50, 54 and 56 steps below it on lanes 0 to 3 of the Gowin control and 58, 64, 66 and 68 on the open image, the same in both loads of each image. A centring that returned to its start by commanded steps after a 64-step upward scan left three trained control lanes at 0%, 26.5% and 55.1% own with the vendor's state kept and a fourth at 0%, while one anchored on the lower edge and centred on the reachable window left every lane it centred whole and the lag check of four trained lanes over four loads at 100.0% own; the old centring had also left two open lanes of one load at 100.0%. Calibration that parks lanes in the middle of the reachable window instead of at the top trained 0, 1, 1 and 1 lanes over four loads, no more than before. Lanes left untrained, with RVALID high in 59 to 67% of cycles, often read 100% own with RVALID-held capture."
  consequence: "The read path is right on every lane that reaches the vendor's state: framing by CALIB, the data check and a read delay centred on the reachable window give 100% of isolated READs their own burst. What stops a four-lane read path is that the vendor's state is reached on about one lane per load, not where the read delay sits; the proven controller's other start-up step, the read delay it sets from the DLL code in u_init_rmove_mod before read calibration (TOOL-036), is the next difference to remove. Any read-delay placement must be anchored on a measured edge, since commanded steps past the top are lost."
  sources:
    - "TinyVCMI tools/ddr3_write_probe.py (vendor_search, lane_pass, center_delay, sweep_and_center, train --vendor-search --center) and tools/ddr3_boot_repeat.sh (TRAIN_EXTRA)"
    - "TinyVCMI docs/ddr3-open-flow.md: The vendor's search, the top of the read delay, and one lane per load"
  verification: "The images of TOOL-039, ddr3_log.bin (.bin SHA-256 7864144d88abd4f93561fdbe6faa4525ae93aae1371c705084828e6c89bff681) and ddr3_log_vendor.bin (71ca168124e99909315dc9fa5bf00be61849d1a325ab8ad3dfb4559885022431), were loaded on the Tang Console 138K on 2026-10-25 twelve times by tools/ddr3_boot_repeat.sh with TRAIN_EXTRA set to --vendor-search --center, the last four after the calibration change; every load calibrated all 32 bits within one cycle of all eligible cycles. The search, both centrings and the calibration were each dry-run first against a scripted fake core with a planted window and a delay that stops moving, and placed lanes as designed. No source in fpga/ changed. The desktop core was restored after every load and answered 0x54. Revised 2026-10-25: TOOL-041 established that RDIR = 1, which this tool sends for its up steps, lowers the read tap, so the top of the range here is tap 0 and the lower edge the largest tap that still reads whole; the measurements are unchanged."

- record_id: TOOL-041
  topic_id: TOOL
  title: "The proven controller starts read calibration at read tap 4; RDIR = 1 lowers the tap; starting there does not train more lanes"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "In the proven controller's post-route netlist, read by the second agent Codex and simulated in cut form by it: the DDRDLL u_ddr_phy_top/u_dll STEP is captured once as dll_step_base[7:0] at the locked init start, and u_ddr_phy_top/u_init_rmove_mod registers it as dllstep_r and, after write leveling and before read calibration, drives every lane's u_dqs RMOVE with dllstep_r - 4 one-PCLK pulses, each followed by a low PCLK, all with RDIR = 1 (init_rdir[1] preset 1, cleared only at init_rmove_done_rr); for STEP 5 to 255 the cut simulation emitted exactly STEP - 4 pulses, all four lanes alike, and for STEP 0 to 4 it wraps to 252 to 256. RLOADN, the inverse of u_ddr_phy_top/pause in ddr_sync's state 2, loads every lane's read tap with STEP before that, so the lanes start read calibration at tap 4; the order in the cut u_ddr_init is write leveling, the initial read move, read calibration, eye calibration. During init RD_PNTR is the fixed 3'b000, DQS RESET is ddr_rst, WLOADN is held low, WMOVE and WDIR are tied low, and each lane's HOLD, hold_gen[L].hold_i gated by NOT read_rclksel_conf[L], pulses during write leveling and again in read calibration on lanes not yet configured. On this board, with STEP 43, tools/ddr3_write_probe.py train --vendor-delay -- RLOADN, then 39 pulses at RDIR = 1 on every lane -- followed by the vendor-style search and centring trained lane 3 alone in three of four loads, none in the fourth, and each such lane, whole at tap 4, had only 3 or 4 taps of whole bursts on the RDIR = 1 side: one stopped moving after 4 such steps, at tap 0, losing 60, so RDIR = 1 lowers the tap on the board as Gowin's GW2A DQS model labels it. Centring moved those lanes 23 or 24 taps up. With READs every 8 PCLK instead of 40, the same training trained no lane on either image."
  consequence: "Neither the vendor's starting tap nor a faster READ cadence within random mode is what leaves lanes outside the vendor's state. TOOL-040's top of the range is tap 0 and its lower edge the largest whole tap; the reachable whole window runs from tap 0 to about 44 to 68 taps, and the vendor's tap 4 sits near its low edge on this board, so the centre found by measurement, not tap 4, is the place to read. The remaining difference in how the proven controller prepares the DQS blocks is its HOLD pulses on unconfigured lanes during read calibration, which in Gowin's DQS model reset the FIFO control that sets RVALID; lanes that never train show many RVALID cycles per READ (TOOL-037), so a per-lane HOLD, driven as the vendor drives it, is the next change."
  sources:
    - "Tang-PSX build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo: u_ddr_phy_top/u_dll, u_ddr_phy_top/u_init_rmove_mod (dllstep_r, init_rmove, init_rdir), u_ddr_phy_top/pause, u_ddr_init/hold_gen[0..3].hold_i, read_rclksel_conf, data_lane_gen[0..3]...u_dqs (RMOVE, RDIR, RLOADN, HOLD, RD_PNTR)"
    - "Gowin EDA 1.9.11.03 GW2A DQS primitive model (RDIR = 0 plus, RDIR = 1 minus); the GW5A DQS model is a stub"
    - "TinyVCMI tools/ddr3_write_probe.py (train --vendor-delay, Core.move) and tools/ddr3_boot_repeat.sh"
    - "TinyVCMI docs/ddr3-open-flow.md: The vendor's starting tap, and which way RDIR goes"
  verification: "The netlist reading and the cut simulations of u_init_rmove_mod and u_ddr_init were made by Codex in its own temporary directories, 35,492 and 142,452 KiB peak, and are not committed; this side checked the board consequence. The images of TOOL-039 were loaded on the Tang Console 138K on 2026-10-25 six times by tools/ddr3_boot_repeat.sh, four with TRAIN_EXTRA --vendor-delay --vendor-search --center and two adding --gap 8, every one calibrating all 32 bits within one cycle of all eligible cycles; the desktop core was restored after every load and answered 0x54. The exact rule for the read-calibration HOLD pulses is not yet decoded. Revised 2026-10-25: the read-calibration HOLD rule is now decoded and its effect measured in TOOL-042."

- record_id: TOOL-042
  topic_id: TOOL
  title: "HOLD on unconfigured lanes between read-calibration trials makes all four lanes train, every load"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "In the proven controller's post-route netlist, read and cut-simulated by the second agent Codex: during read calibration u_ddr_init/hold_gen[0..3].hold_i, a common 11-PCLK pulse (hold_reg[0] seeded by the read-cal state-11 boundary, hold_reg_d[6:0], n2528_7), is gated per lane by LUT hold_Z_L_s, HOLD[L] = hold_i AND NOT read_rclksel_conf[L], into each data_lane_gen[L]...u_dqs.HOLD; it rises at every boundary between RCLKSEL trials, after a trial's 120 READs and before the next trial's write burst, with none before the first trial, RCLKSEL changing 3 PCLK into it and read_i one PCLK before it at a gate step, READ low throughout and RLOADN untouched. fpga/ddr3_write's wr_core drives each DQS HOLD separately, the start-up update's HOLD on all lanes ORed with command 0x35, which holds the lanes in v[3:0] for 4 x (v[7:4] + 1) PCLK or, with v[7:4] = 15, until the next 0x35; tools/ddr3_write_probe.py train --hold vendor holds every unlocked lane while the host changes its gate and RCLKSEL between trials, not before the first. With --vendor-delay --vendor-search --hold vendor --center, all four lanes trained in all four loads, two of each image: the Gowin control's lanes at delay 1, offset 2, RCLKSEL 4 after 4 CALIB pulses in 472 settings, the open image's at delay 1, offset 1, RCLKSEL 5 on lanes 0 and 1 and 4 on lanes 2 and 3 after 3 pulses in 392 settings, the same in both loads of each image; each lane's whole window was 44 to 62 taps, centring moved it 18 to 28 taps up, and the lag check then read 100.0% own on all sixteen lane-loads at every check offset from 14 to 25, every lane with RVALID high on 2.4% of cycles, one per READ at a 40-PCLK access period. The Gowin control of this source first missed PCLK at 96.846 MHz on paths from wr_core's pat_rot into rd_align, where GowinSynthesis had merged rd_align's identical rot_pat_r with it; no place or route option cleared it, and keeping rd_align's copy (syn_preserve, keep) closed PCLK at 107.310 MHz."
  consequence: "HOLD is the DQS FIFO reset the read training was missing: with it every lane reaches the vendor's one-RVALID-per-READ state, CALIB inside the search frames its bursts whole, and a centred read delay keeps them so, so isolated random READs return their own data on the whole 32-bit bus in every load seen. The acceptance gate before controller work resumes still needs the same result with address-derived data rather than sixteen row patterns, and read data handed on at a fixed trained latency rather than held from RVALID for a checker; the per-image training settings repeat, which a controller's start-up can rely on being found again rather than stored."
  sources:
    - "Tang-PSX build/gate1-ip/ddr3_memory_interface/ddr3_memory_interface.vo: u_ddr_init/hold_gen[0..3] (hold_reg, hold_reg_d, hold_i_s0), hold_Z_L_s, read_rclksel_conf, data_lane_gen[0..3]...u_dqs.HOLD"
    - "TinyVCMI fpga/ddr3_write/wr_core.v (hold, hold_upd, hold_lanes, command 0x35), tools/ddr3_write.py (per-lane HOLD), fpga/ddr3_write/rd_align.v (rot_pat_r kept), fpga/ddr3_write/tb_wr.v (HOLD checks)"
    - "TinyVCMI tools/ddr3_write_probe.py (Core.hold, train --hold vendor) and tools/ddr3_boot_repeat.sh"
    - "TinyVCMI docs/ddr3-open-flow.md: HOLD, and all four lanes"
  verification: "The open image, .bin SHA-256 9d673e1629d4c8ea0fa9614b2ed680c7fc874b16abbf6427788a542703d63d37, closing PCLK at 109.19 MHz, and its Gowin build, .bin SHA-256 4fa3444c38765d7dafaa0380d5e87ab49f1b3f0431a0dbae007560e9685706b7, place option 3 and route option 1, closing PCLK at 107.310 MHz with no negative slack, equal on all 306 DDR3 tables with lanes exact, were placed on the card as ddr3_hold.bin and ddr3_hold_vendor.bin and loaded on the Tang Console 138K on 2026-10-25 four times by tools/ddr3_boot_repeat.sh, each calibrating all 32 bits within one cycle of all eligible cycles. The image bench checks that command 0x35 holds exactly lanes 0 and 2 for 8 PCLK and leaves 1 and 3, and that its level form holds and releases. The netlist reading and the cut simulations, 142,464 KiB peak, were Codex's in its own temporary directory and are not committed. The desktop core was restored after every load and answered 0x54. Revised 2026-10-25: the two items the consequence left for the acceptance gate, address-derived data and a fixed read latency, are measured in TOOL-043."

- record_id: TOOL-043
  topic_id: TOOL
  title: "A fixed read latency on all four lanes, and address-derived data returned by every isolated READ once the write alignment is trained"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "After the read training of TOOL-042, rd_check with the RVALID hold off (command 0x29 0) and the two-word reassembler of TOOL-029 off (0x2A with bit 7 clear) found every lane's raw deserializer word to be its READ's own burst on every isolated READ at check offset 11 and at no other offset from 0 to 31, the same on all four lanes, on both images and in every load; with the reassembler on at slip 0 the same arrival reads at offset 12, and its slip of 4 on lane 3 joins two cycles, which first made lane 3 look unaligned. fpga/ddr3_write's fill (mode 5) then writes a region of 8 banks, the 16 rows {row[14:4], 0..15} and 128 bursts each, ACTIVATE, 128 back-to-back WRITEs and PRECHARGE per row, a refresh one row early so the interval stays at 7.17 us at most, each burst carrying one of the thirty aperiodic 8-bit necklaces picked by a fold of its bank, row bits and burst (apat and adata in wr_core.v, AD_PATTERNS and adata_pattern in the probe, equal on all 16,384 addresses), even DQ the pattern and odd DQ its inverse; its data passes a delay line of d = 0..7 PCLK and b = 0..7 beats set by command 0x36, and the WRITE itself leaves a PCLK after its word. Random mode with command 0x37 draws bank, four row bits and the burst from its address source, and rd_check checks each READ against that address's pattern. tools/ddr3_write_probe.py train --write-train fills and reads back at all 64 alignments: with the delay line behind the command the best was 26.6% at its earliest alignment, and with the data moved two PCLK earlier the Gowin control passed at d 1, b 4 and b 5 and the open image at d 1, b 2 and b 3, two beats apart, the same in both loads of each image, with all-lane own shares rising and falling over the neighbouring alignments, 59.6, 99.2, 100, 100, 75.0 on the open image. At the best alignment 725,822 of 725,822 isolated random READs held their address's pattern on all four lanes in each of the four loads, and a 1,024-READ log held all thirty patterns with every lane's word its own and its beat map the identity."
  consequence: "The acceptance gate set before controller work resumes is met on this board in the diagnostic image: after the trained start-up, isolated random READs over many rows and banks return each address's own address-derived data on the whole 32-bit bus, and every lane's burst is available at one fixed PCLK after its READ, so a controller can take read data at a trained latency without the RVALID-held capture. The write side needs its own trained alignment, d and b, and it differs between the open image and the Gowin control, so it is found at start-up as the read settings are, not carried from one build to another. What the test does not yet cover: per-pin and per-byte-lane independent data (every lane carries the same 8-bit pattern on all its pins), the full 1 GiB array and all columns of every row, back-to-back READs, and data masking; the mid-calibration stall seen first after Tang reboots also occurred on a fresh load in mid-session."
  sources:
    - "TinyVCMI fpga/ddr3_write/wr_core.v (R_FILL, apat, adata, wq, wq_all, fill_wr, commands 0x36 and 0x37, the random-mode address-data branch), fpga/ddr3_write/rd_check.v (exp_sel, issue_exp, issue_rhi, fresh_r), fpga/ddr3_write/tb_wr.v (the fill's data, its alignment and the refresh interval), fpga/ddr3_write/tb_check.v case 12"
    - "TinyVCMI tools/ddr3_write_probe.py (train --fixed-latency, --write-train, adata_pattern, exp_pat, Core.read_log adata)"
    - "TinyVCMI docs/ddr3-open-flow.md: A fixed read latency, and address data written and read back"
  verification: "The open image, .bin SHA-256 7485c10f58dce78f85b902f8c4403a5bd8897602162bfcf700f4a6fa55cd53b1, closing PCLK at 117.97 MHz, and its Gowin build, .bin SHA-256 6c2f1677bbaf144eeb96d60274eda314a67d94c7a78d014b2acb52cfaa870b26, place option 3 and route option 1, closing PCLK at 105.537 MHz with no negative slack, equal on all 306 DDR3 tables, were placed on the card as ddr3_fill.bin and ddr3_fill_vendor.bin and loaded on the Tang Console 138K on 2026-10-25 by tools/ddr3_boot_repeat.sh. One control load stopped answering mid-calibration with no reply to command 0x07 and was reloaded; four loads, two of each image, ran the whole sequence. The fixed latency was first measured on the ddr3_hold images of TOOL-042 over five loads. The image bench finds a fill row's 128 patterns back to back in the serializers' beats and the 19-beat move at d 2, b 3, and checks the protocol and a 7.17 us longest refresh interval with the fill. The desktop core was restored after every load and answered 0x54."

- record_id: TOOL-044
  topic_id: TOOL
  title: "The training image's heap-legalizer failure was a signed attempt-budget overflow"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "nextpnr's PlacerHeapCfg computed the default per-cell legalisation attempt budget as max(10000, int(cell_count) * int(cell_count) / divisor). The 48,302-cell DDR3 hardware-training netlist therefore overflowed its signed 32-bit multiplication because 48,302 squared is 2,333,083,204, and every positive timeout-divisor setting collapsed to the 10,000 floor; legalise_cell then reported failure after 10,001 attempts on a DFF or LUT that varied between runs. Commit 16237b0f in aquasock/nextpnr branch epic/gw5ast138c promotes the count, multiplication and maximum to int64_t without changing any Gowin BEL-validity rule."
  consequence: "Large designs must use a nextpnr build containing commit 16237b0f or set the timeout divisor to zero to take the existing unlimited-search path. With the fix, the hardware-training image receives a finite 356,044,612-attempt budget and places and routes normally, so device density and the Gowin legality rules are not the blocker recorded in TinyVCMI log entry 67."
  sources:
    - "aquasock/nextpnr commit 16237b0f, common/place/placer_heap.cc: PlacerHeapCfg"
    - "TinyVCMI build/ddr3_write/finite_timeout/nextpnr.log and wr-routed.json generated from the entry-67 training image"
    - "TinyVCMI docs/ddr3-open-flow.md: The training image's legalizer failure was an integer overflow"
  verification: "The committed netlist first failed deterministically after 10,001 attempts, and timeout-divisor values 1 and 200000 both printed a 10,000-attempt budget. The unchanged netlist then placed and routed through the pre-existing no-timeout path in 6 minutes 12 seconds, meeting PCLK at 119.80 MHz and the link clock at 63.95 MHz. After rebuilding the fork with commit 16237b0f, the ordinary finite setting logged 356,044,612 attempts and again completed place and route with the same timing results; focused nextpnr Gowin tests for internal nets, DQS sites, deterministic arch generation, HCLK-to-FCLK routing, post-route refusal and GW5A IODELAY all passed. No Tang hardware was accessed."

- record_id: TOOL-045
  topic_id: TOOL
  title: "The image's own DDR3 training trains every lane once its per-pin framing survives the stream's frame moves"
  status: VERIFIED
  verified_date: 2026-10-25
  statement: "The ddr3_seq sequencer of TinyVCMI log entry 67 framed each lane's pins against one target rotation chosen before it pulsed them one at a time, while the read stream's word frame moves now and then by the same amount on every pin (TOOL-023); a move during framing left one or two pins of a lane 2, 4 or 6 beats from the rest, seen on the board after a run and after an abort before any search CALIB, so that lane returned 0 of 344 counted READs as its own in every trial and never locked. Framed against its lane's pin 0 in the same snapshot and required to agree on all eight pins in eight snapshots 50 us apart, with up to three further framing passes, the sequencer trained all four lanes in five of five loads with nothing set from the host, in 2.22 to 2.23 s and 390 trials, at delay 1, offset 1, RCLKSEL 5 on lanes 0 and 1 and 4 on lanes 2 and 3 after 3 CALIB pulses, the settings the host's training finds, centred with 46 to 59 passing taps above tap 4, and found the write alignment at d 1, b 2; then about 725,830 isolated random READs per load over 8 banks x 16 rows x 128 bursts held their address's data on all four lanes, RVALID-held at offset 20 and raw at offset 11, and none raw at offset 12."
  consequence: "The start-up the host proved in TOOL-042 and TOOL-043 runs in hardware unattended, repeatably to the same settings, so controller work can take it over. Per-pin framing must compare pins with each other in one snapshot and check agreement over time, never chase a target chosen earlier. The 99% data rule and the 1 ms wait after a HOLD release now in the sequencer match the host's training but were not shown necessary on the board."
  sources:
    - "TinyVCMI fpga/ddr3_write/wr_core.v: ddr3_seq states S_FR4 to S_FR8, agree, pass_now and diag"
    - "TinyVCMI fpga/ddr3_write/tb_seq.v: the frame-move, rare-wrong-READ and late-restart model"
    - "TinyVCMI tools/ddr3_write_probe.py: hwtrain and Core.seq, frame 0x39 of 72 bytes"
    - "TinyVCMI docs/ddr3-open-flow.md: The hardware training on the board; The hardware training trains every lane"
  verification: "The open image, .bin SHA-256 bd1a556d0b82612ab4bd9947b6795d808d2afd8c1625afe52ab8b991889b8164, closing PCLK at 125.63 MHz and the link clock at 83.08 MHz, and its Gowin build, place option 3 and route option 1, .bin SHA-256 d6417534f85c429579b69df74f8ed24964f68592fdbdc9c139f46ef87bab08c0, closing PCLK at 103.029 MHz and clk50 at 51.833 MHz with no negative slack, equal on all 306 DDR3 tables, after every simulation of the build's gate under Icarus Verilog 14 passed; the open image was loaded as ddr3_hwtrain3.bin on the Tang Console 138K on 2026-10-25 five times for hwtrain followed by a stream of the framing pattern showing every lane's pins in agreement. tb_seq fails with the earlier fixed-target framing, with the 100% data rule and with no wait. The Gowin control was not loaded. Revised 2026-10-25: the record first stated that the sequencer locked 0 to 3 of 4 lanes per load, calibrated first or not, on the entry-68 image, SHA-256 d17425982499c894f9a1f30ed85e25bee6a36a3763f021700b34c0eecd705299, and suspected framing and then the data rule; a rebuild with per-lane diagnostics, SHA-256 8654695481a719391b64eedd72c45f4f1d5a83fce16bd9cb5945558d60ae227b, still trained 2 and 1 lanes in two loads and its diagnostics and pin checks located the framing fault. The desktop core was restored after every load and answered 0x54."

- record_id: TOOL-046
  topic_id: TOOL
  title: "The DDR3 controller image works on the board unattended, with lane 1 failing in two of six loads"
  status: VERIFIED
  verified_date: 2026-10-26
  statement: "fpga/ddr3_ctrl -- wr_core with AUTOTRAIN, dfi_phy with the write alignment built in at d 1, b 2, the in-order open-page controller ddr3_ctl and the memory test ddr3_bist -- built in the open flow at PCLK 111.62 MHz, link clock 89.95 MHz, equal on all 306 DDR3 tables to Gowin's build of the same sources. On the Tang Console 138K, with nothing sent from the host for five seconds after each load, the image initialised the array, trained all four lanes in 405 trials, found d 1, b 2, handed the bus over and ran its test, each pass writing all 2^25 words of the 1 GiB with address-, beat- and pass-derived data, reading them in order and reading 2^20 at random, about 0.74 s a pass. Four loads ran 81 or 82 passes in 60 s, about 2.84 x 10^9 words checked each, with no error; the first two the probe read, loads 2 and 3 after a reboot, failed 4,468 and 1,160 words on lane 1 and 48 and 26 on every lane over 44 and 81 passes, the first failing word 0x8260 on lane 1 in both."
  consequence: "The PHY, its training and an in-order controller run the whole array at speed with no host, so the controller path is sound; the residual failures are a margin on lane 1 that some loads lack, not a logic fault, and must be found and closed before the AE350 depends on the memory. Selecting the write alignment at run time is not affordable in this corner of the die (docs/ddr3-open-flow.md, The PHY's DFI side), so a load that trains another alignment is refused rather than served."
  sources:
    - "TinyVCMI fpga/ddr3_ctrl: ctrl_glue.v, dfi_phy.v, ddr3_ctl.v, ddr3_bist.v; fpga/ddr3_write/wr_core.v: AUTOTRAIN, mode 6"
    - "TinyVCMI tools/build_ddr3_ctrl.sh, tools/sim_ddr3_ctrl.sh, tools/ddr3_write_probe.py ctrl"
    - "TinyVCMI docs/ddr3-open-flow.md: The controller image"
  verification: "The open image, .bin SHA-256 1d5617587da0a38e97b609d8f8a0185b7e08d1361fb0aa5e748e0e9564fed64d, built by tools/build_ddr3_ctrl.sh after every simulation of its gate passed, including tools/sim_ddr3_ctrl.sh's two passes over 2^12 words against a model with DDR3-800 timing checks in memory clocks and its five failing mutants; Gowin's build, place option 3 and route option 1, reached 97.3 MHz and was not loaded. Placed on the card as ddr3_ctrl.bin and loaded seven times on 2026-10-26 after a reboot; the first load's report failed in the probe, which could not name mode 6, and the settings of loads 2 and 3 were not read. The desktop core was restored after every load and answered 0x54. Whether the failing loads were the first after the reboot because the board was still warming is untested, and the read to write turnaround is exercised only between passes."

- record_id: TOOL-047
  topic_id: TOOL
  title: "LiteDRAM's controller does not meet this PHY's 100 MHz, and its buffered mode reorders a port's reads"
  status: VERIFIED
  verified_date: 2026-10-26
  statement: "LiteDRAM's controller, generated by tools/litedram_ctrl_gen.py at the board's geometry with READ and WRITE on DFI phase 0, has a critical path from its ZQCS timer through the bank machines, the tFAW and tCCD controllers and the steerer to a bank machine's state, eleven logic levels and 12.8 ns: the whole image placed and routed at 77.9 MHz in the open flow, 77.2 MHz with placer timing weight 40 and timing-driven rip-up, and 90.0 MHz in Gowin EDA, against 100 MHz. With cmd_buffer_buffered the core issued two random READs of one native port in the opposite order to the requests and returned their data in that order; with with_auto_precharge off the image estimated 47 MHz before routing. Migen also names some signals differently from run to run unless PYTHONHASHSEED is fixed."
  consequence: "A 1:4 DFI at a 400 MHz memory clock needs its controller at 100 MHz, so TinyVCMI uses its own in-order controller, ddr3_ctl, which with a registered decision closes 111.62 MHz in the same image (TOOL-046). LiteDRAM's buffered mode cannot be used where a port relies on its data returning in request order."
  sources:
    - "LiteDRAM at /run/media/vash/GIT/Tang-PSX/third_party/litedram, commit c454a44 (2026-09-24): core/multiplexer.py steerer, core/crossbar.py, core/controller.py ControllerSettings"
    - "TinyVCMI tools/litedram_ctrl_gen.py: --setting and the fixed hash seed"
    - "TinyVCMI docs/ddr3-open-flow.md: Why not LiteDRAM"
  verification: "Measured on the controller image with the built-in write alignment: nextpnr's routed timing for the default core and with timing weight 40 and --tmg-ripup, Gowin's place option 3 and route option 1 report, and tools/sim_ddr3_ctrl.sh's model of the trained PHY, which with the buffered core saw READs at the pads in an order other than the native port's and its test get word 977's data for word 335. Not checked on hardware."

- record_id: TOOL-048
  topic_id: TOOL
  title: "The controller's lanes have wide read margin, untrained write timing, and fail after a cold start"
  status: VERIFIED
  verified_date: 2026-10-26
  statement: "On the TOOL-046 image under its memory test, with the test stopped while a setting changed and about 78 x 10^6 words checked per point: each lane read with no error from 20 taps below to 20 above its trained read delay, lanes 0 and 1 first failing at +24 and lanes 2 and 3 at -28. Every lane wrote at WSTEP 0, the image's start-up doing no write leveling; lane 0 wrote cleanly at WSTEP 0 to 16 and failed from 24, lane 1 at 0 to 24 and from 32, lane 2 at 0 to 56 and from 64, lane 3 at 0 to 80 and from 88, and a lane set back to WSTEP 0 kept failing every word for the rest of the load. After the board was cooled with air, four consecutive loads about 80 s apart failed 13,979, 2,020, 130 and 0 words on lane 1 and 182, 40, 11 and 1 on every lane over about 2.84 x 10^9 words each; in the first, lane 1 trained at RCLKSEL 4 with a 43-tap window instead of RCLKSEL 5 and 58 or 59 taps."
  consequence: "The controller's failures depend on the board's temperature from a cold start, most on lane 1. Write timing is untrained and its lower edges are unmeasured, so start-up needs write leveling before the controller can be relied on cold, and the read training's cold result should be checked for margin. Changing WSTEP live cannot be undone by reloading the old value, so a write sweep must reload or reset the lane between points."
  sources:
    - "TinyVCMI tools/ddr3_write_probe.py: margin, ctrl"
    - "TinyVCMI docs/ddr3-open-flow.md: Margins, and a cold start"
  verification: "Read sweep: one load on 2026-10-26 of ddr3_ctrl.bin (TOOL-046), offsets -28 to +28 in fours, 2 s a point. WSTEP sweep: one load, 0 to 120 in eights, 2 s a point, the lanes in turn; each lane's own window was measured before it was disturbed, and the earlier lanes' failures in later sweeps are the irreversible change. Cold start: the board cooled with air by the user, then four loads with 60 s tests. The desktop core was restored after every load and answered 0x54. Whether the failures are writes or reads is not yet separated, and the lower write edges are unknown."

- record_id: TOOL-049
  topic_id: TOOL
  title: "Write leveling does not cure the controller's cold failures; a new placement did"
  status: VERIFIED
  verified_date: 2026-10-28
  statement: "wr_core's write-leveling feedback, swept from WSTEP 0 to 124, rose to full between 24 and 28, 28 and 32, 16 and 24 and 20 and 24 on lanes 0 to 3 and fell near 115, 118, 106 and 106, half a clock being about 88 steps; at WSTEP 0 each strobe leads the clock by 21 to 30 steps. With each lane's WSTEP set from its own sweep and the training rerun on chip, which found d 1, b 2, four loads of the TOOL-046 image from an air-cooled board failed 21,920, 8,061, 321 and 34 words on lane 1. The image rebuilt with the memory test's per-pin, per-lane-and-beat counts and re-read log, the PHY, training and controller unchanged, closed PCLK at 106.79 MHz and in four loads from an air-cooled board failed no word over about 2.4 x 10^9 each, lane 1 having trained in the first at RCLKSEL 4 with a 43-tap window, as in the TOOL-048 load that failed 13,979."
  consequence: "The cold failures follow the placement, not the DRAM interface's training or the write strobe's alignment. The likeliest cause is a path between the I/O cells and the fabric, which nextpnr does not time at all (TOOL-050), worse in cold faster silicon. Write leveling at start-up is not needed for these failures."
  sources:
    - "TinyVCMI fpga/ddr3_ctrl/ddr3_bist.v: pin_err, beat_err, elog; ctrl_glue.v: frame 0x3D pages"
    - "TinyVCMI tools/ddr3_write_probe.py: level, ctrl --diag"
    - "TinyVCMI docs/ddr3-open-flow.md: Write leveling, the test's diagnostics, and a placement"
  verification: "Leveling sweep and leveled cold loads with ddr3_ctrl.bin of TOOL-046 on 2026-10-26; the rebuilt image, .bin SHA-256 c9081054dfc72699d37a7be8dafe78a5bf257e25965011ed82bbe3483831f922, equal on all 306 DDR3 tables to Gowin's default build of the same sources, loaded four times from an air-cooled board. The desktop core was restored after every load and answered 0x54. That the earlier image's failures came from its placement is an inference from one rebuild; an A/B of the two images from the same cold start would test it. Revised 2026-10-26: the record first said nextpnr's Gowin flow reports no hold analysis; it does analyse hold with routed clock skew and reported no violation, but on fabric paths only, as TOOL-050 records. The image that failed, rebuilt from commit f3b3c87, came out bit for bit SHA-256 1d5617587da0a38e97b609d8f8a0185b7e08d1361fb0aa5e748e0e9564fed64d. The user noted that the clean cold loads followed the longest cool-down, over six hours unplugged. On 2026-10-28, from one air-cooled cold start, the image that failed loaded once more trained all four lanes and failed 8,778 words on lane 1 and 76 on each other lane, the first again at word 0x8260."

- record_id: TOOL-050
  topic_id: TOOL
  title: "nextpnr does not time the DDR3 I/O cells' paths to the fabric"
  status: VERIFIED
  verified_date: 2026-10-28
  statement: "In aquasock/nextpnr branch epic/gw5ast138c, himbaechel/uarch/gowin/gowin_arch_gen.py create_timing_info adds cell timing variants for LUT4, MUX2_LUT5 to MUX2_LUT8, ALU, RAM16SDP4, the DFF types, block RAM and AE350_SOC, and none for IDES8_MEM, OSER8, OSER8_MEM or DQS. The final timing analysis (common/kernel/timing.cc timing_analysis) runs setup and hold with routed clock skew and logs hold violations when it finds any, but a path with an untimed cell at one end is not a register-to-register path to it, so the deserializers' outputs, DQS RVALID, the serializers' data, TX and command inputs and the DQS control inputs are checked for neither setup nor hold."
  consequence: "Every open-flow DDR3 image's I/O boundary is untimed, and whether it works can change with placement alone, which fits TOOL-049. fpga/ddr3_ctrl's generated top registers every PCLK signal crossing that boundary on PCLK's falling edge; Gowin's timing of the I/O cells puts each such crossing well inside the half PCLK this leaves, but the image as synthesised by Yosys does not train on the board, for the reason TOOL-051 records. Adding I/O-cell timing to the chipdb would let nextpnr check these paths directly. The write image's boundary is still untimed."
  sources:
    - "aquasock/nextpnr epic/gw5ast138c: himbaechel/uarch/gowin/gowin_arch_gen.py create_timing_info; common/kernel/timing.cc, timing_log.cc"
    - "TinyVCMI tools/ddr3_write.py: BOUNDARY, LANE_B, DQ_B"
    - "TinyVCMI docs/ddr3-open-flow.md: The I/O boundary is not timed, so it is retimed"
  verification: "Read from the fork's source. The retimed controller image built in the open flow at PCLK 101.21 MHz with no hold violation reported and compiled against Gowin's primitive models; it has not been run on the board, and its table check has not run, Gowin's default build of it having left 441 nets unrouted. Revised 2026-10-28: with Gowin's place option 1 route option 0 build as a fuse reference, at PCLK 53.639 MHz, the image passed the table check on all 306 DDR3 tables, .bin SHA-256 5854d04ca508f512fa8702d9b1e5adea2a809ab2df0641e62e5ca05b277a5306, and on the Tang from one air-cooled cold start its start-up training locked no lane in either of two loads, while the TOOL-046 image loaded between them trained and failed 8,778 words on lane 1. A Gowin build of the same sources with falling-edge report_timing in its SDC timed each deserializer word into its falling-edge register at 1.0 to 2.7 ns, RVALID at 1.7 to 2.6 ns, and every falling-edge register to its serializer or DQS input with at least 2.8 ns of setup slack and 5 ns of hold; route delays read by a nextpnr --post-route hook from a rerun of the open netlist at the same Fmax were at most 2.8, 3.7 and 3.9 ns on the same crossings. Revised 2026-11-23 (entry 8): the fabric side was timed less than this record implied, since the fork's create_timing_info has no variant for LUT1, LUT2 or LUT3 either and nextpnr times no path through one (TOOL-065), which left the D input of every falling-edge boundary register untimed; with those LUTs rewritten as LUT4 the boundary's fabric side is timed and meets its half PCLK, 0 of 360 endpoints failing, while the I/O cells stay untimed as stated."

- record_id: TOOL-051
  topic_id: TOOL
  title: "Yosys builds falling-edge registers with absorbed set, reset and enable on a LUT-inverted clock"
  status: VERIFIED
  verified_date: 2026-10-28
  statement: "In the open flow's synthesis of the retimed controller image, synth_gowin -family gw5a folded the multiplexer in front of 25 of the falling-edge boundary registers, the core's mode_next[3] as enable and ctrl_own or a derived term as synchronous reset or set, into the registers and, having no falling-edge cell for that, built them as rising-edge DFFRE or DFFSE whose CLK is a LUT1 with INIT 01 on pclk, a net named pb_ba_DFFRE_Q_CLK on fabric routing; nextpnr routed that clock to the registers in up to 4.877 ns. The 25 are pb_cs_n, pb_ras_n, pb_cas_n, pb_we_n, rloadn_b, wloadn_b, 16 of 31 pb_addr bits and 3 of 6 pb_ba bits; every other boundary register is a DFFN clocked straight from the CLKDIV. Gowin's timing report of its own build of the same sources times pb_cs_n, rloadn_b and wloadn_b as endpoints latched on pclk's falling edge."
  consequence: "Those 25 registers launch late by the inverter and its route, near the rising edge at which their serializers and the DQS sample them, while the other bits of each command launch half a PCLK earlier, so a command can split across two PCLK; neither nextpnr, which does not time the serializers, nor Gowin's report, which covers Gowin's own synthesis, shows it. A falling-edge register meant to hold a crossing must be a DFFN straight from pclk with nothing absorbed into it, for example an instantiated DFFN, and the build should refuse a LUT on any clock net. That it was why the retimed image did not train is supported: rebuilt with instantiated DFFN and DFFNS the image trains (see verification), though its controller then fails."
  sources:
    - "TinyVCMI commit 99ca037, the Yosys netlist tools/build_ddr3_ctrl.sh writes for fpga/ddr3_ctrl: DFF cell types, CLK drivers and LUT1 INIT of the boundary registers"
    - "TinyVCMI tools/ddr3_write.py: BOUNDARY"
    - "TinyVCMI docs/ddr3-open-flow.md: The retimed boundary on the board, and what Yosys made of it"
  verification: "Read from the synthesised netlist with a script that classified each boundary register by cell type and clock driver; route delays from a nextpnr --post-route hook calling getNetinfoRouteDelay on a rerun of the same netlist, whose routed JSON is not byte-identical to the built image's but closes the same 101.21 MHz. Gowin's endpoints from a build with report_timing -fall_to_clock in its SDC. Revised 2026-10-28: with each boundary bit an instantiated DFFN, or DFFNS where it starts high, through bnd_ff in tools/ddr3_write.py, and tools/build_ddr3_ctrl.sh refusing any other mapping or a LUT on a clock pin, the image, .bin SHA-256 b1dfbb5cc2ad058bcbc6621affbf2aa14cbd560b914628290a67c705411b563b, trained all four lanes in three of three loads, after 7 CALIB pulses per lane where the old image takes 3 or 5, and its controller then failed every word from about 0x200 or 0x600 and hung in the test's state 5, while the old image loaded between them ran clean."

- record_id: TOOL-052
  topic_id: TOOL
  title: "Only the inbound falling-edge capture breaks the DDR3 controller"
  status: VERIFIED
  verified_date: 2026-10-28
  statement: "Built by tools/ddr3_ctrl_variant.py and tools/build_ddr3_ctrl_variant.sh from commit b073a48's sources, each equal to its own Gowin reference on all 306 DDR3 tables: variant IN, with only dq_q and rvalid on falling-edge DFFN and the outbound side wired straight through, .bin SHA-256 305afe63f6460afc2ac999f31c2746cd52c1251755df9705ba6ee190857abf00, trained with 3 or 5 CALIB pulses per lane and then failed 1 to 2% of words on every lane from word 0x1, each re-read returning the same wrong word, in 5 passes over 60 s; variant OUT, with only the outbound side on falling-edge DFFN and DFFNS and the deserializers wired straight through, .bin SHA-256 eb59ee085f8e22343c34bd1f5f5a135ec3cb8c1de677a586ecb5ff087f2bb2ac, trained with 7 CALIB pulses per lane and ran 76 passes, about 2.56 x 10^9 words, without an error. The TOOL-046 image loaded next failed 4,033 words on lane 1 and 54 on each other lane. In the open placement pclk reaches the I/O cells and the fabric over the same global clock network, and nextpnr models all its sinks at one delay."
  consequence: "Registering the deserializers' outputs on PCLK's falling edge is the fault in the retimed boundary of TOOL-050 and TOOL-051, not the falling-edge cells as such or the outbound side; the extra CALIB pulses come with the outbound retiming and are harmless. The qualified boundary is variant OUT, outbound registered on the falling edge and the deserializers read straight as in the TOOL-046 image, and it is now what tools/ddr3_write.py builds: BOUNDARY_REGS keeps the full list of crossings and BOUNDARY_REGISTER_INBOUND is False, so the design expects 437 DFFN and 18 DFFNS. It also cures the cold failures of TOOL-048: eight loads clean against three of eight failing for the TOOL-046 image across two cold starts. Those loads are temperature-dependent, the control failing only within about three and a half minutes of a cold start and running clean thereafter, so a cold result is only as good as the cool-down before it."
  sources:
    - "TinyVCMI tools/ddr3_ctrl_variant.py, tools/build_ddr3_ctrl_variant.sh"
    - "TinyVCMI tools/ddr3_write.py: BOUNDARY, BOUNDARY_INBOUND, BOUNDARY_REGISTER_INBOUND"
    - "TinyVCMI docs/ddr3-open-flow.md: Which direction of the boundary breaks the controller; The cold A/B, and the boundary that is qualified"
  verification: "One load of each variant and of the TOOL-046 image with tools/ddr3_write_probe.py ctrl --watch 60 --diag on 2026-10-28, minutes after the Tang was powered; the desktop core was restored after each and answered 0x54. Why the falling-edge capture of the deserializers' words fails is not known; Gowin's timing of its own placement gives those paths at least 1.8 ns of setup slack. Revised 2026-10-28: qualified from two cold starts of about 22 and 28 minutes unplugged, four loads each and the order of the two images reversed between them, so the control went first once and second once. Variant OUT was clean in all eight of its loads, about 2.7 x 10^9 words each with per-pin and per-beat counts zero, including the first load after the second cold start; the control failed three of eight at first-error word 0x8260 on lane 1, lane errors [216, 20499, 216, 217] as a first load, [11, 105, 11, 11] two loads later and [14, 334, 14, 14] as a second, then ran clean load by load in both sessions. The image rebuilt from the promoted generator is .bin SHA-256 eb59ee085f8e22343c34bd1f5f5a135ec3cb8c1de677a586ecb5ff087f2bb2ac, byte for byte variant OUT, closes PCLK at 108.74 MHz and equals its place-1 route-0 Gowin reference on all 306 DDR3 tables."

- record_id: TOOL-053
  topic_id: TOOL
  title: "The board's one-wire mode reaches this project's images directly"
  status: VERIFIED
  verified_date: 2026-10-29
  statement: "With the board's power input unplugged and only the OTG cable attached, the cable enumerates a SIPEED USB Debugger (FTDI FT2232, 0403:6010) instead of the TinyTang CDC device, and both halves of the link reach the FPGA: JTAG on interface 0, where `openFPGALoader -c ft2232 <image.fs>` loads SRAM and `--detect` reports idcode 0x0001081b, GW5AST-138; and the FPGA UART on interface 1, /dev/ttyUSB1 at 2 Mbaud, which answers the same `AA 00 <cmd> <arg>` frames as the TinyTang link -- cmd 0x01 with `aa 00 02 01 56`, cmd 0x03 with the 131-byte status frame -- with no shell, desktop or TinyTang process in the path. Interface 0 also appears as /dev/ttyUSB0, where it echoes whatever is written to it with an 0xFA preceding each byte: that is the JTAG channel read as a UART, not a reply."
  consequence: "An image can be built, loaded and measured with no TinyTang and no SD card, which is the fastest loop this project has and the one to use when a measurement matters more than the desktop being visible. An SRAM load must be the `.fs`, never the `.bin`, which is only TinyTang's packing of it. `tools/ddr3_write_probe.py` takes `--port` and `--baud` for this path and must not send the `fpgapipe` hand-off, which only the CDC console needs. The TinyTang desktop core answers its core ID to cmd 0x00; these images do not, so 0x00 reads as silence and is easily mistaken for a broken cable."
  sources:
    - "TinyTang .ai/core-reference.md TOOL-012, TOOL-013 and BRD-006 (read from the local checkout at /run/media/vash/GIT/TinyTang)"
    - "TinyVCMI runs of 2026-10-29: openFPGALoader -c ft2232 --detect, .fs loads of fpga/ddr3_ctrl images, and tools/ddr3_write_probe.py --port /dev/ttyUSB1 --baud 2000000"
  verification: "Measured on 2026-10-29 on the Tang Console 138K: idcode read, three images loaded, cmd 0x01 and cmd 0x03 answered, and the qualified controller image ran 710 passes with no lane error over this path. The one-wire and two-wire arrangements cannot run together (TinyTang BRD-007), so switching modes takes a cold power-up."

- record_id: TOOL-054
  topic_id: TOOL
  title: "The memory test's data was linear in the address, so a word could not be attributed to one"
  status: VERIFIED
  verified_date: 2026-10-29
  statement: "ddr3_bist's gen() folded the address into each 32-bit beat with XOR and shifts only, which are linear over GF(2), so a one-bit address step moved only the few bits three xorshift stages spread it to: gen(0) and gen(1) differed in 32 of 256 bits, addresses two apart in 48, and the test's second write differed from its first by about four bits a byte, taking only four distinct byte values across five addresses. Folding the address through a 32-bit adder instead, x = x + {7'd0, a}, makes the carry propagate it: neighbouring addresses then differ in 100 to 120 of 256 bits and the two writes in 109 to 119. tools/ddr3_write_probe.py's replica of gen() and of mgen() and merge() reproduces the RTL bit for bit, checked in Icarus 14 on six addresses."
  consequence: "A word read back from the array could not be matched to the address it belonged to before this, so a read that returned a neighbouring request's burst looked like a mask or a write fault; entry 80's closest-17-bits analysis was measured with the linear generator and is not evidence either way. With the adder, `tools/ddr3_write_probe.py ctrl --classify` rebuilds the first failing word from err_addr and err_diff, prints which of the two patterns each lane and beat holds, and searches four addresses either side for an exact whole-lane match, naming the address whose word a lane holds. The generator still cannot detect an address-decode fault as well as a per-address random pattern would, and 32-bit multiplies were avoided because the test logic is already near the timing edge."
  sources:
    - "TinyVCMI fpga/ddr3_ctrl/ddr3_bist.v: gen(), mgen(), merge()"
    - "TinyVCMI tools/ddr3_write_probe.py: BIST_SEED, BIST_SEED_B, bist_gen, bist_mgen, bist_merge, bist_classify, bist_origin"
    - "TinyVCMI docs/ddr3-open-flow.md: The mask measurement, and the instrument that could not read it"
  verification: "Measured host-side and in Icarus: the replica and the RTL agree on addresses 0, 1, 33, 2000, 8189 and 33554431 for both seeds, the mask and the merge; address separation was counted before and after the adder; the origin search was checked by offering the word of address 9 as address 7 and getting B@+2 on all four lanes. tools/sim_ddr3_ctrl.sh passes on the changed generator, including its nodm mutant, since the testbench's array takes data and mask from the DUT's pads and never calls gen()."

- record_id: TOOL-055
  topic_id: TOOL
  title: "What the write-alignment search compares, and what it does not"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "wpass_now accepts a trial only when more than 100 READs were classified and every one of them held its own pattern on all four lanes (rc_class == rc_total). rd_check classifies a READ by comparing each lane's captured necklace with issue_pat, which is issue_exp while exp_sel is high and rom(issue_idx) otherwise; exp_sel is adata_p2, so the write-alignment search compares the training's own patterns, not the memory test's word. During that search ctrl_glue holds dm low, because dm takes the controller's mask only while ctrl_own is high, so every training write covers every byte; and ddr3_bist is held in reset by ld_rst = !ctrl_own, so the test's gen(), mgen() and merge() are dead logic until hand-over. On the board, a paced prewrite of the sixteen rd_check rows read back whole in 1,203,340 of 1,203,340 READs with ctrl_own still low, while the training's own fill, reproduced by hand at five WSTEP values, classified 0 of 128,932 READs at WSTEP 0, 76,848 of 128,931 at WSTEP 8, 116 of 128,928 at WSTEP 16, 0 of 128,934 at WSTEP 32 and 4 of 128,931 at WSTEP 48, and four successive fills at WSTEP 8 gave the same 59.60 per cent and the same first failure."
  consequence: "A failure of the write-alignment search says nothing about the write mask, and a test-data change in ddr3_bist cannot alter it. The search fails, though not because the fill cannot land whole: the fill was reproduced by hand at five b 0 alignments and landed whole at none of them, and at the trained d 1 b 2 it lands whole at every pace (TOOL-057), so the cause of the mis-scored search is not the fill's data and is not this record's subject, so the fill's path from data to pads is the stage to measure next rather than the mask or the test's data."
  sources:
    - "TinyVCMI commit 709eabb, fpga/ddr3_write/wr_core.v:2102 (wpass_now), 1149 (rc_arm), 2256-2275 (the write search)"
    - "TinyVCMI commit 709eabb, fpga/ddr3_write/rd_check.v:267 (issue_pat), 480 (ck_cls), 593 (ev_all)"
    - "TinyVCMI commit 709eabb, fpga/ddr3_ctrl/ctrl_glue.v:195 (dm), 103 (ld_rst)"
    - "TinyVCMI .ai/core-log.md entry 83, and build/ddr3_boot/pw_chk/ on the build host"
  verification: "The code facts were read from the files named above. The board figures come from loading the seed-5 instrumented image (SHA-256 a2ce843a...) in TinyTang mode on a warm board, reading frame 0x27 after training, then prewriting the sixteen rows with address data off and reading them back in random mode, then repeating the training's own fill and read at five WSTEP values with address data on. The fill's shortfall is deterministic to the READ count across four successive fills, and re-filling does not change it. Revised 2026-10-30 (entry 86): the WSTEP sweep behind the lands-whole-at-no-WSTEP statement tried 0, 8, 16, 32 and 48, which are all b 0, and never the trained d 1 b 2, where the same fill reads back 1024 of 1024 at every pace (TOOL-057); the statement holds only for the alignments it measured."

- record_id: TOOL-056
  topic_id: TOOL
  title: "Burst-level address faults after a per-burst fill"
  status: VERIFIED
  verified_date: 2026-10-30
  statement: "After the training's fill writes a region with per-burst address data, rd_check's READ log shows 609 of 1024 closed-page READs holding their own address's data on all four lanes, and every failure holding one whole, valid necklace. Of the 415 failures, 259 differ from the read's own burst in exactly one burst-index bit -- bit 3 (171), bit 4 (60) and bit 5 (25) -- and the nearest burst holding the captured class is plus or minus eight bursts for 173, sixteen for 60, fifteen or seventeen for 31. The address-data fold does not alias these: flipping any one burst bit changes the class, and the seven flips reach seven distinct classes. The failures are spread evenly over banks (60 to 90 good of 116 to 138) and row bits (27 to 46 of 48 to 81), do not follow the refresh phase, repeat identically across fills, and do not change with READ spacing from 12 to 48 PCLK (59.69, 59.69, 59.74, 59.64, 59.65 per cent). Only 15 of the 415 still held the paced prewrite's pattern against 53 per cent by chance, so the bursts were written. At 8 PCLK spacing the same fill classifies 4.09 per cent, a separate marginality of the packed random-read path."
  consequence: "The displacement is a two-beat write data slip, not a column address fault: the same fill at the trained d 1 b 2 reads back 1024 of 1024 at every pace (TOOL-057), and the offsets 8, 16 and 32 bursts and burst bits 3, 4 and 5 are what a two-beat slip produces in an eight-bit-per-burst stream. The earlier reading that the faulty bits are column address bits 6 to 8 is withdrawn. A fill measurement is meaningless unless it names the WRITE alignment it used, and a test whose data is one pattern per row cannot see per-burst faults at all, so per-burst data plus the READ log remains the instrument."
  sources:
    - "TinyVCMI commit a3e6acf, fpga/ddr3_write/rd_check.v:520-535 (the READ log entry), 577-581 (adata)"
    - "TinyVCMI commit a3e6acf, fpga/ddr3_write/wr_core.v:702 (the fill's column), 939 (a random READ's column), 2256-2275 (the write search)"
    - "TinyVCMI tools/ddr3_fill_attrib.py, and .ai/core-log.md entries 84 and 86"
  verification: "Measured on the seed-5 instrumented image (SHA-256 a2ce843a...) loaded in TinyTang mode on a warm board, by filling at WSTEP 8 with address data on and reading the log back at several READ spacings; tools/ddr3_fill_attrib.py reproduces the figures and refuses to be run at 8 PCLK by default, since the attribution washes out there. Scoped to this image: the mask image finds the same write alignment, so its address path is not this one, and the comparison cannot be run on it because hand-over gives the pads to the controller. Revised 2026-10-30 (entry 86): WSTEP 8 is d 1 b 0, not the trained d 1 b 2, and the same measurement on the seed-6 image (SHA-256 c9890193...) gives 609 of 1024 at d 1 b 0 and 1024 of 1024 at d 1 b 2 for every pace, so the column-address reading of this record was wrong. The statement above now holds only as a description of the d 1 b 0 measurement."

- record_id: PROV-001
  topic_id: PROV
  title: "Reference-project and license boundaries"
  status: SOURCED
  verified_date: 2026-10-22
  statement: "TinyNES and TinyGBC are MIT-licensed project code with separately attributed third-party components; TinyTang and its modified core family include GPL-3.0 work; Tang-PSX contains its own code plus BSD-2-Clause LiteX integration and vendor-generated Gowin IP that is not committed; VCMI is GPL-2.0-or-later and its project assets are CC-BY-SA-4.0."
  consequence: "Take interfaces, measurements and design lessons freely within their license terms, but do not copy a module merely because it is in a sibling repository. Preserve notices for any reused code, keep generated Gowin IP out of the repository, and document every imported component in THIRD_PARTY.md when implementation begins."
  sources:
    - "TinyNES commit 0a1ba9e, README.md: Licensing"
    - "TinyGBC commit 745f1ad, README.md: Licensing"
    - "Tang-PSX commit 61974ca, LICENSE and THIRD_PARTY.md"
    - "MiSTer-VCMI commit 76e1e1c, ATTRIBUTIONS.md"
  verification: "Repository license and attribution files were consulted. Exact file-level reuse has not begun, so the record remains SOURCED until a TinyVCMI THIRD_PARTY.md inventories actual imports."

- record_id: DDR3-006
  topic_id: DDR3
  title: "Entry 31's read fault is the hand-over switching the controller while the memory test's reads are in flight"
  status: VERIFIED
  verified_date: 2026-11-30
  statement: "Entry 31's read fault — a frame page read back with the raster on stopping on the fabric's STALL report, and later loads failing on a program's first access to 0x40000000 — is fpga/ddr3_ctrl/ctrl_glue.v's hand-over. Command 0x3C 0x50 sets cpu_own, which at once switches sel_x so ddr3_ctl's request port and its read returns (x_rvalid) belong to the AE350, and one PCLK later releases the x_ port's and ddr3_arb's reset; nothing stops ddr3_bist first or waits for the reads it has already given the controller. A read the test had in flight then returns as the AE350's, ddr3_arb pops a tag for it that it never pushed, and its read pointer stays ahead of its write pointer for good. The STALL report's ST word shows it: ddr3_arb's c_err set (a word returned to the CPU with no CPU read in flight), the CPU's in-flight count wrapped negative, t_w far below t_r. While only the CPU reads every stale tag names the CPU and the offset does no harm, which is why ddr3_test passed 1022 MiB on such loads; once the video fetcher reads too, each client receives the other's words, so the A25's cache-line fills get frame-buffer data and the program's code and data are replaced by the picture, and a reader whose word went elsewhere waits for ever. tools/tang_vcmi_up.sh hands over after a soak with the test still running, so whether a load is hit depends on the test's phase at that moment."
  consequence: "The fix is measured and in TinyExult's copy of the same file: 0x50 first sets a `hand_req` that holds the test in reset, counts the reads ddr3_ctl took from it against the words it returned in an 8-bit `b_open`, and switches `cpu_own` only when none is left; the terms are registered first so cmd_ready reaches two flops and not the counter's adder, and a read taken in the last PCLK is in `b_took` so the switch waits for it too. TinyExult committed it as e3d43c3, proved it with a hand-over-in-a-read-pass case in tools/sim_ddr3_ctrl.sh whose MUT_HAND mutant, the old switch, fails, and the fix has since run every image that project shipped. This repository's copy is still the old one: diffing fpga/ddr3_ctrl/ctrl_glue.v against TinyExult's shows exactly that block. Carrying it back is a change to the DDR3 controller, so it wants its own cycle with the simulation gate and a sweep before an image is trusted, and the hand-over in tools/tang_vcmi_up.sh stays as it is until then — the fault is not the script's, and stopping the test first only narrows the window rather than closing it."
  sources:
    - "TinyExult commit 2bab380 (core-log entry 3), which identified it, and e3d43c3 (entry 4), which fixed it"
    - "TinyExult fpga/ddr3_ctrl/ctrl_glue.v: hand_req, b_took, b_ret, b_open and the MUT_HAND mutant"
    - "TinyVCMI .ai/core-log.md entry 31, its STALL report, and this repository's fpga/ddr3_ctrl/ctrl_glue.v, which lacks the drain"
  verification: "The mechanism was read from both copies of the file, and the fault's signature from the STALL report entry 31 records: c_err set, the CPU's in-flight count negative and t_w below t_r with the video disabled. TinyExult reproduced the consequence on the board — the A25's memory overwritten by the frame buffer's contents, its own clear colour 0xff000000 in Exult's case — and its fix has run on that board since 2026-11-30. Not confirmed here: no image of this repository has been built or loaded with the fix, so this record's claim about this project is that the mechanism and the repair are established, not that this board has run the repaired controller."

- record_id: TOOL-081
  topic_id: TOOL
  title: "The port's SDL_GetTicks64 returns microseconds, where SDL and its callers count milliseconds"
  status: VERIFIED
  verified_date: 2026-11-30
  statement: "firmware/sdl/SDL_systimer_tinyvcmi.c returns tv_cycles64() / (TV_CORE_HZ / 1000000u) from SDL_GetTicks64, which is microseconds, with the comment that a 60 Hz frame keeps its resolution; SDL's contract and every caller treat ticks as milliseconds. SDL_GetPerformanceCounter and SDL_GetPerformanceFrequency beside it are a frame counter and TV_CORE_HZ, which is consistent, so only the tick pair is wrong."
  consequence: "Any program that measures elapsed time in ticks sees a thousandth of the real interval: a 166 ms frame reads as 0.166 ms. Exult's frame limiter, SDL_Delay(10 - ...), therefore never waited and the game ran about ten times too fast until TinyExult corrected it (its TOOL-082); VCMI has not shown a fault from it, which says something about how VCMI uses ticks rather than about the unit. Fixing it is a change to the SDL port every program shares, so it wants a cycle that rebuilds SDL and tests the programs that use timing — VCMI's frame pacing and the AI's turn budget among them — rather than a one-line edit made in passing. A program ported from TinyExult or written against SDL's documented unit will misbehave on this port until it is fixed."
  sources:
    - "TinyVCMI firmware/sdl/SDL_systimer_tinyvcmi.c: SDL_GetTicks64, SDL_GetPerformanceCounter, SDL_GetPerformanceFrequency"
    - "TinyExult commit 471b039 (core-log entry 5) and .ai/core-reference.md TOOL-082, which measured the consequence and corrected it there"
  verification: "Read from this repository's file, which still divides by a microsecond; the consequence was measured in TinyExult, where Exult ran about ten times too fast and the operator confirmed the corrected build."

- record_id: TOOL-082
  topic_id: TOOL
  title: "A build can start from an earlier build's placement, which cuts placement to seconds"
  status: VERIFIED
  verified_date: 2026-11-30
  statement: "nextpnr restores every cell's binding from the NEXTPNR_BEL attribute in the json and both of its placers then treat a bound cell as fixed, so a netlist whose cells carry an earlier build's bel names starts placement almost solved. TinyExult's tools/reuse_place.py copies them, matching by cell name and type and leaving the .cst's cells and the bel families the placer does not own alone. An unchanged netlist reproduces exactly: 116,027 of 116,027 placed cells on the identical bel, and the same binary through the normal flow produced a byte-identical bitstream. A stale placement arrives with partially bound clusters, whose members the packer created, so the patched placer (tools/nextpnr_reuse.patch, normalise_clusters) makes every cluster wholly bound or wholly free before it reads the design; without it nextpnr throws. Placement fell from 1,381 s to 13 s and a seed's place, route and pack from about 28 minutes to 5m01s."
  consequence: "This repository's sweeps have the same cost and could be shortened the same way: its tools/ae350_ddr3_sweep.sh and tools/ddr3_ctrl_sweep.sh place each seed from scratch. Adoption is a toolchain change before it is an RTL change — the patch needs a nextpnr built with tools/nextpnr_reuse.sh, which copies the fork's working tree and records its local changes beside the build, and the sweep needs a REUSE_FROM to name the seed to reuse. It preserves placement but not routing: routing still follows the seed, so a clock on general routing can still fail on one seed and pass on another, and one reused seed in three failed placement outright for want of room at one tile. The gain is iteration speed and a smaller placement lottery, not a fix for either."
  sources:
    - "TinyExult commit e8dca01 (core-log entry 12) and .ai/core-reference.md TOOL-085"
    - "TinyExult tools/reuse_place.py, tools/nextpnr_reuse.sh, tools/nextpnr_reuse.patch and tools/ae350_ddr3_sweep.sh (REUSE_FROM)"
    - "nextpnr-mathieufro common/kernel/basectx.cc (attributesToArchInfo) and common/place/placer_heap.cc"
  verification: "Measured in TinyExult on x8 seed 9's own netlist: placement 1,381 s to 13.4 s, the control build's image byte-identical to its deployed one, and a 5m01s full reuse build whose clocks all closed and whose image passed tools/board_gate.sh. Not tested there, and so not known here: reuse onto a netlist whose RTL actually changed, which is the case the feature exists for."

- record_id: TOOL-083
  topic_id: TOOL
  title: "A clock on general routing fails on some placements, and an image is accepted by a gate rather than by its timing report"
  status: VERIFIED
  verified_date: 2026-11-30
  statement: "On the AE350 image the pixel clock runs on general routing, because only PLL_L[0]'s and PLL_R[0]'s clock-plane wires have pips onward to the spines and the HDMI PLL is at PLL_R[3] (TOOL-075). So its skew varies with the placement: TinyExult measured up to 2.11 ns between flops of one domain and 1.07 ns within one tile, and in 36 seeds of one netlist no seed both closed every clock and had zero hold violations. The reported hold count predicted nothing on the board: seeds with 13 and 15 violations passed, while one with a single violation lost HDMI audio while its picture was clean. Where a hold landed decided whether it showed at all — one into the video block RAM's write-address bit 4 slipped the picture into blocks of 32 pixels, one into a green channel's top bit was a one-pixel line."
  consequence: "A placement is a sample of the clock's skew, so an image cannot be accepted on its nextpnr report alone: TinyExult accepts one only when every clock closes and tools/board_gate.sh passes, which uploads the image, checks DDR3 training, runs the picture check at both scales and records the HDMI audio for a dropout test, and then the operator's eye and ear. This repository has none of those checks — no board_gate.sh, no picture checker, no audio checker — so a seed here is accepted on its timing report and the operator's look. Their value is that they catch what the report cannot: a whole wrong palette entry passed a spike counter, and a seed with zero underruns cut its audio out every half second. Adopting them means adopting the tools as well as the rule, since each was proved both ways on a known-good and a known-bad recording before it was trusted."
  sources:
    - "TinyExult commit 6b1c13a (core-log entry 11), f8b62c8 (entry 6) and .ai/core-reference.md TOOL-084, VIDEO-005, VIDEO-007 and AUDIO-005"
    - "TinyExult tools/board_gate.sh, tools/vid8_check.py, tools/audio_check.py and tools/ddr3_sta.py"
    - "TinyExult build/ae350/x8 to x10 nextpnr hold reports, not committed"
  verification: "Measured in TinyExult across 36 seeds of one RTL and on its board, with the checks proved both ways against recordings the operator also judged. This repository's own pixel clock is on the same general routing, so the exposure is the same; whether any of its seeds has shipped a picture or audio fault of this kind has not been established, and the tools were not run here."

- record_id: VIDEO-004
  topic_id: VIDEO
  title: "An 8-bit indexed frame that the fabric scales and colours costs the A25 a twentieth of a 32-bit one"
  status: VERIFIED
  verified_date: 2026-11-30
  statement: "TinyExult's answer to the A25 drawing 32-bit 1280x720 in software — the cost TOOL-079 and VCMI-004 measure, and the reason this port's map view is slow and its menus flicker — is to let the A25 write an 8-bit page of palette indexes and have the fabric scale and colour it. Its video unit takes a 320x180 or 640x360 page at a BASE multiple of 32 in the DDR3, fetches it, looks each byte up in a 256-entry palette held in registers and writes the scaled pixel to HDMI; the A25 copies only the rectangle the engine changed, 230 KB at most for a 640x360 frame against 3.6 MB for a 32-bit one, and a palette rotation is 256 register writes rather than a redraw, which is what makes cycling water, fire and fades cheap. The unit is 1.6 ms a frame at 320x180 on the A25's side, and the page's BASE and mode are taken at the next vertical blank so a page can be flipped between frames."
  consequence: "This is the architectural saving available to VCMI's drawing cost, and it is a fabric change rather than an engine one: the video unit gains the mode, its palette and an integer scaler, and the engine gains a present that copies its indexed buffer instead of scaling to 32 bits. It is also where the traps are. The block RAMs that hold the line must be launched from falling-edge registers with no_rw_check, or Yosys's read-first write delay puts rising-edge registers at their pins and the pixel clock's skew races them (VIDEO-005, VIDEO-007). The page is single-buffered unless the engine flips it, so a program that writes while the raster scans can tear. And Exult's own scaler had to be bypassed for the engine to draw into the small buffer at all — a VCMI present would need the same treatment, which its 1280x720 surface does not naturally allow."
  sources:
    - "TinyExult commit e3d43c3 (core-log entry 4), .ai/core-reference.md VIDEO-004 and VIDEO-007, and firmware/apps/exult/video8.cpp"
    - "TinyExult fpga/ae350_ddr3/exts_video.sv (CTRL bit 1, PAL at 0xe8010018, STATUS) and fpga/ae350_ddr3/video_ddr3.v"
    - "TinyVCMI .ai/core-reference.md VCMI-004 and TOOL-079, this port's measured drawing cost"
  verification: "Measured in TinyExult on the board: the operator reported the port about three times faster with no flicker when the 8-bit mode replaced the 32-bit copy, a 320x180 frame drawn in 1.6 ms and the palette loaded in 41 us, 60 fps with LATE 0 while the palette rotated every frame. Its simulation bench checks every pixel of nine frames across both scales. Not done here: no attempt to give VCMI an indexed surface, and whether its drawing model survives one is unknown."

```

---

## 6. Open reference gaps

These are missing facts, not an implementation plan.

```yaml
- gap_id: GAP-001
  question: "Which GW5AST DDR3 PHY primitives and configuration bits can the open packer emit correctly?"
  close_with: "Primitive-level vendor/open bitstream comparisons followed by isolated hardware tests."

- gap_id: GAP-002
  question: "What open DDR3 training algorithm and timing margins work across all four x8 byte lanes on this revision-C board?"
  close_with: "Cold-start calibration telemetry, repeated full-array tests, and temperature/voltage evidence where available."

- gap_id: GAP-003
  question: "What is TinyVCMI's actual bare-metal high-water memory use?"
  close_with: "Allocator instrumentation on progressively larger VCMI subsets after DDR3 is qualified."

- gap_id: GAP-004
  question: "Which VCMI threading and filesystem contracts must the AE350 runtime implement?"
  close_with: "VCMI-005 answers the source level. The runtime level closes when the engine links and runs on the AE350 and its thread, file and event-loop needs are known from a working build."
```

---

## 7. Source priority for the first milestone

1. TinyVCMI `.ai/core.md` and this reference library.
2. Tang-PSX hardware-verified DDR3 records and diagnostics, used as behavioral evidence only.
3. TinyNES hardware-verified open-flow AE350, SDR SDRAM, video and loading paths.
4. TinyTang's current input and desktop protocol.
5. Gowin device documentation and primitive models, checked against open-tool behavior.
6. Sipeed board constraints and schematics.
7. MiSTer-VCMI and upstream VCMI for application behavior, dependencies and measured footprint.

---

## 8. Retired record IDs

None.

---

## 9. Record template

```yaml
- record_id: <TOPIC>-<NNN>
  topic_id: <TOPIC>
  title: "Short factual title"
  status: SOURCED
  verified_date: YYYY-MM-DD
  statement: "What the source establishes."
  consequence: "What that fact means for TinyVCMI."
  sources:
    - "Repository commit and path, or document and exact section"
  verification: "How the record was checked and what remains unverified."
```
