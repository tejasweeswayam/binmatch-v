module hd_knn_core (
    input  logic [63:0] chunk_a,
    input  logic [63:0] chunk_b,
    input  logic [31:0] state_in,
    output logic [31:0] state_out,
    output logic [6:0]  dist_out
);
    // Compute Hamming distance
    // using hd256 core
    logic [63:0] xor_result;
    logic [6:0]  new_dist;

    assign xor_result = chunk_a ^ chunk_b;

    // Popcount tree (reuse hd256 logic)
    logic [1:0] s1 [0:31];
    logic [2:0] s2 [0:15];
    logic [3:0] s3 [0:7];
    logic [4:0] s4 [0:3];
    logic [5:0] s5 [0:1];
    logic [6:0] s6;

    genvar i;
    generate
        for (i = 0; i < 32; i++)
            assign s1[i] = {1'b0, xor_result[2*i]}
                         + {1'b0, xor_result[2*i+1]};
        for (i = 0; i < 16; i++)
            assign s2[i] = {1'b0, s1[2*i]}
                         + {1'b0, s1[2*i+1]};
        for (i = 0; i < 8; i++)
            assign s3[i] = {1'b0, s2[2*i]}
                         + {1'b0, s2[2*i+1]};
        for (i = 0; i < 4; i++)
            assign s4[i] = {1'b0, s3[2*i]}
                         + {1'b0, s3[2*i+1]};
        for (i = 0; i < 2; i++)
            assign s5[i] = {1'b0, s4[2*i]}
                         + {1'b0, s4[2*i+1]};
    endgenerate

    assign s6      = {1'b0, s5[0]} + {1'b0, s5[1]};
    assign new_dist = s6;
    assign dist_out = new_dist;

    // Unpack state: best=upper16, second=lower16
    logic [15:0] best_in, second_in;
    logic [15:0] best_out, second_out;

    assign best_in   = state_in[31:16];
    assign second_in = state_in[15:0];

    // Update top-2 nearest distances (feeds Lowe's ratio test, done in SW)
    always_comb begin
        if ({9'b0, new_dist} < best_in) begin
            best_out   = {9'b0, new_dist};
            second_out = best_in;
        end else if ({9'b0, new_dist} < second_in) begin
            best_out   = best_in;
            second_out = {9'b0, new_dist};
        end else begin
            best_out   = best_in;
            second_out = second_in;
        end
    end

    // Pack state output
    assign state_out = {best_out, second_out};

endmodule
