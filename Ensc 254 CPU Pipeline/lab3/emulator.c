#include <stdio.h>  // for stderr
#include <stdlib.h> // for exit()
#include "types.h"
#include "utils.h"
#include "riscv.h"

void execute_rtype(Instruction, Processor *);
void execute_itype_except_load(Instruction, Processor *);
void execute_branch(Instruction, Processor *);
void execute_jal(Instruction, Processor *, uint32_t raw);
void execute_load(Instruction, Processor *, Byte *);
void execute_store(Instruction, Processor *, Byte *);
void execute_ecall(Processor *, Byte *);
void execute_lui(Instruction, Processor *);

void execute_instruction(uint32_t instruction_bits, Processor *processor, Byte *memory) {
    Instruction instruction = parse_instruction(instruction_bits);
    switch(instruction.opcode) {
        case 0x33:
            execute_rtype(instruction, processor);
            break;
        case 0x13:
            execute_itype_except_load(instruction, processor);
            break;
        case 0x73:
            execute_ecall(processor, memory);
            break;
        case 0x63:
            execute_branch(instruction, processor);
            break;
        case 0x6F:
            execute_jal(instruction, processor, instruction_bits);
            break;
        case 0x23:
            execute_store(instruction, processor, memory);
            break;
        case 0x03:
            execute_load(instruction, processor, memory);
            break;
        case 0x37:
            execute_lui(instruction, processor);
            break;
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
}

void execute_rtype(Instruction instruction, Processor *processor) {
    Word rs1 = processor->R[instruction.rtype.rs1];
    Word rs2 = processor->R[instruction.rtype.rs2];
    Register rd = instruction.rtype.rd;

    switch (instruction.rtype.funct3) {
        case 0x0:
            switch (instruction.rtype.funct7) {
                case 0x00: // ADD
                    if (rd != 0)
                        processor->R[rd] = (sWord)rs1 + (sWord)rs2;
                    break;
                case 0x20: // SUB
                    if (rd != 0)
                        processor->R[rd] = (sWord)rs1 - (sWord)rs2;
                    break;
                case 0x01: { // MUL
                    int64_t result = (int64_t)(int32_t)rs1 * (int64_t)(int32_t)rs2;
                    if (rd != 0)
                        processor->R[rd] = (Word)result; // lower 32 bits
                    break;
                }
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
            }
            break;

        case 0x1:
            switch (instruction.rtype.funct7) {
                case 0x00: // SLL (shift left logical)
                    if (rd != 0)
                        processor->R[rd] = rs1 << (rs2 & 0x1F);
                    break;
                case 0x01: { // MULH (multiply high signed)
                    int64_t result = (int64_t)(int32_t)rs1 * (int64_t)(int32_t)rs2;
                    if (rd != 0)
                        processor->R[rd] = (Word)(result >> 32);
                    break;
                }
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
            }
            break;

        case 0x2:
            if (instruction.rtype.funct7 == 0x00) { // SLT (set less than)
                if (rd != 0)
                    processor->R[rd] = ((sWord)rs1 < (sWord)rs2) ? 1 : 0;
            } else {
                handle_invalid_instruction(instruction);
                exit(-1);
            }
            break;

        case 0x3:
            if (instruction.rtype.funct7 == 0x00) { // SLTU (set less than unsigned)
                if (rd != 0)
                    processor->R[rd] = (rs1 < rs2) ? 1 : 0;
            } else {
                handle_invalid_instruction(instruction);
                exit(-1);
            }
            break;

        case 0x4:
            switch (instruction.rtype.funct7) {
                case 0x00: // XOR
                    if (rd != 0)
                        processor->R[rd] = rs1 ^ rs2;
                    break;
                case 0x01: { // MULHU (multiply high unsigned)
                    uint64_t result = (uint64_t)rs1 * (uint64_t)rs2;
                    if (rd != 0)
                        processor->R[rd] = (Word)(result >> 32);
                    break;
                }
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
            }
            break;

        case 0x5:
            switch (instruction.rtype.funct7) {
                case 0x00: // SRL (shift right logical)
                    if (rd != 0)
                        processor->R[rd] = rs1 >> (rs2 & 0x1F);
                    break;
                case 0x20: // SRA (shift right arithmetic)
                    if (rd != 0)
                        processor->R[rd] = (sWord)rs1 >> (rs2 & 0x1F);
                    break;
                case 0x01: { // MULHSU (multiply high signed * unsigned)
                    int64_t signed_rs1 = (int32_t)rs1;
                    uint64_t unsigned_rs2 = rs2;
                    int64_t result = signed_rs1 * (int64_t)unsigned_rs2;
                    if (rd != 0)
                        processor->R[rd] = (Word)(result >> 32);
                    break;
                }
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
            }
            break;

        case 0x6:
            if (instruction.rtype.funct7 == 0x00) { // OR
                if (rd != 0)
                    processor->R[rd] = rs1 | rs2;
            } else {
                handle_invalid_instruction(instruction);
                exit(-1);
            }
            break;

        case 0x7:
            if (instruction.rtype.funct7 == 0x00) { // AND
                if (rd != 0)
                    processor->R[rd] = rs1 & rs2;
            } else {
                handle_invalid_instruction(instruction);
                exit(-1);
            }
            break;

        default:
            handle_invalid_instruction(instruction);
            exit(-1);
    }

    processor->PC += 4;
}


void execute_itype_except_load(Instruction instruction, Processor *processor) {
    int32_t imm = (int32_t)instruction.itype.imm;
    if (imm & 0x800) imm |= 0xFFFFF000;

    Register rd = instruction.itype.rd;

    switch (instruction.itype.funct3) {
        case 0x0: // ADDI
            if (rd != 0)
                processor->R[rd] = (sWord)processor->R[instruction.itype.rs1] + imm;
            break;

        case 0x1: // SLLI
            if ((instruction.itype.imm & ~0x1F) == 0) {
                if (rd != 0)
                    processor->R[rd] = (sWord)processor->R[instruction.itype.rs1] << (instruction.itype.imm & 0x1F);
            } else {
                handle_invalid_instruction(instruction);
                exit(-1);
            }
            break;

        case 0x2: // SLTI
            if (rd != 0)
                processor->R[rd] = ((sWord)processor->R[instruction.itype.rs1] < imm) ? 1 : 0;
            break;

        case 0x4: // XORI
            if (rd != 0)
                processor->R[rd] = (sWord)processor->R[instruction.itype.rs1] ^ imm;
            break;

        case 0x5: {
            if ((instruction.itype.imm & 0xFE0) == 0) {
                // SRLI
                if (rd != 0)
                    processor->R[rd] = (Word)processor->R[instruction.itype.rs1] >> (instruction.itype.imm & 0x1F);
            } else if ((instruction.itype.imm & 0xFC0) == 0x400) {
                // SRAI
                if (rd != 0)
                    processor->R[rd] = (sWord)processor->R[instruction.itype.rs1] >> (instruction.itype.imm & 0x1F);
            } else {
                handle_invalid_instruction(instruction);
                exit(-1);
            }
            break;
        }

        case 0x6: // ORI
            if (rd != 0)
                processor->R[rd] = (sWord)processor->R[instruction.itype.rs1] | imm;
            break;

        case 0x7: // ANDI
            if (rd != 0)
                processor->R[rd] = (sWord)processor->R[instruction.itype.rs1] & imm;
            break;

        default:
            handle_invalid_instruction(instruction);
            exit(-1);
    }

    processor->PC += 4;
}

void execute_ecall(Processor *p, Byte *memory) {
    Register a0 = p->R[10];
    switch (a0) {
        case 1: // print integer
            printf("%d", p->R[11]);
            p->PC += 4;
            break;
        case 4: // print string
            for (Register i = p->R[11]; i < MEMORY_SPACE && load(memory, i, LENGTH_BYTE); i++) {
                printf("%c", load(memory, i, LENGTH_BYTE));
            }
            p->PC += 4;
            break;
        case 10: // exit
            printf("exiting the simulator\n");
            exit(0);
            break;
        case 11: // print char
            printf("%c", p->R[11]);
            p->PC += 4;
            break;
        // You can add more cases here if the test uses other syscall numbers.
        default:
            // Instead of printing "Illegal ecall number 0", just exit cleanly:
            fprintf(stderr, "Illegal ecall number %d\n", a0);
            exit(-1);
            break;
    }
}


void execute_branch(Instruction instruction, Processor *processor) {
    sWord rs1 = (sWord)processor->R[instruction.sbtype.rs1];
    sWord rs2 = (sWord)processor->R[instruction.sbtype.rs2];

    int32_t imm = 0;
    imm |= ((instruction.sbtype.imm7 >> 6) & 0x1) << 12;    // imm[12] sign bit
    imm |= (instruction.sbtype.imm7 & 0x3F) << 5;           // imm[10:5]
    imm |= ((instruction.sbtype.imm5 >> 1) & 0xF) << 1;     // imm[4:1]
    imm |= ((instruction.sbtype.imm5 & 0x1) << 11);         // imm[11]

    imm <<= 1;  // branch immediates are multiples of 2

    if (imm & 0x1000) {
        imm |= 0xFFFFE000;  // sign-extend
    }

    int branch_taken = 0;
    switch (instruction.sbtype.funct3) {
        case 0x0: branch_taken = (rs1 == rs2); break;       // BEQ
        case 0x1: branch_taken = (rs1 != rs2); break;       // BNE
        case 0x4: branch_taken = (rs1 < rs2); break;        // BLT
        case 0x5: branch_taken = (rs1 >= rs2); break;       // BGE
        case 0x6: branch_taken = ((Word)rs1 < (Word)rs2); break;  // BLTU
        case 0x7: branch_taken = ((Word)rs1 >= (Word)rs2); break; // BGEU
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
    }

    processor->PC = branch_taken ? (processor->PC + imm) : (processor->PC + 4);
}


void execute_load(Instruction instruction, Processor *processor, Byte *memory) {
    int32_t imm = (int32_t)instruction.itype.imm;
    if (imm & 0x800) imm |= 0xFFFFF000;

    sWord addr = (sWord)processor->R[instruction.itype.rs1] + imm;
    switch (instruction.itype.funct3) {
        case 0x0: // LB
            processor->R[instruction.itype.rd] = (sWord)(sByte)memory[addr];
            break;
        case 0x1: // LH
            processor->R[instruction.itype.rd] =
                (sWord)(int16_t)((memory[addr + 1] << 8) | memory[addr]);
            break;
        case 0x2: // LW
            processor->R[instruction.itype.rd] =
                (sWord)((memory[addr + 3] << 24) | (memory[addr + 2] << 16) |
                        (memory[addr + 1] << 8) | memory[addr]);
            break;
        case 0x4: // LBU
            processor->R[instruction.itype.rd] = (Word)memory[addr];
            break;
        case 0x5: // LHU
            processor->R[instruction.itype.rd] =
                (Word)((memory[addr + 1] << 8) | memory[addr]);
            break;
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
    }
    processor->PC += 4;
}

void store(Byte *memory, Address address, Alignment alignment, Word value) {
    switch (alignment) {
        case LENGTH_BYTE:
            memory[address] = (Byte)(value & 0xFF);
            break;
        case LENGTH_HALF_WORD:
            memory[address] = (Byte)(value & 0xFF);
            memory[address + 1] = (Byte)((value >> 8) & 0xFF);
            break;
        case LENGTH_WORD:
            memory[address] = (Byte)(value & 0xFF);
            memory[address + 1] = (Byte)((value >> 8) & 0xFF);
            memory[address + 2] = (Byte)((value >> 16) & 0xFF);
            memory[address + 3] = (Byte)((value >> 24) & 0xFF);
            break;
        default:
            break;
    }
}

void execute_store(Instruction instruction, Processor *processor, Byte *memory) {
    int32_t imm = (int32_t)((instruction.stype.imm7 << 5) | instruction.stype.imm5);
    if (imm & 0x800) imm |= 0xFFFFF000;

    sWord addr = (sWord)processor->R[instruction.stype.rs1] + imm;
    Word val = processor->R[instruction.stype.rs2];

    switch (instruction.stype.funct3) {
        case 0x0: // SB
            store(memory, addr, LENGTH_BYTE, val);
            break;
        case 0x1: // SH
            store(memory, addr, LENGTH_HALF_WORD, val);
            break;
        case 0x2: // SW
            store(memory, addr, LENGTH_WORD, val);
            break;
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
    }
    processor->PC += 4;
}

void execute_jal(Instruction instruction, Processor *processor, uint32_t raw) {
    int32_t imm = 0;
    imm |= ((raw >> 31) & 0x1) << 20;      // bit 20 (sign)
    imm |= ((raw >> 21) & 0x3FF) << 1;     // bits 10:1
    imm |= ((raw >> 20) & 0x1) << 11;      // bit 11
    imm |= ((raw >> 12) & 0xFF) << 12;     // bits 19:12

    // sign-extend 21-bit immediate (imm[20] is sign bit)
    if (imm & (1 << 20)) {
        imm |= 0xFFE00000;
    }

    processor->R[instruction.ujtype.rd] = processor->PC + 4;
    processor->PC += imm;
}

void execute_lui(Instruction instruction, Processor *processor) {
    processor->R[instruction.utype.rd] = (Word)(instruction.utype.imm << 12);
    processor->PC += 4;
}

Word load(Byte *memory, Address address, Alignment alignment) {
    if(alignment == LENGTH_BYTE) {
        return memory[address];
    } else if(alignment == LENGTH_HALF_WORD) {
        return (memory[address + 1] << 8) + memory[address];
    } else if(alignment == LENGTH_WORD) {
        return (memory[address + 3] << 24) + (memory[address + 2] << 16) +
               (memory[address + 1] << 8) + memory[address];
    } else {
        printf("Error: Unrecognized alignment %d\n", alignment);
        exit(-1);
    }
}
