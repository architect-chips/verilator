// DESCRIPTION: Verilator: Verilog Test module
//
// This file ONLY is placed under the Creative Commons Public Domain.
// SPDX-FileCopyrightText: 2006 Wilson Snyder
// SPDX-License-Identifier: CC0-1.0

// verilog_format: off
`define stop $stop
`define checkh(gotv,expv) do if ((gotv) !== (expv)) begin $write("%%Error: %s:%0d:  got='h%x exp='h%x\n", `__FILE__,`__LINE__, (gotv), (expv)); `stop; end while(0)
// verilog_format: on

module t (
    input clk
);

  mul_by_width #(65) w65 (.clk(clk));
  mul_by_width #(95) w95 (.clk(clk));
  mul_by_width #(129) w129 (.clk(clk));
  mul_by_width #(257) w257 (.clk(clk));
  mul_by_width #(1025) w1025 (.clk(clk));

  integer cyc;
  initial cyc = 0;
  reg [63:0] crc;
  reg [63:0] sum;

  wire [31:0] out1;
  wire [31:0] out2;
  sub sub (
      .in1(crc[15:0]),
      .in2(crc[31:16]),
      .out1(out1),
      .out2
  );

  always @(posedge clk) begin
`ifdef TEST_VERBOSE
    $write("[%0t] cyc==%0d crc=%x sum=%x out=%x %x\n", $time, cyc, crc, sum, out1, out2);
`endif
    cyc <= cyc + 1;
    crc <= {crc[62:0], crc[63] ^ crc[2] ^ crc[0]};
    sum <= {sum[62:0], sum[63] ^ sum[2] ^ sum[0]} ^ {out2, out1};
    if (cyc == 1) begin
      // Setup
      crc <= 64'h00000000_00000097;
      sum <= 64'h0;
    end
    else if (cyc == 90) begin
      if (sum !== 64'he396068aba3898a2) $stop;
    end
    else if (cyc == 91) begin
    end
    else if (cyc == 92) begin
    end
    else if (cyc == 93) begin
    end
    else if (cyc == 94) begin
    end
    else if (cyc == 99) begin
      $write("*-* All Finished *-*\n");
      $finish;
    end
  end

endmodule

module mul_by_width #(
    parameter WIDTH = 65
) (
    input clk
);
  logic [WIDTH-1:0] lhs = '0;
  logic [WIDTH-1:0] rhs = '0;
  integer cyc = 0;
  wire [WIDTH-1:0] product = lhs * rhs;
  wire signed [WIDTH-1:0] signed_product = $signed(lhs) * $signed(rhs);

  function automatic [WIDTH-1:0] shift_add(input [WIDTH-1:0] a, input [WIDTH-1:0] b);
    shift_add = '0;
    for (int bit_index = 0; bit_index < WIDTH; ++bit_index) begin
      if (b[bit_index]) shift_add += a << bit_index;
    end
  endfunction

  always @(posedge clk) begin
    `checkh(product, shift_add(lhs, rhs));
    `checkh(signed_product, shift_add(lhs, rhs));
    cyc <= cyc + 1;
    case (cyc)
      0: begin
        lhs <= '1;
        rhs <= '1;
      end
      1: begin
        lhs <= '1;
        rhs <= WIDTH'(1);
      end
      2: begin
        lhs <= WIDTH'(1) << (WIDTH - 1);
        rhs <= WIDTH'(2);
      end
      3: begin
        lhs <= '0;
        rhs <= '1;
      end
      4: begin
        lhs <= ~WIDTH'(32'h9163a2d);
        rhs <= ~WIDTH'(32'hcb27fa1);
      end
      default: begin
        lhs <= {lhs[WIDTH-2:0], lhs[WIDTH-1] ^ lhs[5] ^ lhs[1] ^ lhs[0]};
        rhs <= {rhs[WIDTH-2:0], rhs[WIDTH-1] ^ rhs[6] ^ rhs[2] ^ rhs[0]};
      end
    endcase
  end
endmodule

module sub (  /*AUTOARG*/
    // Outputs
    out1,
    out2,
    // Inputs
    in1,
    in2
);

  input [15:0] in1;
  input [15:0] in2;
  output reg signed [31:0] out1;
  output reg unsigned [31:0] out2;

  always @* begin
    // verilator lint_off WIDTH
    out1 = $signed(in1) * $signed(in2);
    out2 = $unsigned(in1) * $unsigned(in2);
    // verilator lint_on WIDTH
  end

endmodule
