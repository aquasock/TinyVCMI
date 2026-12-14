// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// fpga/ae350_ddr3/report_char.sv against the report's own text, every one of
// its 111 characters, for a boot line and a STALL line.
//
// This bench exists because nothing in this project could check the report
// before: it lived inside ae350_sys.sv, which instantiates the AE350's hard
// macro and cannot be elaborated by any simulation here, so the character
// function was measured only where it failed timing.  The expected text is
// built independently of the module -- a literal for the skeleton and direct
// nibble extraction for the hex fields, not the barrel shift the module uses --
// so an error in either one shows up as a mismatch rather than cancelling out.
`timescale 1ns/1ps

module tb_report_char;
    localparam [8*109-1:0] TXT =
        {"NOBOOT ROM=........ LAST=........ RAM=........ EXT=........ ",
         "RAML=........ ST=........ S1=........ SL=........"};
    localparam [8*6-1:0] STALLTXT = "STALL:";

    reg  [6:0]  index = 7'd0;
    reg         stall = 1'b0;
    reg  [31:0] rom = 32'h12345678, last = 32'h9abcdef0, ram = 32'hdeadbeef,
                ext = 32'h0f0f0f0f, raml = 32'h11111111, state = 32'h22222222,
                e1 = 32'h33333333, el = 32'h44444444;
    wire [7:0]  data, pdata;
    reg         clk = 1'b0;
    always #5 clk = ~clk;
    report_char_pipe pipe (
        .clk(clk), .index(index), .stall(stall),
        .rom(rom), .last(last), .ram(ram), .ext(ext),
        .raml(raml), .state(state), .e1(e1), .el(el),
        .data(pdata)
    );

    report_char dut (
        .index(index), .stall(stall),
        .rom(rom), .last(last), .ram(ram), .ext(ext),
        .raml(raml), .state(state), .e1(e1), .el(el),
        .data(data)
    );

    reg [7:0] exp [0:110];
    integer i, k, bad;
    reg [7:0] hexch;
    // where each hex field starts in the line: ROM, LAST, RAM, EXT, RAML, ST,
    // S1, SL
    integer first_idx [0:7];
    initial begin
        first_idx[0] = 11;  first_idx[1] = 25;  first_idx[2] = 38;
        first_idx[3] = 51;  first_idx[4] = 65;  first_idx[5] = 77;
        first_idx[6] = 89;  first_idx[7] = 101;
    end

    // The skeleton with its hex fields, filled here by taking one nibble at a
    // time out of each value.
    task fill_field(input integer first, input [31:0] value);
        integer j;
        begin
            for (j = 0; j < 8; j = j + 1) begin
                hexch = value[4 * (7 - j) +: 4];
                exp[first + j] = (hexch < 8'd10) ? ("0" + hexch)
                                                 : ("a" + hexch - 8'd10);
            end
        end
    endtask

    task build_expected;
        integer j;
        begin
            for (j = 0; j < 109; j = j + 1)
                exp[j] = TXT[8 * (108 - j) +: 8];     // character j of the text
            fill_field(11,  rom);
            fill_field(25,  last);
            fill_field(38,  ram);
            fill_field(51,  ext);
            fill_field(65,  raml);
            fill_field(77,  state);
            fill_field(89,  e1);
            fill_field(101, el);
            exp[109] = 8'h0d;
            exp[110] = 8'h0a;
        end
    endtask

    initial begin
        build_expected();
        bad = 0;

        // ---- a boot line: every character against the golden text ----------
        stall = 1'b0;
        for (i = 0; i <= 110; i = i + 1) begin
            index = i[6:0];
            #1;
            if (data !== exp[i]) begin
                bad = bad + 1;
                $display("FAIL  boot index %0d: got '%c' (%02x) want '%c' (%02x)",
                         i, data, data, exp[i], exp[i]);
            end
        end
        $display("      boot line: 111 characters checked");

        // ---- a STALL line: six characters replaced, the rest identical ------
        stall = 1'b1;
        for (i = 0; i <= 110; i = i + 1) begin
            index = i[6:0];
            #1;
            if (i <= 5) begin
                if (data !== STALLTXT[8 * (5 - i) +: 8]) begin
                    bad = bad + 1;
                    $display("FAIL  stall index %0d: got '%c' want '%c'",
                             i, data, STALLTXT[8 * (5 - i) +: 8]);
                end
            end else if (data !== exp[i]) begin
                bad = bad + 1;
                $display("FAIL  stall index %0d: got '%c' (%02x) want '%c' (%02x)",
                         i, data, data, exp[i], exp[i]);
            end
        end
        $display("      STALL line: 111 characters checked, 6 replaced");

        // ---- the hex fields' shift order, on values that are not palindromes
        // A value whose digits all differ catches a field printed backwards or
        // off by one character, which a repeated-digit pattern would hide.
        rom = 32'h01234567; last = 32'h89abcdef; ram = 32'hfedcba98;
        ext = 32'h13579bdf; raml = 32'h2468ace0; state = 32'h0f1e2d3c;
        e1  = 32'h5a5a3c3c; el = 32'hc001d00d;
        build_expected();
        stall = 1'b0;
        for (k = 0; k < 8; k = k + 1) begin
            for (i = 0; i < 8; i = i + 1) begin
                index = first_idx[k] + i[6:0];   // each field's first character
                #1;
                if (data !== exp[index]) begin
                    bad = bad + 1;
                    $display("FAIL  field %0d char %0d: got '%c' want '%c'",
                             k, i, data, exp[index]);
                end
            end
        end

        // ---- the pipelined copy: three clocks after the index moves, the same
        // character as the function, for every index of both lines
        for (k = 0; k < 2; k = k + 1) begin
            stall = k[0];
            for (i = 0; i <= 110; i = i + 1) begin
                @(negedge clk);
                index = i[6:0];
                repeat (3) @(posedge clk);
                #1;
                if (pdata !== data) begin
                    bad = bad + 1;
                    $display("FAIL  pipe stall %0d index %0d: got %02x want %02x",
                             k, i, pdata, data);
                end
            end
        end
        $display("      pipelined copy: 222 characters checked");

        if (bad == 0)
            $display("PASS  report_char: every character of both lines, fields in order, pipelined too");
        else
            $display("FAIL  report_char: %0d wrong", bad);
        $finish;
    end
endmodule

`default_nettype wire
