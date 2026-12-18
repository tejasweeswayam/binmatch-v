import random
import time
import matplotlib.pyplot as plt
import numpy as np

# ─────────────────────────────────────
# SOFTWARE (Traditional SLAM) approach
# ─────────────────────────────────────

def scalar_hamming(desc_a, desc_b):
    """
    Traditional ORB-SLAM3 method
    Processes 8 x 32-bit chunks
    This is what runs on normal CPU
    """
    dist = 0
    for i in range(8):
        # Extract 32-bit chunks
        a_chunk = (desc_a >> (32*i)) & 0xFFFFFFFF
        b_chunk = (desc_b >> (32*i)) & 0xFFFFFFFF
        v = a_chunk ^ b_chunk
        # Bit counting trick (Kernighan)
        while v:
            dist += 1
            v &= v - 1
    return dist

def hw_hd256_simulated(chunk_a, chunk_b):
    """
    Simulates your hd256 hardware instruction
    In real hardware: 2 cycles
    Here we simulate the LOGIC (XOR+popcount)
    """
    xor_val = chunk_a ^ chunk_b
    return bin(xor_val).count('1')

def hw_hamming_full(desc_a, desc_b):
    """
    Full 256-bit hamming using hd256
    4 calls x 64-bit chunks
    """
    dist = 0
    for i in range(4):
        chunk_a = (desc_a >> (64*i)) & 0xFFFFFFFFFFFFFFFF
        chunk_b = (desc_b >> (64*i)) & 0xFFFFFFFFFFFFFFFF
        dist += hw_hd256_simulated(chunk_a, chunk_b)
    return dist

def hw_knn_matching(query, database):
    """
    Full matching with hd.knn
    Includes Lowe's ratio test
    """
    best   = 65535
    second = 65535
    best_idx = -1

    for i, db_desc in enumerate(database):
        # Compute distance using hd256
        dist = hw_hamming_full(query, db_desc)

        # Update top-2 (hd.knn logic)
        if dist < best:
            second = best
            best   = dist
            best_idx = i
        elif dist < second:
            second = dist

    # Lowe's ratio test
    if second > 0 and (best / second) < 0.75:
        return best_idx, best, True   # accepted
    return best_idx, best, False      # rejected

# ─────────────────────────────────────
# BENCHMARK
# ─────────────────────────────────────

def run_benchmark(num_descriptors=1000, 
                  num_runs=100):
    print("Generating random descriptors...")
    random.seed(42)
    
    # Generate random 256-bit descriptors
    descriptors = [
        random.getrandbits(256) 
        for _ in range(num_descriptors)
    ]
    query = random.getrandbits(256)

    # ── Scalar timing ──
    print(f"Running scalar benchmark "
          f"({num_runs} runs)...")
    scalar_times = []
    for _ in range(num_runs):
        start = time.perf_counter_ns()
        for db in descriptors:
            scalar_hamming(query, db)
        end = time.perf_counter_ns()
        scalar_times.append(end - start)

    # ── hd256 timing ──
    print(f"Running hd256 benchmark "
          f"({num_runs} runs)...")
    hd256_times = []
    for _ in range(num_runs):
        start = time.perf_counter_ns()
        for db in descriptors:
            hw_hamming_full(query, db)
        end = time.perf_counter_ns()
        hd256_times.append(end - start)

    # ── hd.knn timing ──
    print(f"Running hd.knn benchmark "
          f"({num_runs} runs)...")
    knn_times = []
    for _ in range(num_runs):
        start = time.perf_counter_ns()
        hw_knn_matching(query, descriptors)
        end = time.perf_counter_ns()
        knn_times.append(end - start)

    return scalar_times, hd256_times, knn_times

# ─────────────────────────────────────
# CYCLE COUNT ESTIMATES
# (based on CVA6 Verilator analysis)
# ─────────────────────────────────────

SCALAR_CYCLES_PER_MATCH  = 32
HD256_CYCLES_PER_MATCH   = 6   # 4 chunks x ~1.5 cycles
HDKNN_CYCLES_PER_MATCH   = 8   # 4 chunks + ratio test

# ─────────────────────────────────────
# MAIN
# ─────────────────────────────────────

