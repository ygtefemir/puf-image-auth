`timescale 1ns/1ps
module ro #(
	parameter D = 1
)(
	input wire en,
	output wire out
);

(* keep *)wire [5:0] wires;

assign #D wires[0] = en & wires[5];
genvar i;
generate
	for(i=0; i<5;  i = i+1) begin : inv
		assign #D wires[i+1] = ~wires[i];
	end
endgenerate

assign out = wires[5];

endmodule