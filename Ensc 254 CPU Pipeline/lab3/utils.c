#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

// ./riscv -d code/input/I/I.input > code/out/I/.solution

/* Unpacks the 32-bit machine code instruction given into the correct
 * type within the instruction struct */
Instruction parse_instruction(uint32_t instruction_bits) {
  /* YOUR CODE HERE */
  Instruction instruction;
  // add x9, x20, x21   hex: 01 5A 04 B3, binary = 0000 0001 0101 1010 0000 0100 1011 0011
  // Opcode: 0110011 (0x33) Get the Opcode by &ing 0x1111111, bottom 7 bits
  instruction.opcode = instruction_bits & ((1U << 7) - 1);

  // Shift right to move to pointer to interpret next fields in instruction.
  instruction_bits >>= 7;

  switch (instruction.opcode) {
  // R-Type
  case 0x33:
    // instruction: 0000 0001 0101 1010 0000 0100 1, destination : 01001
    instruction.rtype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    // instruction: 0000 0001 0101 1010 0000, func3 : 000
    instruction.rtype.funct3 = instruction_bits & ((1U << 3) - 1);
    instruction_bits >>= 3;

    // instruction: 0000 0001 0101 1010 0, src1: 10100
    instruction.rtype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    // instruction: 0000 0001 0101, src2: 10101
    instruction.rtype.rs2 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    // funct7: 0000 000
    instruction.rtype.funct7 = instruction_bits & ((1U << 7) - 1);
    break;
  // cases for other types of instructions
  /* YOUR CODE HERE */
  // Itype
  case 0x03:
  case 0x13:
  case 0x73:
    instruction.itype.rd = (instruction_bits ) & 0x1F;
    instruction.itype.funct3 = (instruction_bits >> 5) & 0x07;
    instruction.itype.rs1 = (instruction_bits >> 8) & 0x1F;
    instruction.itype.imm = (instruction_bits >> 13) & 0xFFF;
    break;

  //Stype
  case 0x23:
    instruction.stype.imm5 = (instruction_bits )& 0x1F;
    instruction.stype.funct3 = (instruction_bits >>5 )& 0x07;
    instruction.stype.rs1 = (instruction_bits >>8 )& 0x1F;
    instruction.stype.rs2 = (instruction_bits >>13 )& 0x1F;
    instruction.stype.imm7 = (instruction_bits >>18 )& 0x7F;
    break;

  //SBtype
  case 0x63:
    instruction.sbtype.imm5 = (instruction_bits  )& 0x1F;
    instruction.sbtype.funct3 = (instruction_bits >>5 )& 0x07;
    instruction.sbtype.rs1 = (instruction_bits >>8 )& 0x1F;
    instruction.sbtype.rs2 = (instruction_bits >>13 )& 0x1F;
    instruction.sbtype.imm7 = (instruction_bits >>18 )& 0x7F;
    break;

  //Utype
  case 0x37:
    instruction.utype.rd = (instruction_bits ) & 0x1F;
    instruction.utype.imm = (instruction_bits >> 5) & 0xFFFFF;
    break;

  //UJtype
  case 0x6F:
    instruction.ujtype.rd = (instruction_bits ) & 0x1F;
    instruction.ujtype.imm = (instruction_bits >> 5) & 0xFFFFF;
    break;

  #ifndef TESTING
  default:
    exit(EXIT_FAILURE);
  #endif
  }
  return instruction;
}

/************************Helper functions************************/
/* Here, you will need to implement a few common helper functions, 
 * which you will call in other functions when parsing, printing, 
 * or executing the instructions. */

/* Sign extends the given field to a 32-bit integer where field is
 * interpreted an n-bit integer. */
int sign_extend_number(unsigned int field, unsigned int n) {
  if (field >> (n - 1)) {
        return field | (~0U << n);
    } else {
        return field;
    }
  return 0;
}

/* Return the number of bytes (from the current PC) to the branch label using
 * the given branch instruction */
int get_branch_offset(Instruction instruction) {
  uint32_t bits = instruction.bits;
  uint32_t imm =0;
  imm |= ((bits >> 31 & 0x1) << 12);
  imm |= ((bits >> 7  & 0x1) << 11);
  imm |= ((bits >> 25 & 0x3F) << 5);
  imm |= ((bits >> 8  & 0xF)  << 1);
  return sign_extend_number(imm,13);
}

/* Returns the number of bytes (from the current PC) to the jump label using the
 * given jump instruction */
int get_jump_offset(Instruction instruction) {
  uint32_t bits = instruction.bits;
  uint32_t imm =0;
  imm |= ((bits >> 31 & 0x1) << 20);
  imm |= ((bits >> 21  & 0x3FF) << 1);
  imm |= ((bits >> 20 & 0x1) << 11);
  imm |= ((bits >> 12  & 0xFF)  << 12);
  return sign_extend_number(imm,21);
}

/* Returns the number of bytes (from the current PC) to the base address using the
 * given store instruction */
int get_store_offset(Instruction instruction) {
  uint32_t bits = instruction.bits;
  uint32_t imm =0;
  imm |= ((bits >> 25 & 0x7F) << 5);
  imm |= ((bits >> 7  & 0x1F) << 0);
  return sign_extend_number(imm,12);
}
/************************Helper functions************************/

void handle_invalid_instruction(Instruction instruction) {
  printf("Invalid Instruction: 0x%08x\n", instruction.bits);
}

void handle_invalid_read(Address address) {
  printf("Bad Read. Address: 0x%08x\n", address);
  exit(-1);
}

void handle_invalid_write(Address address) {
  printf("Bad Write. Address: 0x%08x\n", address);
  exit(-1);
}