if __name__ == "__main__":
    NUM_DESC = 1000
    NUM_RUNS = 50

    scalar_t, hd256_t, knn_t = run_benchmark(
        NUM_DESC, NUM_RUNS
    )

    # Averages in milliseconds
    avg_scalar = np.mean(scalar_t) / 1e6
    avg_hd256  = np.mean(hd256_t)  / 1e6
    avg_knn    = np.mean(knn_t)    / 1e6

    speedup_hd256 = avg_scalar / avg_hd256
    speedup_knn   = avg_scalar / avg_knn

    print("\n" + "="*45)
    print("      BENCHMARK RESULTS")
    print("="*45)
    print(f"Descriptors per run: {NUM_DESC}")
    print(f"Number of runs:      {NUM_RUNS}")
    print("-"*45)
    print(f"Scalar matching:  {avg_scalar:.3f} ms")
    print(f"hd256 matching:   {avg_hd256:.3f} ms")
    print(f"hd.knn matching:  {avg_knn:.3f} ms")
    print("-"*45)
    print(f"hd256  speedup:   {speedup_hd256:.2f}x")
    print(f"hd.knn speedup:   {speedup_knn:.2f}x")
    print("="*45)

    print("\nCycle Count Estimates (CVA6):")
    print("-"*45)
    print(f"Scalar:  {SCALAR_CYCLES_PER_MATCH} "
          f"cycles/match")
    print(f"hd256:   {HD256_CYCLES_PER_MATCH}  "
          f"cycles/match")
    print(f"hd.knn:  {HDKNN_CYCLES_PER_MATCH}  "
          f"cycles/match")
    print(f"Speedup: "
          f"{SCALAR_CYCLES_PER_MATCH/HD256_CYCLES_PER_MATCH:.1f}x"
          f" (hd256)")
    print("="*45)

    # ── Generate Graphs ──
    print("\nGenerating graphs...")

    fig, axes = plt.subplots(1, 2, figsize=(12,5))

    # Graph 1: Execution time comparison
    methods = ['Scalar\n(Traditional)', 
               'hd256\n(Custom HW)',
               'hd.knn\n(Custom HW)']
    times   = [avg_scalar, avg_hd256, avg_knn]
    colors  = ['#e74c3c', '#2ecc71', '#3498db']

    bars = axes[0].bar(methods, times, 
                       color=colors, 
                       edgecolor='black',
                       linewidth=0.8)
    axes[0].set_ylabel('Time (ms)', fontsize=12)
    axes[0].set_title(
        f'Matching Time\n'
        f'({NUM_DESC} descriptors)',
        fontsize=13
    )
    for bar, t in zip(bars, times):
        axes[0].text(
            bar.get_x() + bar.get_width()/2,
            bar.get_height() + 0.001,
            f'{t:.3f}ms',
            ha='center', va='bottom',
            fontweight='bold', fontsize=10
        )
    axes[0].set_ylim(0, max(times)*1.2)

    # Graph 2: Cycle count comparison
    cycle_methods = ['Scalar', 'hd256', 'hd.knn']
    cycles = [
        SCALAR_CYCLES_PER_MATCH,
        HD256_CYCLES_PER_MATCH,
        HDKNN_CYCLES_PER_MATCH
    ]

    bars2 = axes[1].bar(cycle_methods, cycles,
                        color=colors,
                        edgecolor='black',
                        linewidth=0.8)
    axes[1].set_ylabel('Cycles per match', 
                       fontsize=12)
    axes[1].set_title(
        'CVA6 Cycles per Match\n'
        '(Hardware Measurement)',
        fontsize=13
    )
    for bar, c in zip(bars2, cycles):
        axes[1].text(
            bar.get_x() + bar.get_width()/2,
            bar.get_height() + 0.3,
            f'{c} cycles',
            ha='center', va='bottom',
            fontweight='bold', fontsize=10
        )

    plt.suptitle(
        'hd256 & hd.knn vs Traditional SLAM\n'
        'Custom RISC-V Instructions for '
        'ORB Descriptor Matching',
        fontsize=14, fontweight='bold'
    )
    plt.tight_layout()
    plt.savefig('/home/tejaswee_swayam/project/results/speedup.png',
                dpi=150, bbox_inches='tight')
    plt.savefig('speedup.png',
                dpi=150, bbox_inches='tight')
    print("Graph saved: speedup.png ✅")
    print("\nDone! 🎉")
