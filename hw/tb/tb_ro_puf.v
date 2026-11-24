`timescale 1ns/1ps
`default_nettype none
// Tüm blok: birkaç RO'yu seç, ölç, sayıyı yazdır.
// Simülasyonda tüm RO'lar aynı D ile aynı frekansta salınır; burada amaç
// seçim/sayma/el sıkışmanın çalıştığını görmek, frekans dağılımı kartta çıkar.
module tb_ro_puf;
    reg        clk = 0, rst_n = 0, start = 0;
    reg  [5:0] sel = 0;
    wire       done;
    wire [15:0] count;
    integer k;

    ro_puf dut (
        .clk(clk), .rst_n(rst_n), .start(start), .sel(sel),
        .done(done), .count(count)
    );

    always #10 clk = ~clk;

    task olc(input [5:0] s);
        begin
            @(posedge clk) sel <= s;
            @(posedge clk) start <= 1;
            wait (done);
            @(posedge clk);
            $display("RO %0d: count = %0d  (f ~ %0.1f MHz)", s, count, count / 81.92);
            start <= 0;
            wait (!done);
        end
    endtask

    initial begin
        repeat (3) @(posedge clk);
        rst_n = 1;
        olc(0); olc(1); olc(37); olc(63);
        $finish;
    end
endmodule
`default_nettype wire
