`timescale 1ns/1ps
module counter#(
		parameter W = 16 //11 is bare required minimum (12 bits) -> 4095 (~4000 is to be seen max)
	)(
		input wire in, //ro output
		input wire clr,
		input wire en,
		output wire [W-1:0] count
	);
	
	reg [W-1:0] out_reg;
	
	always@(posedge in or posedge clr) begin
		if (clr) out_reg <= 0;
		else if (en) out_reg <= out_reg +1;
	end
	
	assign count = out_reg;
endmodule