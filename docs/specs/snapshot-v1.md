# BRANCHLAB Snapshot v1

A snapshot is a full copy of a VmState plus integrity data.

| Field | Meaning |
|-------|---------|
| version | Snapshot format version (currently 1) |
| program_hash | FNV-1a 64 of the program's encoded instructions |
| state_hash | FNV-1a 64 of every VmState field, including all memory bytes |
| state | Full copy of the VM state |

Hashing feeds integers in little-endian byte order, so results do not depend on the host.
Rule: any new VmState field MUST be added to hash_state (a test guards this).

restore() checks, in order: version, program hash, state hash. It writes the
output state only if all checks pass.