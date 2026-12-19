#include <algorithm>
#include <chrono>
#include <cstdio>
#include <vector>

#include "branchlab/vm.h"

using namespace branchlab;

static Instr mk(Opcode op, unsigned rd = 0, unsigned rs1 = 0, unsigned rs2 = 0,
                std::uint32_t imm = 0) {
  return Instr{op, static_cast<std::uint8_t>(rd), static_cast<std::uint8_t>(rs1),
               static_cast<std::uint8_t>(rs2), imm};
}

int main() {
  constexpr std::uint32_t kIters = 25000000;  // 4 instructions per iteration
  Program p{{
      mk(Opcode::MovI, 1, 0, 0, kIters),  // 0
      mk(Opcode::MovI, 2, 0, 0, 0),       // 1
      mk(Opcode::MovI, 3, 0, 0, 1),       // 2
      mk(Opcode::Add, 2, 2, 1),           // 3: loop
      mk(Opcode::Mul, 4, 2, 1),           // 4
      mk(Opcode::Sub, 1, 1, 3),           // 5
      mk(Opcode::Jnz, 0, 1, 0, 3),        // 6
      mk(Opcode::Halt),                   // 7
  }};

#ifdef NDEBUG
  const char* build = "Release";
#else
  const char* build = "Debug (NOT representative)";
#endif
  std::printf("BRANCHLAB vm_bench | build: %s | MSVC %d | single thread\n", build,
              static_cast<int>(_MSC_VER));
  std::printf("workload: add/mul/sub/jnz loop, %u iterations\n", kIters);

  std::vector<double> rates;
  for (int rep = 1; rep <= 5; ++rep) {
    VmState s;
    const auto t0 = std::chrono::steady_clock::now();
    const Stop st = run(p, s, ~0ull);
    const auto t1 = std::chrono::steady_clock::now();
    if (st != Stop::Halted) {
      std::printf("unexpected stop\n");
      return 1;
    }
    const double sec = std::chrono::duration<double>(t1 - t0).count();
    const double rate = static_cast<double>(s.steps) / sec;
    rates.push_back(rate);
    std::printf("run %d: %llu steps in %.3f s = %.1f M instr/s (checksum r2=%u r4=%u)\n",
                rep, static_cast<unsigned long long>(s.steps), sec, rate / 1e6,
                s.r[2], s.r[4]);
  }
  std::sort(rates.begin(), rates.end());
  std::printf("min %.1f | median %.1f | max %.1f  (M instr/s)\n", rates.front() / 1e6,
              rates[rates.size() / 2] / 1e6, rates.back() / 1e6);
  return 0;
}