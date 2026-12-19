#include <gtest/gtest.h>
#include "branchlab/isa.h"

using namespace branchlab;

TEST(Isa, RoundTripAllOpcodes) {
  for (unsigned op = 0; op <= static_cast<unsigned>(Opcode::Assert); ++op) {
    for (unsigned r = 0; r < kNumRegisters; ++r) {
      for (std::uint32_t imm : {0u, 1u, 0x7FFFFFFFu, 0xFFFFFFFFu}) {
        Instr i{static_cast<Opcode>(op),
                static_cast<std::uint8_t>(r),
                static_cast<std::uint8_t>(15 - r),
                static_cast<std::uint8_t>((r * 7) % 16),
                imm};
        auto d = decode(encode(i));
        ASSERT_TRUE(d.has_value());
        EXPECT_EQ(*d, i);
      }
    }
  }
}

TEST(Isa, FieldPositions) {
  Instr i{Opcode::Add, 1, 2, 3, 0xDEADBEEFu};
  EXPECT_EQ(encode(i), 0xDEADBEEF00032103ull);
}

TEST(Isa, DecodeZeroIsHalt) {
  auto d = decode(0);
  ASSERT_TRUE(d.has_value());
  EXPECT_EQ(*d, Instr{});
}

TEST(Isa, RejectsUnknownOpcode) {
  EXPECT_FALSE(decode(0x0E).has_value());
  EXPECT_FALSE(decode(0xFF).has_value());
}

TEST(Isa, RejectsReservedBits) {
  EXPECT_FALSE(decode(1ull << 20).has_value());
  EXPECT_FALSE(decode(1ull << 31).has_value());
}