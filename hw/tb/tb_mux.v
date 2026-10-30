`timescale 1ns/1ps
module tb_mux;
	reg [(2**10)-1:0] tb_in;
	reg [9:0] tb_sel;
	wire tb_out;

	mux #(
		.N(10)
	) dut (
		.in(tb_in),
		.sel(tb_sel),
		.out(tb_out)
	);

	initial begin
		 //tek 1: bit 100
		 tb_in = 1'b1 << 100;
		 tb_sel = 100;  #1 if (tb_out == 1) $display("OK 1"); else $display("FAIL 1");
		 tb_sel = 99;   #1 if (tb_out == 0) $display("OK 2"); else $display("FAIL 2");
		 tb_sel = 101;  #1 if (tb_out == 0) $display("OK 3"); else $display("FAIL 3");

		 //tek 0: bit 100, gerisi 1
		 tb_in = ~(1'b1 << 100);
		 tb_sel = 100;  #1 if (tb_out == 0) $display("OK 4"); else $display("FAIL 4");
		 tb_sel = 99;   #1 if (tb_out == 1) $display("OK 5"); else $display("FAIL 5");

		 //uç değerler
		 tb_in = 1'b1 << 1023;
		 tb_sel = 1023; #1 if (tb_out == 1) $display("OK 6"); else $display("FAIL 6");
		 tb_in = 1'b1;
		 tb_sel = 0;    #1 if (tb_out == 1) $display("OK 7"); else $display("FAIL 7");

		 $finish;
	end
endmodule