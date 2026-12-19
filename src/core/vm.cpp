#include "branchlab/vm.h"

namespace branchlab {
namespace {

bool aligned_in_range(const VmState& s, std::uint32_t addr) {
  return addr % 4 == 0 &&
         static_cast<std::uint64_t>(addr) + 4 <= s.mem.size();
}

std::uint32_t load32(const VmState& s, std::uint32_t a) {
  return static_cast<std::uint32_t>(s.mem[a]) |
         (static_cast<std::uint32_t>(s.mem[a + 1]) << 8) |
         (static_cast<std::uint32_t>(s.mem[a + 2]) << 16) |
         (static_cast<std::uint32_t>(s.mem[a + 3]) << 24);
}

void store32(VmState& s, std::uint32_t a, std::uint32_t v) {
  s.mem[a] = static_cast<std::uint8_t>(v);
  s.mem[a + 1] = static_cast<std::uint8_t>(v >> 8);
  s.mem[a + 2] = static_cast<std::uint8_t>(v >> 16);
  s.mem[a + 3] = static_cast<std::uint8_t>(v >> 24);
}

}  // namespace

Stop run(const Program& program, VmState& s, std::uint64_t budget) {
  if (s.fault != Fault::None) return Stop::Fault;
  if (s.halted) return Stop::Halted;
  if (s.choice_count != 0) return Stop::Choice;

  auto fail = [&s](Fault f) {
    s.fault = f;
    return Stop::Fault;
  };

  for (std::uint64_t n = 0; n < budget; ++n) {
    if (s.pc >= program.code.size()) return fail(Fault::PcOutOfRange);
    const Instr& in = program.code[s.pc];
    if (static_cast<unsigned>(in.rd | in.rs1 | in.rs2) >= kNumRegisters)
      return fail(Fault::InvalidInstruction);

    auto& r = s.r;
    switch (in.op) {
      case Opcode::Halt:
        s.halted = true;
        ++s.steps;
        return Stop::Halted;
      case Opcode::Mov:
        r[in.rd] = r[in.rs1];
        ++s.pc;
        break;
      case Opcode::MovI:
        r[in.rd] = in.imm;
        ++s.pc;
        break;
      case Opcode::Add:
        r[in.rd] = r[in.rs1] + r[in.rs2];
        ++s.pc;
        break;
      case Opcode::Sub:
        r[in.rd] = r[in.rs1] - r[in.rs2];
        ++s.pc;
        break;
      case Opcode::Mul:
        r[in.rd] = r[in.rs1] * r[in.rs2];
        ++s.pc;
        break;
      case Opcode::Div:
        if (r[in.rs2] == 0) return fail(Fault::DivByZero);
        r[in.rd] = r[in.rs1] / r[in.rs2];
        ++s.pc;
        break;
      case Opcode::Load: {
        const std::uint32_t a = r[in.rs1] + in.imm;
        if (!aligned_in_range(s, a)) return fail(Fault::MemViolation);
        r[in.rd] = load32(s, a);
        ++s.pc;
        break;
      }
      case Opcode::Store: {
        const std::uint32_t a = r[in.rs1] + in.imm;
        if (!aligned_in_range(s, a)) return fail(Fault::MemViolation);
        store32(s, a, r[in.rs2]);
        ++s.pc;
        break;
      }
      case Opcode::Jmp:
        s.pc = in.imm;
        break;
      case Opcode::Jz:
        s.pc = (r[in.rs1] == 0) ? in.imm : s.pc + 1;
        break;
      case Opcode::Jnz:
        s.pc = (r[in.rs1] != 0) ? in.imm : s.pc + 1;
        break;
      case Opcode::Choose:
        if (in.imm == 0) return fail(Fault::BadChoice);
        s.choice_count = in.imm;
        s.choice_reg = in.rd;
        return Stop::Choice;
      case Opcode::Assert:
        if (r[in.rs1] == 0) return fail(Fault::AssertFailed);
        ++s.pc;
        break;
      default:
        return fail(Fault::InvalidInstruction);
    }
    ++s.steps;
  }
  return Stop::BudgetExhausted;
}

bool provide_choice(VmState& s, std::uint32_t value) {
  if (s.choice_count == 0 || value >= s.choice_count) return false;
  s.r[s.choice_reg] = value;
  s.choice_count = 0;
  ++s.pc;
  ++s.steps;
  return true;
}

}  // namespace branchlab