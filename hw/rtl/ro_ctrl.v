`timescale 1ns/1ps
`default_nettype none
// Ölçme fsm
// IDLE -> CLEAR (2 çevrim, clr=1) -> COUNT (2^WIN_BITS çevrim, en=1)
//      -> SETTLE (SETTLE_CYC çevrim, en=0) -> DONE (done=1, start=0 bekler) -> IDLE
module ro_ctrl #(
    parameter WIN_BITS   = 12,  // pencere = 2^12 = 4096 çevrim = 81,92 mikrosn
    parameter SETTLE_CYC = 4
)(
    input  wire clk,
    input  wire rst_n,
    input  wire start,          // Nios PIO'dan, aynı 50 MHz saatte -> senkronizer gerekmez
    output wire en,
    output wire clr,
    output wire done
);
    localparam [2:0] S_IDLE   = 3'd0,
                     S_CLEAR  = 3'd1,
                     S_COUNT  = 3'd2,
                     S_SETTLE = 3'd3,
                     S_DONE   = 3'd4;

    reg [2:0]          state, next;
    reg [WIN_BITS-1:0] cnt;      // durum içi çevrim sayacı
    reg                en_r, clr_r, done_r;

    wire cnt_last_clear  = (cnt == 1);
    wire cnt_last_count  = (cnt == {WIN_BITS{1'b1}});   // 4095
    wire cnt_last_settle = (cnt == SETTLE_CYC - 1);

    // Sonraki durum (kombinasyonel)
    always @(*) begin
        next = state;
        case (state)
            S_IDLE:   if (start)           next = S_CLEAR;
            S_CLEAR:  if (cnt_last_clear)  next = S_COUNT;
            S_COUNT:  if (cnt_last_count)  next = S_SETTLE;
            S_SETTLE: if (cnt_last_settle) next = S_DONE;
            S_DONE:   if (!start)          next = S_IDLE;
            default:                       next = S_IDLE;
        endcase
    end

    // Durum, sayaç ve çıkışlar (hepsi registerlı -> en'de glitch yok)
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state  <= S_IDLE;
            cnt    <= 0;
            en_r   <= 1'b0;
            clr_r  <= 1'b0;
            done_r <= 1'b0;
        end else begin
            state  <= next;
            cnt    <= (next != state) ? 0 : cnt + 1'b1;
            en_r   <= (next == S_COUNT);
            clr_r  <= (next == S_CLEAR);
            done_r <= (next == S_DONE);
        end
    end

    assign en   = en_r;
    assign clr  = clr_r;
    assign done = done_r;
endmodule
`default_nettype wire
