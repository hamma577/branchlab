#include "branchlab/snapshot.h"

namespace branchlab {
namespace {

constexpr std::uint64_t kFnvOffset = 0xcbf29ce484222325ull;
constexpr std::uint64_t kFnvPrime = 0x100000001b3ull;

class Fnv {
 public:
  void u8(std::uint8_t b) { h_ = (h_ ^ b) * kFnvPrime; }
  void u32(std::uint32_t v) {
    for (int i = 0; i < 4; ++i) u8(static_cast<std::uint8_t>(v >> (8 * i)));
  }
  void u64(std::uint64_t v) {
    for (int i = 0; i < 8; ++i) u8(static_cast<std::uint8_t>(v >> (8 * i)));
  }
  std::uint64_t value() const { return h_; }

 private:
  std::uint64_t h_ = kFnvOffset;
};

}  // namespace

std::uint64_t hash_program(const Program& program) {
  Fnv h;
  h.u64(program.code.size());
  for (const Instr& in : program.code) h.u64(encode(in));
  return h.value();
}

std::uint64_t hash_state(const VmState& s) {
  Fnv h;
  for (std::uint32_t v : s.r) h.u32(v);
  h.u32(s.pc);
  h.u64(s.steps);
  h.u8(s.halted ? 1 : 0);
  h.u8(static_cast<std::uint8_t>(s.fault));
  h.u32(s.choice_count);
  h.u8(s.choice_reg);
  h.u64(s.mem.size());
  for (std::uint8_t b : s.mem) h.u8(b);
  return h.value();
}

Snapshot capture(const Program& program, const VmState& state) {
  Snapshot snap;
  snap.program_hash = hash_program(program);
  snap.state = state;
  snap.state_hash = hash_state(state);
  return snap;
}

RestoreError restore(const Program& program, const Snapshot& snap, VmState& out) {
  if (snap.version != Snapshot::kCurrentVersion) return RestoreError::VersionMismatch;
  if (snap.program_hash != hash_program(program)) return RestoreError::ProgramMismatch;
  if (snap.state_hash != hash_state(snap.state)) return RestoreError::Corrupt;
  out = snap.state;
  return RestoreError::None;
}

}  // namespace branchlab