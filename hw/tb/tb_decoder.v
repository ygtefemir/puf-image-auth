`timescale 1ns/1ps
module tb_decoder;
	reg [11:0] tb_sel;
	wire [4095:0] tb_out;
	
	decoder #(
		.N(12)
	) dut (
		.sel(tb_sel),
		.out(tb_out)
	);
	
	initial begin
		tb_sel = 0;
		#1
		if(tb_out == 2**0) $display("OK 0"); else $display("FAIL 0");
		#10
		tb_sel = 5;
		#1
		if(tb_out == 2**5) $display("OK 1"); else $display("FAIL 1");
		#5
		tb_sel = 100;
		#1
		if(tb_out == 2**100) $display("OK 2"); else $display("FAIL 2");
		#5
		tb_sel = 1000;
		#1
		if(tb_out == 2**1000) $display("OK 3"); else $display("FAIL 3");
		#5
		tb_sel = 2**12-1;
		#1
		if(tb_out == 2**(2**12-1)) $display("OK 4"); else $display("FAIL 4");
		#5	
		$finish;
	end
endmodule