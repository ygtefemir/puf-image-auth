`timescale 1ns/1ps
module decoder #(
	parameter N = 10
)(
	input wire [N-1:0]	sel,
	output wire [(2**N)-1:0]	out
);

	assign out = 1'b1 << sel;
	
endmodule