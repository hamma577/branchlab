# VM baseline: instructions per second

Date: 2026-12-19

## Environment
- CPU: AMD Ryzen 5 5500 (6 cores / 12 threads)
- RAM: 15.9 GB
- OS: Windows 11 Pro
- Compiler: MSVC 19.44 (Visual Studio Build Tools 2022), CMake Release flags (/O2 /DNDEBUG)
- CMake: 4.4.4
- Code: bench/vm_bench.cpp, built from the working tree on top of commit 399f439
- Conditions: normal desktop session (edit this line if you closed other apps)

## Workload
Single VM, single thread. Loop of ADD, MUL, SUB, JNZ for 25,000,000 iterations
(100,000,004 VM instructions per run). Data memory 64 KB (untouched by the loop). 5 runs.

## Raw output

    BRANCHLAB vm_bench | build: Release | MSVC 1944 | single thread
    workload: add/mul/sub/jnz loop, 25000000 iterations
    run 1: 100000004 steps in 0.200 s = 500.2 M instr/s (checksum r2=2487010336 r4=2487010336)
    run 2: 100000004 steps in 0.185 s = 539.6 M instr/s (checksum r2=2487010336 r4=2487010336)
    run 3: 100000004 steps in 0.182 s = 550.9 M instr/s (checksum r2=2487010336 r4=2487010336)
    run 4: 100000004 steps in 0.185 s = 540.2 M instr/s (checksum r2=2487010336 r4=2487010336)
    run 5: 100000004 steps in 0.186 s = 538.7 M instr/s (checksum r2=2487010336 r4=2487010336)
    min 500.2 | median 539.6 | max 550.9  (M instr/s)
    

## Summary
- Median 539.6 M instr/s (about 1.85 ns per VM instruction); min 500.2, max 550.9.
- Correctness check: r2 = 2487010336 equals the sum 1..25,000,000 mod 2^32, computed independently.

## Caveats
- One tiny hot loop with perfectly predictable branches: best case, not typical.
- Only 5 runs; run 1 was the slowest (warm-up).
- No claims about other programs, CPUs or thread counts.