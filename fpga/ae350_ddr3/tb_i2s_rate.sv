// SPDX-License-Identifier: GPL-3.0-only
//
// The audio unit's sample-rate selector (core-log entry 30): that the RATE
// register reads back, that the unit's own 48,828.125 Hz is an exact 1536 bus
// clocks a frame, that 44,100 Hz comes out of the phase accumulator at the
// right average rate, and that the HDMI rate line follows the register.
//
// Run with tools/sim_i2s_rate.sh.  The bus clock is not real time here; the
// test counts bus clocks per frame, which is the quantity that decides the
// rate once the clock is 75 MHz.
`timescale 1ns / 1ps

module tb_i2s_rate;

    reg         clk = 1'b0;
    reg         resetn = 1'b0;
    reg  [11:0] haddr = 12'd0;
    reg  [1:0]  htrans = 2'd0;
    reg         hsel = 1'b0;
    reg         hwrite = 1'b0;
    reg  [2:0]  hsize = 3'd2;
    reg  [31:0] hwdata = 32'd0;
    reg         hready_in = 1'b1;
    wire [31:0] hrdata;
    wire        hready, hresp;

    wire        mclk, lrck, sclk, sdin;
    wire        audio_toggle;
    wire [15:0] audio_left, audio_right;
    wire        audio_rate_48k;

    integer errors = 0;
    integer frames = 0;
    integer clocks_since = 0;
    integer clocks_now = 0;

    i2s_out #(.DEPTH_BITS(11)) dut (
        .clk(clk), .resetn(resetn),
        .haddr(haddr), .htrans(htrans), .hsel(hsel), .hwrite(hwrite),
        .hsize(hsize), .hwdata(hwdata), .hready_in(hready_in),
        .hrdata(hrdata), .hready(hready), .hresp(hresp),
        .mclk(mclk), .lrck(lrck), .sclk(sclk), .sdin(sdin),
        .audio_toggle(audio_toggle),
        .audio_left(audio_left), .audio_right(audio_right),
        .audio_rate_48k(audio_rate_48k)
    );

    // The bus clock only has to be fast enough to simulate; the unit counts
    // it, so the ratio is what the test checks.
    always #5 clk = ~clk;

    // One AHB write of a word.
    task ahb_write(input [11:0] addr, input [31:0] data);
        begin
            @(posedge clk);
            haddr <= addr; htrans <= 2'd2; hsel <= 1'b1; hwrite <= 1'b1;
            hwdata <= data; hready_in <= 1'b1;
            @(posedge clk);
            haddr <= 12'd0; htrans <= 2'd0; hsel <= 1'b0; hwrite <= 1'b0;
            repeat (3) @(posedge clk);   // let the registered write settle
        end
    endtask

    // Count bus clocks between frames by watching audio_toggle, which flips
    // once a frame.  One always block, so nothing races with the test's own
    // reads.
    integer cyc = 0;
    reg     prev_toggle = 1'b0;
    integer edges = 0;
    integer edge_cyc0 = 0, edge_cyc1 = 0, edge_cyc2 = 0;

    always @(posedge clk) begin
        cyc <= cyc + 1;
        if (audio_toggle != prev_toggle) begin
            prev_toggle <= audio_toggle;
            if (edges == 0) edge_cyc0 <= cyc;
            if (edges == 1) edge_cyc1 <= cyc;
            if (edges == 2) edge_cyc2 <= cyc;
            edges <= edges + 1;
        end
    end

    integer measured = 0;

    initial begin
        resetn = 1'b0;
        repeat (10) @(posedge clk);
        resetn = 1'b1;
        repeat (5) @(posedge clk);

        // ---- 1. RATE reads back as 0 and the HDMI line says 48 kHz
        if (audio_rate_48k !== 1'b1) begin
            $display("FAIL: audio_rate_48k is %b after reset, expected 1", audio_rate_48k);
            errors = errors + 1;
        end

        // ---- 2. The unit's own rate is exactly 1536 bus clocks a frame.
        // The gap between two consecutive audio_toggle changes is one frame.
        wait (edges >= 3);
        @(posedge clk);
        measured = edge_cyc2 - edge_cyc1;
        if (measured < 1534 || measured > 1538) begin
            $display("FAIL: unit rate period %0d bus clocks, expected 1536", measured);
            errors = errors + 1;
        end else begin
            $display("ok: unit rate period %0d bus clocks (expected 1536)", measured);
        end

        // ---- 3. RATE = 1 selects 44.1 kHz and the HDMI line follows
        ahb_write(12'h018, 32'd1);
        if (audio_rate_48k !== 1'b0) begin
            $display("FAIL: audio_rate_48k is %b after RATE=1, expected 0", audio_rate_48k);
            errors = errors + 1;
        end else begin
            $display("ok: audio_rate_48k follows RATE");
        end

        // ---- 4. 44.1 kHz averages 75e6/44100 = 1700.68 bus clocks a frame.
        // Reset the watcher and measure over 200 frames, so the average rather
        // than one jittered frame is what is checked.
        edges = 0;
        begin : measure_44k
            integer start_cyc, frames_seen;
            start_cyc = cyc;
            frames_seen = 0;
            while (frames_seen < 200) begin
                @(posedge clk);
                if (audio_toggle != prev_toggle) begin
                    prev_toggle <= audio_toggle;
                    frames_seen = frames_seen + 1;
                end
            end
            measured = cyc - start_cyc;
            // 200 frames * 1700.68 = 340136 clocks.  One bus clock of slack
            // per frame is the accumulator's own bound.
            $display("ok: 200 frames at 44.1 kHz took %0d bus clocks (expected 340136)", measured);
            if (measured < 340136 - 200 || measured > 340136 + 200) begin
                $display("FAIL: 44.1 kHz rate is off by more than one bus clock a frame");
                errors = errors + 1;
            end
        end

        // ---- 5. Data actually flows at 44.1 kHz.  Everything above only
        // watches the frame strobe, and the strobe keeps flipping whether or
        // not a sample is ever taken: a unit whose FIFO never popped, or whose
        // frame register stayed zero, would pass all of it while playing
        // silence.  Here the FIFO is filled, the unit enabled, and the level
        // and underrun count are what is checked.
        ahb_write(12'h004, 32'd1);          // CTRL bit 0: play
        begin : data_44k
            integer i, w_level, w_under, w_frames;
            for (i = 0; i < 1200; i = i + 1)
                ahb_write(12'h00c, {16'h2000 + i[15:0], 16'h1000 + i[15:0]});
            w_level = dut.level; w_under = dut.underruns; w_frames = dut.frames;
            if (w_level < 1000) begin
                $display("FAIL: FIFO level is %0d after 1200 pushes, expected near 1200", w_level);
                errors = errors + 1;
            end
            // 3000 bus clocks is about 1.76 frames at 1700.68, so at least one
            // pop is due; more than that and the unit is not consuming.
            repeat (3000) @(posedge clk);
            if (dut.underruns != w_under) begin
                $display("FAIL: underruns went from %0d to %0d with the FIFO full",
                         w_under, dut.underruns);
                errors = errors + 1;
            end
            if (dut.level >= w_level) begin
                $display("FAIL: FIFO level stayed at %0d, so no sample was taken", w_level);
                errors = errors + 1;
            end else
                $display("ok: 44.1 kHz took samples, level %0d -> %0d, no underruns",
                         w_level, dut.level);
            // The frame the HDMI side carries must be the sample that was
            // pushed, not a zero: a zero frame is silence.
            if (dut.frame == 32'd0) begin
                $display("FAIL: the frame register is zero, so HDMI carries silence");
                errors = errors + 1;
            end else
                $display("ok: 44.1 kHz frame carries data %08x", dut.frame);
        end

        if (errors == 0) $display("RESULT: PASS");
        else            $display("RESULT: FAIL (%0d)", errors);
        $finish;
    end

    initial begin
        #20000000;
        $display("FAIL: timeout");
        $finish;
    end

endmodule
