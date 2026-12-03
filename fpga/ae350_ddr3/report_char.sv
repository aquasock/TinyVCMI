// SPDX-License-Identifier: GPL-3.0-only
`default_nettype none

// One character of the boot ROM's NOBOOT / STALL report, as a pure function of
// the report's index and the line it is printing.
//
// This began inside ae350_sys.sv, where it was the longest bus_clk path in the
// design: selecting one byte from the 109-character report text is a 109-way
// mux, and with the hex fields' variable shifts beside it the path ran from the
// index and the line registers into exts_uart's holding register, the endpoint
// core-log entry 80's census named as soc.regs.hold's D input -- five endpoints
// at -1.96 to -2.49 ns on every seed that failed bus_clk in that sweep, and
// forty-eight at -2.66 ns on entry 79's.
//
// It is its own module for two reasons.  Its output is registered in
// ae350_sys.sv, so the mux no longer reaches the UART's holding register in the
// same clock and the route across the die drops out of that path.  And a pure
// function can be checked exhaustively, which nothing in this project could do
// while it was buried in ae350_sys.sv: no bench can elaborate that module at
// all, because it instantiates the AE350's hard macro and there is no model of
// it.  fpga/ae350_ddr3/tb_report_char.v is the bench this exists to make
// possible.
//
// The report is 111 characters: the text below with each "........" replaced by
// an eight-digit hex field, then CR at index 109 and LF at 110.  A line headed
// STALL replaces the first six characters of that text with "STALL:"; both are
// the same length, so the index arithmetic is shared.
module report_char (
    input  wire [6:0]  index,      // 0 to 110
    input  wire        stall,      // this line is a STALL line
    input  wire [31:0] rom,        // the eight hex fields, latched when a line
    input  wire [31:0] last,       //   begins so a line is printed from one
    input  wire [31:0] ram,        //   snapshot rather than from live counters
    input  wire [31:0] ext,
    input  wire [31:0] raml,
    input  wire [31:0] state,
    input  wire [31:0] e1,
    input  wire [31:0] el,
    output wire [7:0]  data
);
    // Hex fields at characters 11, 25, 38, 51, 65, 77, 89 and 101; CR at 109
    // and LF at 110.
    localparam [8*109-1:0] NOBOOT_TEXT =
        {"NOBOOT ROM=........ LAST=........ RAM=........ EXT=........ ",
         "RAML=........ ST=........ S1=........ SL=........"};
    localparam [8*6-1:0] STALL_TEXT = "STALL:";

    function [7:0] hex_char(input [3:0] value);
        hex_char = (value < 4'd10) ? ("0" + value) : ("a" + value - 4'd10);
    endfunction

    function [7:0] hex_field(input [6:0] index, input [6:0] first,
                             input [31:0] value);
        hex_field = hex_char(value >> (4 * (first + 7'd7 - index)));
    endfunction

    assign data =
        (index >= 7'd11 && index <= 7'd18) ? hex_field(index, 7'd11, rom) :
        (index >= 7'd25 && index <= 7'd32) ? hex_field(index, 7'd25, last) :
        (index >= 7'd38 && index <= 7'd45) ? hex_field(index, 7'd38, ram) :
        (index >= 7'd51 && index <= 7'd58) ? hex_field(index, 7'd51, ext) :
        (index >= 7'd65 && index <= 7'd72) ? hex_field(index, 7'd65, raml) :
        (index >= 7'd77 && index <= 7'd84) ? hex_field(index, 7'd77, state) :
        (index >= 7'd89 && index <= 7'd96) ? hex_field(index, 7'd89, e1) :
        (index >= 7'd101 && index <= 7'd108) ? hex_field(index, 7'd101, el) :
        (index == 7'd109) ? 8'h0d :
        (index == 7'd110) ? 8'h0a :
        (stall && index <= 7'd5) ? STALL_TEXT[8 * (7'd5 - index) +: 8] :
        NOBOOT_TEXT[8 * (7'd108 - index) +: 8];
endmodule

`default_nettype wire
