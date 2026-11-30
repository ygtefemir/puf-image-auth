`timescale 1ns/1ps
`default_nettype none
// N adet RO. Yalnız seçili RO çalışır (en=1 iken), diğerleri durur.
// Seçili RO'nun çıkışı ro_out'a gelir (ortak sayaca saat olur).
module ro_array #(
    parameter N  = 64,
    parameter SW = 6            // sel genişliği, 2^SW >= N
)(
    input  wire          en,    // ro_ctrl'den (COUNT durumunda 1)
    input  wire [SW-1:0] sel,   // Nios'tan, yalnız IDLE'da değişir
    output wire          ro_out
);
    (* keep *)wire [N-1:0] ro_en;         // her RO'nun AND girişi
    wire [N-1:0] ro_o;          // her RO'nun çıkışı

    // Decoder: en=1 ise sadece sel'inci bit 1
    assign ro_en = en ? ({{(N-1){1'b0}}, 1'b1} << sel) : {N{1'b0}};

    genvar i;
    generate
        for (i = 0; i < N; i = i + 1) begin : g_ro
            ro u_ro (
                .en  (ro_en[i]),
                .out (ro_o[i])
            );
        end
    endgenerate

    assign ro_out = ro_o[sel];
endmodule
`default_nettype wire
