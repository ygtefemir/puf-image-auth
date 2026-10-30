`timescale 1ns/1ps
module tb_ro_counter;
	localparam D = 1;
	localparam W = 16;
	reg tb_en;
	reg tb_clr;
	wire [W-1:0] tb_count;
	
	ro_counter #(
		.D(D),
		.W(W)
	) dut (
		.en(tb_en),
		.clr(tb_clr),
		.count(tb_count)
	);
	
	initial begin
		tb_en =0;
		tb_clr = 1; //sayaç 0 olsun
		#(D*6) //ro içi değerler hazırlanmalı
		tb_clr = 0;
		tb_en = 1; //counter ve ro döngüsü başlar, 2*6D de bir posedge olur (2*6D*X = X kadar sayar sayaç)
		#(2*6*D*100)
		#1 //yükselen kenarın gelmesi ve sayaç+ro nun kapanması aynı ana denk gelmesin
		tb_en=0;
		#(2*6*D*10) //etki etmemeli
		if(tb_count == 100) $display("OK"); else $display("FAIL");
		$finish;
	end
endmodule
