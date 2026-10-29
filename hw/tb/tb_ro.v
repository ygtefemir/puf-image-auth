`timescale 1ns/1ps
module tb_ro;
	reg en_tb;
	wire out_tb;
	
	ro #(.D(1)) dut (
		.en(en_tb),
		.out(out_tb)
		);
	
	initial begin
		en_tb=0;
		#12 //1(D)*6(cycles needed)*2(for distinction)
		en_tb=1;
		#100 //let it ride
		$finish;
	end
endmodule
	