# BRANCHLAB ISA v0.1

## State
- 16 registers r0..r15, unsigned 32-bit, zero-initialized. r0 is a normal register.
- Program counter (pc): index of the next instruction in code (not a byte address).
- Code is immutable and separate from data memory (Harvard model).
- Data memory: byte-addressed, little-endian, zero-initialized.

## Encoding (64 bits, little-endian when stored)
| Bits  | Field    |
|-------|----------|
| 0-7   | opcode   |
| 8-11  | rd       |
| 12-15 | rs1      |
| 16-19 | rs2      |
| 20-31 | reserved (must be 0) |
| 32-63 | imm (32 bits) |

An instruction with an unknown opcode or nonzero reserved bits is invalid.

## Instructions
| Op     | Code | Semantics |
|--------|------|-----------|
| HALT   | 0x00 | stop normally |
| MOV    | 0x01 | rd = rs1 |
| MOVI   | 0x02 | rd = imm |
| ADD    | 0x03 | rd = rs1 + rs2 (wraps mod 2^32) |
| SUB    | 0x04 | rd = rs1 - rs2 (wraps mod 2^32) |
| MUL    | 0x05 | rd = rs1 * rs2 (low 32 bits) |
| DIV    | 0x06 | rd = rs1 / rs2 (unsigned); fault DivByZero if rs2 == 0 |
| LOAD   | 0x07 | rd = 32-bit word at address (rs1 + imm); fault MemViolation if misaligned (not multiple of 4) or out of range |
| STORE  | 0x08 | 32-bit word at address (rs1 + imm) = rs2; same faults as LOAD |
| JMP    | 0x09 | pc = imm |
| JZ     | 0x0A | if rs1 == 0 then pc = imm |
| JNZ    | 0x0B | if rs1 != 0 then pc = imm |
| CHOOSE | 0x0C | rd = a recorded nondeterministic value in [0, imm); fault BadChoice if imm == 0 |
| ASSERT | 0x0D | fault AssertFailed if rs1 == 0 |

pc advances by 1 after every instruction except taken jumps.
Jumping outside the code, or running past its end, faults with PcOutOfRange.
Address arithmetic (rs1 + imm) wraps mod 2^32.

## Faults
InvalidInstruction, DivByZero, MemViolation, PcOutOfRange, BadChoice, AssertFailed.