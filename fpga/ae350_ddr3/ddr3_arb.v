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
// ddr3_ctl returns reads in the order it took them, so a FIFO of one bit per
// read taken says whose each returning word is.  It must hold every read the
// controller can have in flight; TAGS is far above the controller's FIFO,
// nxt, cur and the PHY's latency, and the simulation stops if it is ever
// exceeded or a word returns with no read open.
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

    // The blitter runs on its own clock, bclk, because putting it in the pclk
    // cone failed to close on every placement of five sweeps (core-log entries
    // 73 and 74).  Both directions cross through Gray-pointer queues, one each
    // way: a request and a returned word per clock, with no round trip and no
    // shared level to get out of step.  The b_ side is bclk, the rest pclk.
    input  wire          bclk,
    input  wire          b_push,          // bclk: a request, taken unless b_full
    input  wire          b_we,            // bclk: with b_push
    input  wire [24:0]   b_addr,          // bclk: likewise
    input  wire [255:0]  b_wdata,         // bclk: likewise
    input  wire [31:0]   b_wmask,         // bclk: likewise
    output wire          b_full,          // bclk: no room for b_push
    output wire [255:0]  b_rdata,         // bclk: the head of the return queue
    output wire          b_rvalid,        // bclk: ...and there is one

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
    // The blitter's side of the mux used to be a valid bit taken through a
    // flop, because raw it came from a register across the die into the chain
    // that decides c_ready and so the CPU's address register enable: on seed 8
    // of that sweep the chain was 13.59 ns, of which 6.9 ns was route, ending
    // at 73.6 MHz.  It is now a queue's empty flag instead, which is a local
    // flop by construction, and the payload comes out of the queue's own RAM.
    // ---- the blitter's requests, across bclk -> pclk ---------------------
    // A Gray-pointer queue, like the returns below and like ahb_ddr3's own
    // crossing.  A four-phase handshake was tried here twice and failed twice:
    // it deadlocked when each side waited for the other to lower its signal,
    // and once the blitter lowered its request on acknowledgement, the
    // acknowledgement level outlived it, so a request presented again in the
    // next clock was taken a second time -- four reads in, one at the
    // controller.  A queue has no such window, and it also removes the round
    // trip, so the blitter can offer a request every clock.
    //
    // The payload goes in whole: 314 bits, one request.  It is a queue and not
    // a capture register, so nothing is duplicated per side.
    localparam integer BQ_W = 314;
    wire          rq_we;                 // bclk -> pclk, the RAM's write port
    wire [1:0]    rq_waddr;
    wire [BQ_W-1:0] rq_wdata;
    wire [2:0]    rq_wgray, rq_rgray;
    wire          rq_empty;              // pclk
    wire [BQ_W-1:0] rq_head;
    wire          rq_room;               // bclk: room for a push decided now

    // The queue's read side does not feed the arbiter's mux directly.  It feeds
    // a one-entry holding register, and the mux reads that.  Taken straight off
    // the RAM, the queue's output reached x_we, and through it `push`, the tag
    // write and the three counts' decrements: on the first sweep with it wired
    // that way pclk fell from 100.98 to 70.53, 71.00 and 74.01 MHz on three
    // seeds, with the critical path running from arb.tag through the decrement
    // chain.  The holding register puts a flop between the RAM and the mux,
    // which is the shape that closed before the blitter had a clock of its own
    // (entry 74's one-entry skid), while the queue keeps the freedom from the
    // round trip that the handshakes never had.
    reg  b_valid_q = 1'b0;               // pclk: a request is held for the arbiter
    reg  b_we_h = 1'b0;
    reg  [24:0]  b_addr_h = 25'd0;
    reg  [255:0] b_wdata_h = 256'd0;
    reg  [31:0]  b_wmask_h = 32'd0;
    wire b_grant  = b_valid_q && !c_valid && !v_slot;   // the mux would choose it
    // ...but it is only consumed when x_ can take it.  Clearing the holding
    // register on b_grant alone lost the request whenever x_ was busy, which
    // the bench would see as a copy that never completes.
    wire b_load   = load_m && b_grant;
    // Refill in the same clock the holding register empties, or it accepts one
    // request every other clock.  `b_load` is in it for that; without it the
    // register goes empty first and only refills the clock after, halving the
    // rate the queue was added to keep.
    wire rq_pop   = (b_load || !b_valid_q) && !rq_empty;

    xfifo_w #(.W(BQ_W), .LOG2(2), .LEAD(1)) rq_w (
        // The blitter holds b_push up until the queue takes it, so the push
        // is qualified here: an unqualified one went in every clock the flag
        // was high and overran the queue, which its own check caught.
        .clk(bclk), .rst(rst), .push(b_push && rq_room),
        .din({b_wmask, b_wdata, b_addr, b_we}),
        .full(), .room(rq_room),
        .q_we(rq_we), .q_waddr(rq_waddr), .q_wdata(rq_wdata),
        .q_wgray(rq_wgray), .q_rgray(rq_rgray));

    xfifo_r #(.W(BQ_W), .LOG2(2)) rq_r (
        .wclk(bclk), .q_we(rq_we), .q_waddr(rq_waddr),
        .q_wdata(rq_wdata), .q_wgray(rq_wgray),
        .clk(pclk), .rst(rst),
        .empty(rq_empty), .head(rq_head), .pop(rq_pop), .q_rgray(rq_rgray));

    always @(posedge pclk) begin
        if (rst) begin
            b_valid_q <= 1'b0;
            b_we_h    <= 1'b0;
        end else if (rq_pop) begin
            b_valid_q <= 1'b1;
            {b_wmask_h, b_wdata_h, b_addr_h, b_we_h} <= rq_head;
        end else if (b_load) begin
            b_valid_q <= 1'b0;           // loaded into x_ this clock
        end
    end

    wire c_first = c_valid && !v_slot;
    // room, not full: full is registered and lags the pointer by a clock, which
    // is right for a writer that decides several clocks ahead.  This one pushes
    // the clock it sees the flag, so it needs the flag that is safe for that --
    // the queue's own check caught the difference.
    assign b_full = !rq_room;

    assign v_ready = !v_slot;
    assign c_ready = load && !v_slot && c_first;
