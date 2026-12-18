// BinMatch-V: CVXIF Coprocessor
// hd256 + hd_knn for ORB-SLAM3

module cvxif_hd256_coprocessor #(
  parameter int unsigned XLEN     = 64,
  parameter int unsigned ID_WIDTH = 3
)(
  input  logic clk_i,
  input  logic rst_ni,

  // ── Issue interface (CPU → Coprocessor) ──
  input  logic              issue_valid_i,
  output logic              issue_ready_o,
  input  logic [31:0]       issue_instr_i,
  output logic              issue_accept_o,
  output logic              issue_writeback_o,
  output logic [2:0]        issue_register_read_o,

  // ── Register interface ────────────────────
  input  logic              register_valid_i,
  input  logic [ID_WIDTH-1:0] register_id_i,
  input  logic [XLEN-1:0]   register_rs1_i,
  input  logic [XLEN-1:0]   register_rs2_i,
  input  logic [XLEN-1:0]   register_rs3_i,

  // ── Commit interface (CPU → Coprocessor) ──
  input  logic              commit_valid_i,
  input  logic [ID_WIDTH-1:0] commit_id_i,
  input  logic              commit_kill_i,

  // ── Result interface (Coprocessor → CPU) ──
  output logic              result_valid_o,
  input  logic              result_ready_i,
  output logic [ID_WIDTH-1:0] result_id_o,
  output logic [XLEN-1:0]   result_data_o,
  output logic [4:0]        result_rd_o,
  output logic              result_we_o
);

  // ── Decode instruction ────────────────
  logic [2:0] funct3;
  logic [6:0] opcode;
  logic       is_hd256;
  logic       is_hd_knn;

  assign opcode   = issue_instr_i[6:0];
  assign funct3   = issue_instr_i[14:12];
  assign is_hd256  = (opcode == 7'h0B) && 
                     (funct3 == 3'h0);
  assign is_hd_knn = (opcode == 7'h0B) && 
                     (funct3 == 3'h1);

  // ── Issue response ────────────────────
  assign issue_ready_o       = (state == IDLE);
  assign issue_accept_o      = is_hd256 | is_hd_knn;
  assign issue_writeback_o   = is_hd256 | is_hd_knn;
  assign issue_register_read_o = 
      is_hd_knn ? 3'b111 :  // rs1+rs2+rs3
      is_hd256  ? 3'b011 :  // rs1+rs2
                  3'b000;

  // ── hd256 Core ────────────────────────
  logic [6:0] hd256_dist;
  hd256_core hd256_inst (
    .chunk_a (register_rs1_i),
    .chunk_b (register_rs2_i),
    .dist_out(hd256_dist)
  );

  // ── hd_knn Core ───────────────────────
  logic [6:0]  knn_dist;
  logic [31:0] knn_state_out;
  hd_knn_core hd_knn_inst (
    .chunk_a  (register_rs1_i),
    .chunk_b  (register_rs2_i),
    .state_in (register_rs3_i[31:0]),
    .dist_out (knn_dist),
    .state_out(knn_state_out)
  );

  // ── Pending state machine ─────────────
  // Holds result until commit/kill
  typedef enum logic [1:0] {
    IDLE    = 2'b00,
    PENDING = 2'b01,
    DONE    = 2'b10
  } state_t;

  state_t state;

  logic [XLEN-1:0]    held_result;
  logic [4:0]         held_rd;
  logic [ID_WIDTH-1:0] held_id;
  logic               held_we;

  always_ff @(posedge clk_i or negedge rst_ni) begin
    if(!rst_ni) begin
      state          <= IDLE;
      result_valid_o <= 1'b0;
      held_result    <= '0;
      held_rd        <= '0;
      held_id        <= '0;
      held_we        <= 1'b0;
    end
    else begin
      case(state)

        IDLE: begin
          result_valid_o <= 1'b0;
          if(register_valid_i && issue_accept_o) begin
            held_id <= register_id_i;
            held_rd <= issue_instr_i[11:7];
            held_we <= 1'b1;
            if(is_hd256) begin
              held_result   <= {{(XLEN-7){1'b0}}, hd256_dist};
              result_data_o <= {{(XLEN-7){1'b0}}, hd256_dist};
            end else begin
              held_result   <= {{(XLEN-32){1'b0}}, knn_state_out};
              result_data_o <= {{(XLEN-32){1'b0}}, knn_state_out};
            end
            result_id_o    <= register_id_i;
            result_rd_o    <= issue_instr_i[11:7];
            result_we_o    <= 1'b1;
            result_valid_o <= 1'b1;
            state          <= DONE;
          end
        end

        DONE: begin
          if(result_ready_i) begin
            result_valid_o <= 1'b0;
            state          <= IDLE;
          end
        end

        default: state <= IDLE;

      endcase
    end
  end

endmodule
