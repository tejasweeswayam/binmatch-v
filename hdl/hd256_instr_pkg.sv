package hd256_instr_pkg;

  // Instruction opcodes
  typedef enum logic [1:0] {
    ILLEGAL = 2'b00,
    HD256   = 2'b01,   // Hamming distance
    HD_KNN  = 2'b10    // KNN + Lowe's ratio
  } opcode_t;

  typedef struct packed {
    logic accept;
    logic writeback;
    logic [2:0] register_read;
  } issue_resp_t;

  typedef struct packed {
    logic [31:0] instr;
    logic [31:0] mask;
    issue_resp_t resp;
    opcode_t     opcode;
  } copro_issue_resp_t;

  // Number of instructions
  parameter int unsigned NbInstr = 2;

  // Instruction table
  // opcode = 0x0B (custom-0)
  // hd256:  funct3=000, funct7=0000000
  // hd_knn: funct3=001, funct7=0000000
  parameter copro_issue_resp_t CoproInstr[NbInstr] = '{
    '{
      // hd256 rd, rs1, rs2
      // opcode=0x0B, funct3=0x0, funct7=0x00
      instr: 32'b0000000_00000_00000_000_00000_0001011,
      mask:  32'b1111111_00000_00000_111_00000_1111111,
      resp:  '{
        accept:        1'b1,
        writeback:     1'b1,
        register_read: 3'b011  // rs1 + rs2
      },
      opcode: HD256
    },
    '{
      // hd_knn rd, rs1, rs2
      // opcode=0x0B, funct3=0x1, funct7=0x00
      instr: 32'b0000000_00000_00000_001_00000_0001011,
      mask:  32'b1111111_00000_00000_111_00000_1111111,
      resp:  '{
        accept:        1'b1,
        writeback:     1'b1,
        register_read: 3'b111  // rs1 + rs2 + rs3
      },
      opcode: HD_KNN
    }
  };

endpackage
