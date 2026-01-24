#ifndef ASM_H
#define ASM_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Constants */
#define MAX_SYMBOLS 4096
#define MAX_LINE_LEN 500
#define MAX_LABEL_LEN 50
#define MEMORY_SIZE 4096
#define NUM_REGISTERS 16
#define NUM_OPCODES 22

/* Line type classification */
#define LINE_EMPTY 0
#define LINE_LABEL 1
#define LINE_WORD 2
#define LINE_INSTRUCTION 3

/* Symbol table entry */
typedef struct {
    char name[MAX_LABEL_LEN];
    int address;
} Symbol;

/* Opcode information */
typedef struct {
    char name[10];
    int opcode;
} OpcodeInfo;

/* Register mapping */
typedef struct {
    char name[10];
    int number;
} RegisterInfo;

/* Parsed instruction */
typedef struct {
    int opcode;
    int rd, rs, rt;
    char immediate_str[MAX_LABEL_LEN];
    int immediate;
    int is_itype;
} Instruction;

/* Function prototypes */

// השם החדש שביקשת
void remove_comments(char *line); 

void trim_whitespace(char *str);

// השם החדש שביקשת
int determine_row_type(char *line); 

int is_label(char *line);
void extract_label(char *line, char *label_name);
void parse_label(char *line, int pc);
void parse_word(char *line);
int get_register_number(char *reg_name);

// השם החדש שביקשת
OpcodeInfo* find_op_details(char *opcode_name); 

void add_symbol(char *name, int address);
int get_symbol_address(char *name);
int parse_immediate(char *imm_str);
int parse_number(char *num_str);
int parse_instruction(char *line, Instruction *inst);
unsigned int encode_instruction(Instruction *inst);
void write_output(char *filename);
void assemble_pass1(char *input_filename);
void assemble_pass2(char *input_filename);

#endif /* ASM_H */