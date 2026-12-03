// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// Two clients onto ctrl_glue's CPU port (x_), on PCLK: the video fetcher
// (v_, reads only) before the CPU's bridge (c_, ahb_ddr3_pclk).
//
// The request going to the controller is a register, so no client's logic
// reaches into ddr3_ctl's request FIFO through a mux in the same PCLK.  It is
// loaded only while it is empty, so no signal from ddr3_ctl's ready reaches
// its 314 clock enables: ready used to be in the load condition, and
// x_ready's route to those enables was 2.67 ns over 100 MHz on eight seeds of
// core-log entry 34's sweep.  Ready now reaches one flop, the clear of
// x_valid, and a request a client is ready to make is taken in the PCLK the
// register is free, so the accepted rate is a request every two PCLK, against
// the video's one line read per 145 ns and the CPU's one posted write per
// 69 ns.  The video's request is first taken into a one-entry slot whose
// ready, v_ready, is a register, so the fetcher's next request does not wait
// on ddr3_ctl's ready across the die: that path, rdy to vid_fetch's v_valid,
// was the worst on six seeds of sixteen.  The slot costs the video a PCLK and
// limits it to a read every two PCLK, eight times what the screen needs.  The
// CPU's ready is high in the PCLK its request is copied, so it holds valid
// and its fields until then, as ddr3_ctl's own port asks.  The video fetcher
// limits itself to as many reads as its FIFO has room for (video_ddr3.v), so
// it cannot hold the CPU off for longer than that many words.
//
// ddr3_ctl returns reads in the order it took them, so a FIFO of two bits per
// read taken says whose each returning word is.  It must hold every read the
// controller can have in flight; TAGS is far above the controller's FIFO,
// nxt, cur and the PHY's latency, and the simulation stops if it is ever
// exceeded or a word returns with no read open.  The owner is taken out of the
// FIFO into a register one cycle ahead of the word it belongs to, so the tag
// read and the enables it gates are separate paths; the comment at the FIFO
// has the argument for why that lookahead is the right entry.
//
// dbg is for the board's stall dump (ae350_sys.sv): each client's reads in
// flight, counted up as the controller takes one and down as its word
// returns, a sticky flag per client set by a word returned to it with none
// in flight, the request register's state and the tag FIFO's pointers.
//
// Simulation-only: MUT_TAG routes each word by the tag of the read before it;
// tools/sim_ae350_ddr3.sh's video bench must fail it.
module ddr3_arb #(
    parameter integer TAG_LOG2 = 5
) (
    input  wire          pclk,
    input  wire          rst,

    // the video fetcher: reads only
    input  wire          v_valid,
    output wire          v_ready,
    input  wire [24:0]   v_addr,
    output reg           v_rvalid = 1'b0,

    // the blitter: reads and byte-masked writes, background to the video
    input  wire          b_valid,
    output wire          b_ready,
    input  wire          b_we,
    input  wire [24:0]   b_addr,
    input  wire [255:0]  b_wdata,
    input  wire [31:0]   b_wmask,
    output reg           b_rvalid = 1'b0,

    // the CPU's bridge
    input  wire          c_valid,
    output wire          c_ready,
    input  wire          c_we,
    input  wire [24:0]   c_addr,
    input  wire [255:0]  c_wdata,
    input  wire [31:0]   c_wmask,
    output reg           c_rvalid = 1'b0,

    // each client's read data, valid with v_rvalid, c_rvalid or b_rvalid
    output reg  [255:0]  rdata = 256'd0,

    // to ctrl_glue's x_ port
    output reg           x_valid = 1'b0,
    input  wire          x_ready,
    output reg           x_we = 1'b0,
    output reg  [24:0]   x_addr = 25'd0,
    output reg  [255:0]  x_wdata = 256'd0,
    output reg  [31:0]   x_wmask = 32'd0,
    input  wire          x_rvalid,
    input  wire [255:0]  x_rdata,

    // {b_err, c_err, v_err, x_blt, x_vid, v_slot, x_valid, x_ready,
    //  c_fl[5:0], v_fl[5:0], t_w, t_r}: three flags and five state bits, two
    // six-bit counts and two TAG_LOG2 counters.  The width must follow the
    // concatenation or it silently truncates the top bits -- which is exactly
    // what happened when b_err was added and the declaration was not.
    output wire [19+2*TAG_LOG2:0] dbg
);
    reg  x_vid = 1'b0;                  // the request held is the video's
    reg  x_blt = 1'b0;                  // ...or the blitter's, not the CPU's
    reg  v_slot = 1'b0;                 // the video's request, taken
    reg  [24:0] v_slot_addr = 25'd0;
    wire load = !x_valid;               // the register is free at this edge
