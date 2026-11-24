`timescale 1ns/1ps
`default_nettype none
// RO dizisi + ortak sayaç. top a bağlanacak
module ro_puf #(
    parameter N          = 64,
    parameter SW         = 6,
    parameter W          = 16,
    parameter WIN_BITS   = 12,
    parameter SETTLE_CYC = 4
)(
    input  wire          clk,       // 50 MHz
    input  wire          rst_n,
    input  wire          start,
    input  wire [SW-1:0] sel,
    output wire          done,
    output wire [W-1:0]  count
);
    wire en, clr, ro_clk;

    ro_ctrl #(.WIN_BITS(WIN_BITS), .SETTLE_CYC(SETTLE_CYC)) u_ctrl (
        .clk(clk), .rst_n(rst_n), .start(start),
        .en(en), .clr(clr), .done(done)
    );

    ro_array #(.N(N), .SW(SW)) u_arr (
        .en(en), .sel(sel), .ro_out(ro_clk)
    );

    counter #(.W(W)) u_cnt (
        .in (ro_clk),
        .clr (clr),
        .en  (1'b1),
        .count   (count)        // çıkış port adın farklıysa düzelt
    );
endmodule
`default_nettype wire
