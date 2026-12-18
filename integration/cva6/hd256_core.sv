module hd256_core (
    input  logic [63:0] chunk_a,
    input  logic [63:0] chunk_b,
    output logic [6:0]  dist_out
);
    logic [63:0] xor_result;
    assign xor_result = chunk_a ^ chunk_b;

    // Popcount tree for 64 bits
    logic [1:0] s1 [0:31];
    logic [2:0] s2 [0:15];
    logic [3:0] s3 [0:7];
    logic [4:0] s4 [0:3];
    logic [5:0] s5 [0:1];
    logic [6:0] s6;

    genvar i;
    generate
        // Stage 1: pairs of bits
        for (i = 0; i < 32; i++) begin
            assign s1[i] = {1'b0, xor_result[2*i]} 
                         + {1'b0, xor_result[2*i+1]};
        end
        // Stage 2
        for (i = 0; i < 16; i++) begin
            assign s2[i] = {1'b0, s1[2*i]} 
                         + {1'b0, s1[2*i+1]};
        end
        // Stage 3
        for (i = 0; i < 8; i++) begin
            assign s3[i] = {1'b0, s2[2*i]} 
                         + {1'b0, s2[2*i+1]};
        end
        // Stage 4
        for (i = 0; i < 4; i++) begin
            assign s4[i] = {1'b0, s3[2*i]} 
                         + {1'b0, s3[2*i+1]};
        end
        // Stage 5
        for (i = 0; i < 2; i++) begin
            assign s5[i] = {1'b0, s4[2*i]} 
                         + {1'b0, s4[2*i+1]};
        end
    endgenerate

    // Final stage
    assign s6 = {1'b0, s5[0]} + {1'b0, s5[1]};
    assign dist_out = s6;

endmodule
