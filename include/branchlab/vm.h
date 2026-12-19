#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "branchlab/isa.h"

namespace branchlab {

enum class Fault : std::uint8_t {
  None, InvalidInstruction, DivByZero, MemViolation,
  PcOutOfRange, BadChoice, AssertFailed,
};

enum class Stop : std::uint8_t { Halted, BudgetExhausted, Choice, Fault };

// Immutable code, shareable between many VMs.
struct Program {
  std::vector<Instr> code;
};

struct VmState {
  std::array<std::uint32_t, kNumRegisters> r{};
  std::uint32_t pc = 0;
  std::uint64_t steps = 0;       // completed instructions
  bool halted = false;
  Fault fault = Fault::None;
  std::uint32_t choice_count = 0;  // nonzero while waiting for a choice
  std::uint8_t choice_reg = 0;
  std::vector<std::uint8_t> mem;

  explicit VmState(std::size_t mem_bytes = 65536) : mem(mem_bytes, 0) {}
  friend bool operator==(const VmState&, const VmState&) = default;
};

// Runs up to `budget` instructions. See docs/specs/isa-v0.1.md.
Stop run(const Program& program, VmState& state, std::uint64_t budget);

// Resolves a pending CHOOSE. Returns false if none is pending or value >= count.
bool provide_choice(VmState& state, std::uint32_t value);

}  // namespace branchlab