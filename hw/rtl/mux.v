`timescale 1ns/1ps

module mux #(
	parameter N = 10
)(
	input wire [(2**N)-1:0]	in,
	input wire [N-1:0]	sel,
	output wire out
);

	assign out = in[sel];
endmodule