#include <gtest/gtest.h>
#include "branchlab/snapshot.h"

using namespace branchlab;

namespace {

Instr mk(Opcode op, unsigned rd = 0, unsigned rs1 = 0, unsigned rs2 = 0,
         std::uint32_t imm = 0) {
  return Instr{op, static_cast<std::uint8_t>(rd), static_cast<std::uint8_t>(rs1),
               static_cast<std::uint8_t>(rs2), imm};
}

constexpr std::uint64_t kBig = 1000000ull;

// Sum of 1..10 (same program as in vm_test.cpp; we will share helpers later).
Program sum_program() {
  return Program{{
      mk(Opcode::MovI, 1, 0, 0, 10), mk(Opcode::MovI, 2, 0, 0, 0),
      mk(Opcode::Add, 2, 2, 1),      mk(Opcode::MovI, 3, 0, 0, 1),
      mk(Opcode::Sub, 1, 1, 3),      mk(Opcode::Jnz, 0, 1, 0, 2),
      mk(Opcode::Halt),
  }};
}

}  // namespace

TEST(Snapshot, EqualStatesHaveEqualHashes) {
  VmState a, b;
  EXPECT_EQ(hash_state(a), hash_state(b));
  Program p = sum_program();
  run(p, a, 7);
  run(p, b, 7);
  EXPECT_EQ(hash_state(a), hash_state(b));
}

TEST(Snapshot, HashCoversEveryField) {
  const VmState base;
  const auto h0 = hash_state(base);
  auto changed = [&](auto mutate) {
    VmState s = base;
    mutate(s);
    return hash_state(s) != h0;
  };
  EXPECT_TRUE(changed([](VmState& s) { s.r[15] = 1; }));
  EXPECT_TRUE(changed([](VmState& s) { s.pc = 1; }));
  EXPECT_TRUE(changed([](VmState& s) { s.steps = 1; }));
  EXPECT_TRUE(changed([](VmState& s) { s.halted = true; }));
  EXPECT_TRUE(changed([](VmState& s) { s.fault = Fault::DivByZero; }));
  EXPECT_TRUE(changed([](VmState& s) { s.choice_count = 1; }));
  EXPECT_TRUE(changed([](VmState& s) { s.choice_reg = 1; }));
  EXPECT_TRUE(changed([](VmState& s) { s.mem.back() = 1; }));
  EXPECT_TRUE(changed([](VmState& s) { s.mem.pop_back(); }));
}

TEST(Snapshot, CaptureRestoreRoundTrip) {
  Program p = sum_program();
  VmState s;
  run(p, s, 10);
  Snapshot snap = capture(p, s);
  VmState restored;
  ASSERT_EQ(restore(p, snap, restored), RestoreError::None);
  EXPECT_EQ(restored, s);
}

TEST(Snapshot, ContinuationMatchesUninterruptedRun) {
  Program p = sum_program();
  VmState whole;
  run(p, whole, kBig);

  VmState s;
  run(p, s, 10);
  Snapshot snap = capture(p, s);
  run(p, s, kBig);  // the original finishes; the snapshot must not change
  EXPECT_EQ(s, whole);

  for (int i = 0; i < 2; ++i) {  // restore twice: identical result both times
    VmState r;
    ASSERT_EQ(restore(p, snap, r), RestoreError::None);
    run(p, r, kBig);
    EXPECT_EQ(r, whole);
  }
}

TEST(Snapshot, SnapshotIsIndependentCopy) {
  Program p = sum_program();
  VmState s;
  run(p, s, 10);
  Snapshot snap = capture(p, s);
  const auto saved = snap.state_hash;
  run(p, s, kBig);
  EXPECT_EQ(hash_state(snap.state), saved);
  EXPECT_NE(hash_state(s), saved);
}

TEST(Snapshot, RestoreRejectsWrongProgram) {
  Program p = sum_program();
  VmState s;
  run(p, s, 10);
  Snapshot snap = capture(p, s);
  Program other{{mk(Opcode::Halt)}};
  VmState r;
  EXPECT_EQ(restore(other, snap, r), RestoreError::ProgramMismatch);
}

TEST(Snapshot, RestoreRejectsCorruptionAndLeavesOutputUntouched) {
  Program p = sum_program();
  VmState s;
  run(p, s, 10);
  Snapshot snap = capture(p, s);

  Snapshot bad = snap;
  bad.state.mem[0] = 0xFF;
  VmState r;
  const VmState untouched;
  EXPECT_EQ(restore(p, bad, r), RestoreError::Corrupt);
  EXPECT_EQ(r, untouched);

  Snapshot old = snap;
  old.version = 99;
  EXPECT_EQ(restore(p, old, r), RestoreError::VersionMismatch);
}

TEST(Snapshot, WorksAtChoicePointAndEachChoiceBranchesCorrectly) {
  Program p{{mk(Opcode::Choose, 1, 0, 0, 3), mk(Opcode::Add, 2, 1, 1),
             mk(Opcode::Halt)}};
  VmState s;
  ASSERT_EQ(run(p, s, kBig), Stop::Choice);
  Snapshot snap = capture(p, s);
  for (std::uint32_t v = 0; v < 3; ++v) {
    VmState r;
    ASSERT_EQ(restore(p, snap, r), RestoreError::None);
    ASSERT_TRUE(provide_choice(r, v));
    ASSERT_EQ(run(p, r, kBig), Stop::Halted);
    EXPECT_EQ(r.r[2], 2 * v);
  }
}