`ifndef SYNTHESIS
    wire loaded = load_m && (v_slot || c_valid || b_valid_q);   // the invariant's, below
`endif

    always @(posedge pclk) begin
        if (load_m && (v_slot || c_valid || b_valid_q)) begin
            x_valid <= 1'b1;
            x_vid <= v_slot;
            x_blt <= !v_slot && !c_first;
            x_we <= v_slot ? 1'b0 : (c_first ? c_we : b_we_h);
            x_addr <= v_slot ? v_slot_addr : (c_first ? c_addr : b_addr_h);
            x_wdata <= c_first ? c_wdata : b_wdata_h;
            x_wmask <= c_first ? c_wmask : b_wmask_h;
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
    localparam [1:0] OW_VID = 2'b01, OW_CPU = 2'b10, OW_BLT = 2'b11;
    reg [2*TAGS-1:0]   tag = {(2*TAGS){1'b0}};
    reg [TAG_LOG2-1:0] t_w = 0, t_r = 0;
    wire push = x_valid && x_ready && !x_we;
    // who is being read this cycle, for the tag written with it
    wire [1:0] push_owner = x_vid ? OW_VID : (x_blt ? OW_BLT : OW_CPU);
    // and who the returning word belongs to
`ifdef MUT_TAG
    wire [1:0] ret_owner = tag[2*(t_r - 1'b1) +: 2];    // the tag before this word's
`else
    wire [1:0] ret_owner = tag[2*t_r +: 2];
`endif

    wire          bq_we;
    wire [1:0]    bq_waddr;
    wire [255:0]  bq_wdata;
    wire [2:0]    bq_wgray, bq_rgray;
    wire          bq_empty;
    wire [255:0]  bq_head;
    wire          bq_full;               // not read: the bound above holds
    wire          rb_push = x_rvalid && (ret_owner == OW_BLT);

    xfifo_w #(.W(256), .LOG2(2), .LEAD(1)) bq_w (
        .clk(pclk), .rst(rst), .push(rb_push), .din(x_rdata),
        .full(bq_full), .room(),
        .q_we(bq_we), .q_waddr(bq_waddr), .q_wdata(bq_wdata),
        .q_wgray(bq_wgray), .q_rgray(bq_rgray));

    // The reader is the blitter, and it always has room: blit_stream's own
    // `room` invariant guarantees a free slot for every word it may have
    // outstanding, so it takes one whenever there is one.
    xfifo_r #(.W(256), .LOG2(2)) bq_r (
        .wclk(pclk), .q_we(bq_we), .q_waddr(bq_waddr),
        .q_wdata(bq_wdata), .q_wgray(bq_wgray),
        .clk(bclk), .rst(rst),
        .empty(bq_empty), .head(bq_head), .pop(b_rvalid), .q_rgray(bq_rgray));

    assign b_rvalid = !bq_empty;
    assign b_rdata  = bq_head;

    always @(posedge pclk) begin
        v_rvalid <= 1'b0;
        c_rvalid <= 1'b0;
        rdata <= x_rdata;
        if (push) begin
            tag[2*t_w +: 2] <= push_owner;
            t_w <= t_w + 1'b1;
        end
        if (x_rvalid) begin
            v_rvalid <= (ret_owner == OW_VID);
            c_rvalid <= (ret_owner == OW_CPU);
            t_r <= t_r + 1'b1;
        end
        if (rst) begin
            t_w <= 0;
            t_r <= 0;
            v_rvalid <= 1'b0;
            c_rvalid <= 1'b0;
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
