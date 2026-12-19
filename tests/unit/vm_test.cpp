#include <gtest/gtest.h>
#include "branchlab/vm.h"

using namespace branchlab;

namespace {

Instr mk(Opcode op, unsigned rd = 0, unsigned rs1 = 0, unsigned rs2 = 0,
         std::uint32_t imm = 0) {
  return Instr{op, static_cast<std::uint8_t>(rd), static_cast<std::uint8_t>(rs1),
               static_cast<std::uint8_t>(rs2), imm};
}

constexpr std::uint64_t kBig = 1000000ull;

// Sum of 1..10 using a loop. Expected r2 == 55, steps == 43.
Program sum_program() {
  return Program{{
      mk(Opcode::MovI, 1, 0, 0, 10),  // 0: counter
      mk(Opcode::MovI, 2, 0, 0, 0),   // 1: sum
      mk(Opcode::Add, 2, 2, 1),       // 2: loop: sum += counter
      mk(Opcode::MovI, 3, 0, 0, 1),   // 3
      mk(Opcode::Sub, 1, 1, 3),       // 4: counter -= 1
      mk(Opcode::Jnz, 0, 1, 0, 2),    // 5: if counter != 0 goto 2
      mk(Opcode::Halt),               // 6
  }};
}

}  // namespace

TEST(Vm, HaltStops) {
  Program p{{mk(Opcode::Halt)}};
  VmState s;
  EXPECT_EQ(run(p, s, kBig), Stop::Halted);
  EXPECT_TRUE(s.halted);
  EXPECT_EQ(s.steps, 1u);
}

TEST(Vm, Arithmetic) {
  Program p{{mk(Opcode::MovI, 1, 0, 0, 7), mk(Opcode::MovI, 2, 0, 0, 5),
             mk(Opcode::Add, 3, 1, 2), mk(Opcode::Sub, 4, 1, 2),
             mk(Opcode::Mul, 5, 1, 2), mk(Opcode::Div, 6, 1, 2),
             mk(Opcode::Halt)}};
  VmState s;
  ASSERT_EQ(run(p, s, kBig), Stop::Halted);
  EXPECT_EQ(s.r[3], 12u);
  EXPECT_EQ(s.r[4], 2u);
  EXPECT_EQ(s.r[5], 35u);
  EXPECT_EQ(s.r[6], 1u);
}

TEST(Vm, WrapAround) {
  Program p{{mk(Opcode::MovI, 1, 0, 0, 0xFFFFFFFFu), mk(Opcode::MovI, 2, 0, 0, 1),
             mk(Opcode::Add, 3, 1, 2), mk(Opcode::Sub, 4, 2, 1),
             mk(Opcode::Mul, 5, 1, 1), mk(Opcode::Halt)}};
  VmState s;
  ASSERT_EQ(run(p, s, kBig), Stop::Halted);
  EXPECT_EQ(s.r[3], 0u);
  EXPECT_EQ(s.r[4], 2u);
  EXPECT_EQ(s.r[5], 1u);
}

TEST(Vm, DivByZeroFaults) {
  Program p{{mk(Opcode::MovI, 1, 0, 0, 1), mk(Opcode::Div, 2, 1, 0)}};
  VmState s;
  EXPECT_EQ(run(p, s, kBig), Stop::Fault);
  EXPECT_EQ(s.fault, Fault::DivByZero);
  EXPECT_EQ(s.pc, 1u);
  EXPECT_EQ(s.steps, 1u);
}

TEST(Vm, StoreLoadRoundTrip) {
  Program p{{mk(Opcode::MovI, 1, 0, 0, 0xCAFEBABEu), mk(Opcode::MovI, 2, 0, 0, 8),
             mk(Opcode::Store, 0, 2, 1, 4), mk(Opcode::Load, 3, 2, 0, 4),
             mk(Opcode::Halt)}};
  VmState s;
  ASSERT_EQ(run(p, s, kBig), Stop::Halted);
  EXPECT_EQ(s.r[3], 0xCAFEBABEu);
  EXPECT_EQ(s.mem[12], 0xBE);  // little-endian
  EXPECT_EQ(s.mem[13], 0xBA);
  EXPECT_EQ(s.mem[14], 0xFE);
  EXPECT_EQ(s.mem[15], 0xCA);
}

TEST(Vm, MemoryViolations) {
  auto fault_for = [](Opcode op, std::uint32_t addr) {
    Program p{{mk(Opcode::MovI, 1, 0, 0, addr), mk(op, 2, 1, 0, 0), mk(Opcode::Halt)}};
    VmState s(16);
    run(p, s, kBig);
    return s.fault;
  };
  EXPECT_EQ(fault_for(Opcode::Load, 16), Fault::MemViolation);   // past the end
  EXPECT_EQ(fault_for(Opcode::Load, 2), Fault::MemViolation);    // misaligned
  EXPECT_EQ(fault_for(Opcode::Store, 16), Fault::MemViolation);
  EXPECT_EQ(fault_for(Opcode::Store, 12), Fault::None);          // last valid word
}

