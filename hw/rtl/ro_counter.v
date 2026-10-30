`timescale 1ns/1ps

module ro_counter #(
	parameter D = 1, //ro
	parameter W = 16 //counter
)(
	input wire 	en,
	input wire	clr,
	output wire [W-1:0]	count
);
	wire ro_out;
	
	ro#(.D(D)) u_ro (
		.en(en),
		.out(ro_out)
	);
	
	counter#(.W(W)) u_counter (
		.in(ro_out),
		.clr(clr),
		.en(en),
		.count(count)
	);
endmodule
	