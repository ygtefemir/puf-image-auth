`timescale 1ns/1ps
module tb_counter;
	reg tb_in = 0; //ro output
	reg tb_clr;
	reg tb_en;
	
	wire [15:0] tb_count;
	
	counter #(.W(16)) dut (
		.in(tb_in),
		.clr(tb_clr),
		.en(tb_en),
		.count(tb_count)
	);
	
	always #10 tb_in = ~tb_in; //ro output yerine clk yapısı
	
	initial begin
		tb_clr =0; //init
		tb_en =0;
		#5
		tb_clr=1; //ilk temizle
		#20
		tb_clr=0;
		if(tb_count ==0) $display("OK: clear count : %d", tb_count); else $display("Error: count : %d", tb_count);
		tb_en=1; //sayacı başlat
		#1000
		tb_en=0; //sayma tamam
		//beklenen değer 50 = 1000/(10*2)
		if(tb_count == 50) $display("OK: 50 count : %d", tb_count); else $display("Error: 50 count : %d", tb_count);
		#200
		if(tb_count == 50) $display("OK: 50 count after interval : %d", tb_count); else $display("Error: 50 count after interval : %d", tb_count);
		tb_en=1; 
		#100
		tb_clr=1;
		#1
		if(tb_count ==0) $display("OK: last clear succ : %d", tb_count); else $display("Error: last clear succ : %d", tb_count);
		$finish;
	end
	
endmodule