#ifndef OPCODES_H
#define OPCODES_H

// --- Opcode Definitions (Instruction Set) ---
typedef enum {
    OP_ADD = 0, OP_SUB = 1, OP_MUL = 2, OP_AND = 3, OP_OR  = 4,
    OP_XOR = 5, OP_SLL = 6, OP_SRA = 7, OP_SRL = 8, OP_BEQ = 9,
    OP_BNE = 10, OP_BLT = 11, OP_BGT = 12, OP_BLE = 13, OP_BGE = 14,
    OP_JAL = 15, OP_LW  = 16, OP_SW  = 17, OP_RETI= 18, OP_IN  = 19,
    OP_OUT = 20, OP_HALT= 21
} Opcode;

// --- Register Definitions ---
#define REG_ZERO 0
#define REG_IMM  1
#define REG_V0   2
#define REG_A0   3
#define REG_A1   4
#define REG_A2   5
#define REG_A3   6
#define REG_T0   7
#define REG_T1   8
#define REG_T2   9
#define REG_S0   10
#define REG_S1   11
#define REG_S2   12
#define REG_GP   13
#define REG_SP   14
#define REG_RA   15

// --- Constants ---
#define MEM_SIZE 4096
#define MEM_WIDTH 20

#endif // OPCODES_H