TEST(Vm, LoopSumsOneToTen) {
  Program p = sum_program();
  VmState s;
  ASSERT_EQ(run(p, s, kBig), Stop::Halted);
  EXPECT_EQ(s.r[2], 55u);
  EXPECT_EQ(s.steps, 43u);
}

TEST(Vm, BudgetIsResumable) {
  Program p{{mk(Opcode::Jmp, 0, 0, 0, 0)}};
  VmState s;
  EXPECT_EQ(run(p, s, 100), Stop::BudgetExhausted);
  EXPECT_EQ(s.steps, 100u);
  EXPECT_EQ(run(p, s, 50), Stop::BudgetExhausted);
  EXPECT_EQ(s.steps, 150u);
}

TEST(Vm, PcOutOfRange) {
  Program fall_off{{mk(Opcode::MovI, 1, 0, 0, 1)}};
  VmState a;
  EXPECT_EQ(run(fall_off, a, kBig), Stop::Fault);
  EXPECT_EQ(a.fault, Fault::PcOutOfRange);

  Program wild_jump{{mk(Opcode::Jmp, 0, 0, 0, 99)}};
  VmState b;
  EXPECT_EQ(run(wild_jump, b, kBig), Stop::Fault);
  EXPECT_EQ(b.fault, Fault::PcOutOfRange);
}

TEST(Vm, AssertFailsOnZero) {
  Program ok{{mk(Opcode::MovI, 1, 0, 0, 1), mk(Opcode::Assert, 0, 1), mk(Opcode::Halt)}};
  VmState a;
  EXPECT_EQ(run(ok, a, kBig), Stop::Halted);

  Program bad{{mk(Opcode::Assert, 0, 0)}};  // r0 == 0
  VmState b;
  EXPECT_EQ(run(bad, b, kBig), Stop::Fault);
  EXPECT_EQ(b.fault, Fault::AssertFailed);
}

TEST(Vm, ChooseYieldsAndResumes) {
  Program p{{mk(Opcode::Choose, 1, 0, 0, 3), mk(Opcode::Halt)}};
  VmState s;
  ASSERT_EQ(run(p, s, kBig), Stop::Choice);
  EXPECT_EQ(s.choice_count, 3u);
  EXPECT_EQ(s.pc, 0u);
  EXPECT_EQ(s.steps, 0u);
  EXPECT_EQ(run(p, s, kBig), Stop::Choice);  // still waiting
  EXPECT_FALSE(provide_choice(s, 3));        // out of range
  ASSERT_TRUE(provide_choice(s, 2));
  EXPECT_EQ(s.r[1], 2u);
  EXPECT_EQ(run(p, s, kBig), Stop::Halted);
  EXPECT_EQ(s.steps, 2u);
}

TEST(Vm, ChooseZeroIsFault) {
  Program p{{mk(Opcode::Choose, 1, 0, 0, 0)}};
  VmState s;
  EXPECT_EQ(run(p, s, kBig), Stop::Fault);
  EXPECT_EQ(s.fault, Fault::BadChoice);
}

TEST(Vm, SplitRunMatchesSingleRun) {
  Program p = sum_program();
  VmState whole;
  run(p, whole, kBig);

  VmState split;
  run(p, split, 5);
  run(p, split, kBig);
  EXPECT_EQ(whole, split);
}

TEST(Vm, RejectsBadRegisterIndex) {
  Program p{{Instr{Opcode::Mov, 16, 0, 0, 0}}};
  VmState s;
  EXPECT_EQ(run(p, s, kBig), Stop::Fault);
  EXPECT_EQ(s.fault, Fault::InvalidInstruction);
}
TEST(Vm, MovCopiesRegister) {
  Program p{{mk(Opcode::MovI, 1, 0, 0, 42), mk(Opcode::Mov, 2, 1), mk(Opcode::Halt)}};
  VmState s;
  ASSERT_EQ(run(p, s, kBig), Stop::Halted);
  EXPECT_EQ(s.r[2], 42u);
  EXPECT_EQ(s.r[1], 42u);
}

TEST(Vm, JzBranchesOnlyWhenZero) {
  Program taken{{mk(Opcode::Jz, 0, 1, 0, 2), mk(Opcode::MovI, 2, 0, 0, 99), mk(Opcode::Halt)}};
  VmState a;
  ASSERT_EQ(run(taken, a, kBig), Stop::Halted);
  EXPECT_EQ(a.r[2], 0u);

  Program not_taken{{mk(Opcode::MovI, 1, 0, 0, 5), mk(Opcode::Jz, 0, 1, 0, 3),
                     mk(Opcode::MovI, 2, 0, 0, 99), mk(Opcode::Halt)}};
  VmState b;
  ASSERT_EQ(run(not_taken, b, kBig), Stop::Halted);
  EXPECT_EQ(b.r[2], 99u);
}