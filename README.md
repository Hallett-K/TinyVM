# TinyVM

TinyVM is an 8-bit Virtual Machine written in C++, and comes with an assembler and disassembler.

## Usage

### TVM
TVM is the Virtual Machine itself, and can be run via the command line like so:
```
TVM path-to-rom-file
```
Each step of execution dumps the current values in the registers.

### TVMAssembler
The Virtual Machine comes packaged with an assembler and disassembler, which can be used to create ROM files from assembly and vice versa.

```
TVMAssembler assemble path-to-input-file path-to-output-file
TVMAssembler disassemble path-to-input-file path-to-output-file
```

## Specification
### Memory

- TinyVM has 256 bytes per bank across 32 banks, for a total of 8192 bytes, or 8KB of memory. 
- Exactly one code execution bank and one data bank can be loaded at any time, pointed to by the BNK register for execution and the E register for data (see below)
- Physical Execution Address (PC): (256 * BNK) + addr
- Physical Data Address (LDA, STA): (256 * E) + addr

### Registers

- A: Accumulator
- B, C, D: General purpose registers
- E: Data Bank Register (only lower 5 bits used)
- PC: Program Counter
- BNK: Execution Bank Register (only lower 5 bits used)
- FLAGS: Flag Register - (Z)ero, (C)arry, (N)egative, O(V)erflow

### Instruction Set

```
0x00 - 0x0F: NOP
0x10 - 0x1F: Load and store 
0x20 - 0x2F: Arithmetic
0x30 - 0x3F: Branching and decision making
0x40 - 0xEF: Reserved
0xF0 - 0xFF: System

Load and Store:
0x10: LDA imm
0x11: LDA reg
0x12: LDA mem
0x13: STA reg
0x14: STA mem

Arithmetic:
0x20: ADD reg
0x21: SUB reg
0x22: SHL reg
0x23: SHR reg
0x24: RTL reg
0x25: RTR reg
0x26: CMP reg
0x27: AND reg
0x28: OR reg
0x29: XOR reg

Branching and Decision Making:
0x30: JMP addr
0x31: JZ addr
0x32: JNZ addr
0x33: JC addr
0x34: JNC addr
0x35: JS addr
0x36: JNS addr
0x37: JV addr 
0x38: JNV addr 
0x39: JBA bank, imm
0x3A: JBA bank, reg

System:
0xF0: HLT
0xF1: SLP imm
0xFE: System reserved - .BANK bank
0xFF: RST

Addressing
- Immediates prefixed with $
- Operations that take a register can take letters A-E
- Memory locations surrounded by [ ]

Example code:

; Counts to 10 then jumps to bank 1 and calls a HLT
.BANK 0
	LDA $0x01
	STA B
	LDA $0x0A
	STA C 
	LDA $0x00
	ADD B 
	CMP C
	JNZ $0x0A
	JBA $0x01, $0x00

.BANK 1
	HLT
```

## License

[MIT](https://choosealicense.com/licenses/mit/)