# Integration into upstream trees
Base commits: cva6/BASE_COMMIT.txt, spike/BASE_COMMIT.txt (+ cva6/core-v-verif_COMMIT.txt)

CVA6: git checkout $(cat BASE_COMMIT.txt) && git apply changes.patch
      then copy cva6/*.sv -> core/cvxif_example/
Spike: git checkout $(cat BASE_COMMIT.txt) && git apply changes.patch
      then copy spike/hd256.h, hd_knn.h -> riscv/insns/
           spike/customext/hd_extension.cc -> customext/
           spike/riscv/hd_extension.cc     -> riscv/
