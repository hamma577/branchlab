#pragma once
#include <cstdint>
#include <optional>

namespace branchlab {

inline constexpr unsigned kNumRegisters = 16;

enum class Opcode : std::uint8_t {
  Halt = 0x00, Mov = 0x01, MovI = 0x02, Add = 0x03, Sub = 0x04,
  Mul = 0x05, Div = 0x06, Load = 0x07, Store = 0x08, Jmp = 0x09,
  Jz = 0x0A, Jnz = 0x0B, Choose = 0x0C, Assert = 0x0D,
};

struct Instr {
  Opcode op = Opcode::Halt;
  std::uint8_t rd = 0;
  std::uint8_t rs1 = 0;
  std::uint8_t rs2 = 0;
  std::uint32_t imm = 0;
  friend bool operator==(const Instr&, const Instr&) = default;
};

// Registers must be < 16 (see docs/specs/isa-v0.1.md).
constexpr std::uint64_t encode(const Instr& i) noexcept {
  return static_cast<std::uint64_t>(i.op)
       | (static_cast<std::uint64_t>(i.rd & 0xF) << 8)
       | (static_cast<std::uint64_t>(i.rs1 & 0xF) << 12)
       | (static_cast<std::uint64_t>(i.rs2 & 0xF) << 16)
       | (static_cast<std::uint64_t>(i.imm) << 32);
}

// Returns nullopt for an unknown opcode or nonzero reserved bits.
constexpr std::optional<Instr> decode(std::uint64_t w) noexcept {
  if (((w >> 20) & 0xFFFu) != 0) return std::nullopt;
  const auto raw = static_cast<std::uint8_t>(w & 0xFFu);
  if (raw > static_cast<std::uint8_t>(Opcode::Assert)) return std::nullopt;
  Instr i;
  i.op  = static_cast<Opcode>(raw);
  i.rd  = static_cast<std::uint8_t>((w >> 8) & 0xFu);
  i.rs1 = static_cast<std::uint8_t>((w >> 12) & 0xFu);
  i.rs2 = static_cast<std::uint8_t>((w >> 16) & 0xFu);
  i.imm = static_cast<std::uint32_t>(w >> 32);
  return i;
}

}  // namespace branchlab