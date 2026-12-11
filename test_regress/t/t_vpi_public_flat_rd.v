// DESCRIPTION: Verilator: Verilog Test module
//
// This file ONLY is placed under the Creative Commons Public Domain.
// SPDX-FileCopyrightText: 2026 James Fang
// SPDX-License-Identifier: CC0-1.0

module t (
    input logic clk  /*verilator public_flat_rw*/,
    input logic [14:0] din  /*verilator public_flat_rw*/,
    output logic [64:0] dout  /*verilator public_flat_rw*/
);
  logic [14:0] state = 0;
  logic [6:0] memory[3:1];
  always_ff @(posedge clk) begin
    state <= state + din;
    for (int i = 1; i <= 3; ++i) memory[i] <= state[6:0] + 7'(i);
  end
  assign dout = {state, din, 35'h123456789};
  for (genvar g = 0; g < 2; ++g) begin : lane
    logic [6:0] shifted;
    assign shifted = din[6:0] + 7'(g);
  end
endmodule