`ifdef MUT_LOAD
    // the mutant: ready back in the enable.  The register is then reloaded in
    // the very cycle it retires, and the request just committed is lost; the
    // invariant below must fail it.
    wire load_m = !x_valid || x_ready;
`else
    wire load_m = load;
`endif
    // Priority: the video's slot first, because a starved scanout is a torn
    // line, and then the CPU, because its writes are the A25 waiting on its
    // own instruction fetch while the blitter is pure background.  That is the
    // shape MiSTer-Noodles uses -- its blitter "only ever uses bandwidth the
    // reader is not asking for".
    //
    // A round-robin between the CPU and the blitter was tried first and cost
    // the pclk closure: the rotating register sat at the head of the path that
    // picks the request, and on eight seeds of eight pclk fell to 70 to 90 MHz
    // against 100, where the same design without a third client closed.  The
    // priority is static instead, so nothing rotates into the mux selection.
    // The blitter's valid is taken through a flop first.  Raw, it came from a
    // register across the die into the chain that decides c_ready and so the
    // CPU's address register enable: on seed 8 of the sweep that chain was
    // 13.59 ns, of which 6.9 ns was route, ending at 73.6 MHz.  Registered,
    // the grant sees a local flop.  It costs the blitter a PCLK of latency on
    // a request it was going to be refused anyway in that cycle.
    // The payload is registered too, which entry 74 measured as unnecessary and
    // entry 81's census showed was not.  The blitter does hold its request until
    // it sees b_ready, so the values are stable while b_valid is up -- but the
    // blitter's own payload registers load on `!d_valid || d_ready`, so b_ready
    // is combinationally upstream of them, and the flop that takes the blitter's
    // address in this module had `blit.d_we` logic on its clock enable.  That is
    // one combinational cycle out of this module, through the blitter's request
    // registers, and back into it: the pclk critical path of entry 81's bl18
    // sweep started at v_slot, crossed into blit.d_we, ran an ALU carry chain and
    // ended at b_addr[12].D, 11.3 ns with 6.3 of it route and 2.2 of that route
    // crossing the same band twice.  Capturing the payload here while the request
    // is not granted puts flops on this side of that loop, and the capture is
    // exact: b_valid_q rises a cycle after b_valid and the blitter holds the
    // request until it is taken, so what is captured is the request that will be.
    reg  b_valid_q = 1'b0;
    reg  b_we_q = 1'b0;
    reg  [24:0]  b_addr_q = 25'd0;
    reg  [255:0] b_wdata_q = 256'd0;
    reg  [31:0]  b_wmask_q = 32'd0;
    wire c_first = c_valid && !v_slot;
    wire b_grant = b_valid_q && !c_valid && !v_slot;
    // A one-entry skid: the blitter holds its request until it sees b_ready, so
    // the flop takes a new one whenever the old one has been granted.  The
    // payload is captured on the same condition, and deliberately not on the
    // grant: while a request is granted the blitter may already be loading the
    // next one, and the copy that is about to be taken must not follow it.
    always @(posedge pclk) begin
        b_valid_q <= (b_valid_q || b_valid) && !b_grant;
        if (!b_grant) begin
            b_we_q    <= b_we;
            b_addr_q  <= b_addr;
            b_wdata_q <= b_wdata;
            b_wmask_q <= b_wmask;
        end
        if (rst) begin
            b_valid_q <= 1'b0;
            b_we_q    <= 1'b0;
            b_addr_q  <= 25'd0;
            b_wdata_q <= 256'd0;
            b_wmask_q <= 32'd0;
        end
    end

    assign v_ready = !v_slot;
    assign c_ready = load && !v_slot && c_first;
    assign b_ready = load && b_grant;
`ifndef SYNTHESIS
    wire loaded = load_m && (v_slot || c_valid || b_valid_q);   // the invariant's, below
