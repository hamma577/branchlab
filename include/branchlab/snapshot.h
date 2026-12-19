#pragma once
#include <cstdint>

#include "branchlab/vm.h"

namespace branchlab {

struct Snapshot {
  static constexpr std::uint32_t kCurrentVersion = 1;
  std::uint32_t version = kCurrentVersion;
  std::uint64_t program_hash = 0;
  std::uint64_t state_hash = 0;
  VmState state;
};

enum class RestoreError : std::uint8_t { None, VersionMismatch, ProgramMismatch, Corrupt };

// 64-bit FNV-1a fingerprints. Not cryptographic; use == when exactness matters.
std::uint64_t hash_program(const Program& program);
std::uint64_t hash_state(const VmState& state);

Snapshot capture(const Program& program, const VmState& state);

// Writes `out` only when every check passes.
RestoreError restore(const Program& program, const Snapshot& snap, VmState& out);

}  // namespace branchlab