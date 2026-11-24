`timescale 1ns/1ps
`default_nettype none
// ro_ctrl: en tam 2^WIN_BITS çevrim 1 mi, clr 2 çevrim mi, done/start el sıkışması doğru mu?
module tb_ro_ctrl;
    localparam WIN_BITS = 12;
    reg  clk = 0, rst_n = 0, start = 0;
    wire en, clr, done;
    integer en_cyc = 0, clr_cyc = 0, errors = 0;

    ro_ctrl #(.WIN_BITS(WIN_BITS)) dut (
        .clk(clk), .rst_n(rst_n), .start(start),
        .en(en), .clr(clr), .done(done)
    );

    always #10 clk = ~clk;                  // 50 MHz
    always @(posedge clk) begin
        if (en)  en_cyc  = en_cyc + 1;
        if (clr) clr_cyc = clr_cyc + 1;
        if (en && clr) begin errors = errors + 1; $display("HATA: en ve clr ayni anda 1"); end
    end

    task olcum;
        begin
            en_cyc = 0; clr_cyc = 0;
            @(posedge clk) start <= 1;
            wait (done);
            @(posedge clk);
            if (en_cyc  != (1 << WIN_BITS)) begin errors = errors + 1; $display("HATA: en %0d cevrim", en_cyc); end
            if (clr_cyc != 2)              begin errors = errors + 1; $display("HATA: clr %0d cevrim", clr_cyc); end
            repeat (3) @(posedge clk);
            if (!done) begin errors = errors + 1; $display("HATA: start=1 iken done dustu"); end
            start <= 0;
            repeat (3) @(posedge clk);
            if (done)  begin errors = errors + 1; $display("HATA: start=0 sonrasi done hala 1"); end
            $display("olcum: en=%0d cevrim, clr=%0d cevrim", en_cyc, clr_cyc);
        end
    endtask

    initial begin
        repeat (3) @(posedge clk);
        rst_n = 1;
        olcum;
        olcum;                               // art arda ikinci ölçüm de çalışmalı
        if (errors == 0) $display("tb_ro_ctrl: GECTI");
        else             $display("tb_ro_ctrl: %0d HATA", errors);
        $finish;
    end
endmodule
`default_nettype wire