`endif

    always @(posedge pclk) begin
        if (load_m && (v_slot || c_valid || b_valid_q)) begin
            x_valid <= 1'b1;
            x_vid <= v_slot;
            x_blt <= !v_slot && !c_first;
            x_we <= v_slot ? 1'b0 : (c_first ? c_we : b_we_q);
            x_addr <= v_slot ? v_slot_addr : (c_first ? c_addr : b_addr_q);
            x_wdata <= c_first ? c_wdata : b_wdata_q;
            x_wmask <= c_first ? c_wmask : b_wmask_q;
            if (v_slot)
                v_slot <= 1'b0;
        end
        if (x_valid && x_ready)
            x_valid <= 1'b0;
        if (v_valid && !v_slot) begin
            v_slot <= 1'b1;
            v_slot_addr <= v_addr;
        end
        if (rst) begin
            x_valid <= 1'b0;
            v_slot <= 1'b0;
            x_blt <= 1'b0;
        end
    end

    // whose each read is: pushed as the controller takes a read, popped as
    // its word returns
    localparam integer TAGS = 1 << TAG_LOG2;
    // One owner per read, two bits: 01 the video, 10 the CPU, 11 the blitter.
    // It was one bit while there were two clients; a third needs the second.
    localparam [1:0] OW_VID = 2'b01, OW_CPU = 2'b10, OW_BLT = 2'b11,
                     OW_NONE = 2'b00;    // an empty or stale entry: matches none
    reg [2*TAGS-1:0]   tag = {(2*TAGS){1'b0}};
    reg [TAG_LOG2-1:0] t_w = 0, t_r = 0;
    wire push = x_valid && x_ready && !x_we;
    // who is being read this cycle, for the tag written with it
    wire [1:0] push_owner = x_vid ? OW_VID : (x_blt ? OW_BLT : OW_CPU);
    // and who the returning word belongs to, as a register.  Read straight out
    // of the array it was one path from t_r through the 32-bit select and its
    // compares into the clients' enables -- 4.04 ns of logic against 6.58 ns of
    // routing over eight hops on seed 1 of entry 78's sweep, the last thing
    // failing pclk once the blitter's own enables were fixed.  The register
    // holds tag[t_r] at every cycle x_rvalid names a word:
    //
    //   t_r@(N-1) + x_rvalid@(N-1) = t_r@N,
    //
    // so the entry the next returning word will use is tag[t_r] or tag[t_r + 1],
    // and which one x_rvalid decides.  Both candidates are read here at indices
    // that depend on registers alone, so the lookahead add and the compare are
    // off the path that x_rvalid arrives on: entry 79 computed t_r + x_rvalid
    // as one signal, which put an adder in front of the array mux and the
    // compare, and that add-and-compare became the worst endpoint at -1.59 ns on
    // seed 4 of its sweep.  Now x_rvalid drives only the 2:1 select at the end.
    // Nothing else about the attribution moves: the rvalids still come up on the
    // x_rvalid cycle and rdata is still taken straight from x_rdata, so no client
    // sees a different read latency.
    wire [TAG_LOG2-1:0] t_r_p1 = t_r + 1'b1;
`ifdef MUT_TAG
    // the tag of the read before this word's, for the bench's planted fault
    wire [1:0] own_lo = tag[2*(t_r    - 1'b1) +: 2];
    wire [1:0] own_hi = tag[2*(t_r_p1 - 1'b1) +: 2];
`else
    wire [1:0] own_lo = tag[2*t_r        +: 2];
    wire [1:0] own_hi = tag[2*t_r_p1     +: 2];
`endif
    wire [1:0] own_mem = x_rvalid ? own_hi : own_lo;
    // A push that lands on the entry being read is not in the array yet -- an
    // empty queue's first read, or the single entry a pop-and-push cycle
    // retires -- so its owner comes from the push instead of from the array.
    // Without this the register would hold the retired entry's owner for the
    // read just queued, which is DDR3-006's fault by another route.  The two
    // hit tests are compares of one register against another, taken here so
    // x_rvalid selects between them rather than feeding either one.
    wire hit_lo = (t_w == t_r);
    wire hit_hi = (t_w == t_r_p1);
    wire push_on_read = push && (x_rvalid ? hit_hi : hit_lo);
    wire [1:0] ret_owner_nx =
        push_on_read ? push_owner : own_mem;
    reg  [1:0] ret_owner = OW_NONE;
    always @(posedge pclk) begin
        v_rvalid <= 1'b0;
        c_rvalid <= 1'b0;
        b_rvalid <= 1'b0;
        rdata <= x_rdata;
        if (push) begin
            tag[2*t_w +: 2] <= push_owner;
            t_w <= t_w + 1'b1;
        end
        if (x_rvalid) begin
            v_rvalid <= (ret_owner == OW_VID);
            c_rvalid <= (ret_owner == OW_CPU);
            b_rvalid <= (ret_owner == OW_BLT);
            t_r <= t_r + 1'b1;
        end
        ret_owner <= ret_owner_nx;
        if (rst) begin
            t_w <= 0;
            t_r <= 0;
            ret_owner <= OW_NONE;
            v_rvalid <= 1'b0;
            c_rvalid <= 1'b0;
            b_rvalid <= 1'b0;
        end
    end

    reg  [5:0] c_fl = 6'd0, v_fl = 6'd0, b_fl = 6'd0;
    reg        c_err = 1'b0, v_err = 1'b0, b_err = 1'b0;
    wire [1:0] r_own = ret_owner;
    wire       r_vid = (r_own == OW_VID), r_blt = (r_own == OW_BLT);
    // The counts' increments are registered first.  In front of the adders the
    // tag read (tag[t_r], a 32-bit select by a counter) and the push's x_ready
    // term were 2.8 ns over 100 MHz on ten seeds of twelve, and the counts are
    // the STALL report's diagnostics, not the datapath: they are one PCLK late
    // and identical once settled.  c_err and v_err read the count as it stands
    // before this cycle's change, which is the count the word returned into.
    reg        c_inc = 1'b0, c_dec = 1'b0, v_inc = 1'b0, v_dec = 1'b0;
    reg        b_inc = 1'b0, b_dec = 1'b0;
    always @(posedge pclk) begin
        c_inc <= push && !x_vid && !x_blt;
        v_inc <= push && x_vid;
        b_inc <= push && !x_vid && x_blt;
        c_dec <= x_rvalid && !r_vid && !r_blt;
        v_dec <= x_rvalid && r_vid;
        b_dec <= x_rvalid && r_blt;
        c_fl <= c_fl + c_inc - c_dec;
        v_fl <= v_fl + v_inc - v_dec;
        b_fl <= b_fl + b_inc - b_dec;
`ifndef SYNTHESIS
        if (c_dec && c_fl == 6'd0 && !c_err)
            $display("  c_err at %0t: a CPU word returned with none outstanding (r_own=%b x_blt=%b x_vid=%b)",
                     $time, r_own, x_blt, x_vid);
`endif
        if (c_dec && c_fl == 6'd0) c_err <= 1'b1;
        if (v_dec && v_fl == 6'd0) v_err <= 1'b1;
        if (b_dec && b_fl == 6'd0) b_err <= 1'b1;
        if (rst) begin
            c_fl <= 6'd0;
            v_fl <= 6'd0;
            b_fl <= 6'd0;
            c_inc <= 1'b0;
            c_dec <= 1'b0;
            v_inc <= 1'b0;
            v_dec <= 1'b0;
            c_err <= 1'b0;
            v_err <= 1'b0;
            b_err <= 1'b0;
        end
    end
`ifndef SYNTHESIS
    // A held request lives until the controller takes it, and nothing is
    // loaded while one is held.  The first clause fails MUT_LOAD, which
    // reloads the register in the cycle the old request retires and so loses
    // the new one; the second fails a register cleared while the controller
    // was not ready.  Neither can be true of the real logic, where the load
    // needs an empty register and the clear needs x_ready.
    reg held = 1'b0;
    always @(posedge pclk) begin
        if (!rst && loaded && x_valid && x_ready)
            $display("FAIL  ddr3_arb: a request was loaded in the cycle it was taken");
        held <= !rst && x_valid && !x_ready;
        if (!rst && held && !x_valid)
            $display("FAIL  ddr3_arb: a held request was dropped before it was taken");
        if ((!rst && loaded && x_valid && x_ready) || (!rst && held && !x_valid))
            $finish;
    end
`endif
    assign dbg = {b_err, c_err, v_err, x_blt, x_vid, v_slot, x_valid, x_ready,
                  c_fl, v_fl, t_w, t_r};

`ifndef SYNTHESIS
    integer open_reads = 0;
    always @(posedge pclk) begin
        if (rst)
            open_reads = 0;
        else begin
            open_reads = open_reads + push - x_rvalid;
            if (open_reads < 0)
                $fatal(1, "ddr3_arb: a word returned with no read open");
            if (open_reads >= TAGS)
                $fatal(1, "ddr3_arb: more reads in flight than tags");
        end
    end
`endif
endmodule

`default_nettype wire
