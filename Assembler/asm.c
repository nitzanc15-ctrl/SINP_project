#include "asm.h"

// --- טבלאות חיפוש גלובליות ---

RegisterInfo registers[NUM_REGISTERS] = {
    {"$zero", 0},  {"$imm", 1},   {"$v0", 2},   {"$a0", 3},
    {"$a1", 4},    {"$a2", 5},    {"$a3", 6},   {"$t0", 7},
    {"$t1", 8},    {"$t2", 9},    {"$s0", 10},  {"$s1", 11},
    {"$s2", 12},   {"$gp", 13},   {"$sp", 14},  {"$ra", 15}
};

OpcodeInfo opcodes[NUM_OPCODES] = {
    {"add",  0},   {"sub",  1},   {"mul",  2},
    {"and",  3},   {"or",   4},   {"xor",  5},
    {"sll",  6},   {"sra",  7},   {"srl",  8},
    {"beq",  9},   {"bne",  10},  {"blt",  11},
    {"bgt",  12},  {"ble",  13},  {"bge",  14},
    {"jal",  15},  {"lw",   16},  {"sw",   17},
    {"reti", 18},  {"in",   19},  {"out",  20},
    {"halt", 21}
};

Symbol symbol_table[MAX_SYMBOLS];
int symbol_count = 0;
unsigned int memory[MEMORY_SIZE];


// פונקציות עזר (Utility Functions) 

void remove_comments(char *line) 
{
    char *comment_pos;
    comment_pos = strchr(line, '#');
    if (comment_pos != NULL) {
        *comment_pos = '\0';
    }
}

//מנקה רווחים מהתחלה ומהסוף 
void trim_whitespace(char *str) 
{
    char *end;
    
    // ניקוי מסוף המחרוזת
    end = str + strlen(str) - 1;
    while (end > str && isspace((unsigned char)*end)) {
        end--;
    }
    *(end + 1) = '\0';

    // ניקוי מתחילת המחרוזת
    char *start = str;
    while (*start && isspace((unsigned char)*start)) {
        start++;
    }
    if (start > str) {
        memmove(str, start, strlen(start) + 1);
    }
}

int determine_row_type(char *line) 
{
    int i = 0;
    while (line[i] != '\0' && isspace((unsigned char)line[i])) {
        i++;
    }
    if (strncmp(&line[i], ".word", 5) == 0) {
        return LINE_WORD;
    }
    if (line[i] == '\0') {
        return LINE_EMPTY;
    }
    if (isalpha(line[i]) && strchr(&line[i], ':') != NULL) {
        return LINE_LABEL;
    }
    return LINE_INSTRUCTION;
}

int is_label(char *line) 
{
    return (strchr(line, ':') != NULL);
}

void extract_label(char *line, char *label_name) 
{
    sscanf(line, " %[^:]", label_name);
    trim_whitespace(label_name); // Safety trim
}

void parse_label(char *line, int pc)
 {
    char label_name[MAX_LABEL_LEN];
    extract_label(line, label_name);
    add_symbol(label_name, pc);
}

void parse_word(char *line) 
{
    char addr_str[50], data_str[50];
    int address, data;

    if (sscanf(line, " .word %s %s", addr_str, data_str) != 2) {
        if (sscanf(line, ".word %s %s", addr_str, data_str) != 2) {
             fprintf(stderr, "Error: Invalid .word format: %s\n", line);
             exit(1);
        }
    }

    address = parse_number(addr_str);
    data = parse_number(data_str);

    memory[address] = data & 0xFFFFF;
}

int get_register_number(char *reg_name)
 {
    int i;
    for (i = 0; i < NUM_REGISTERS; i++) {
        if (strcmp(registers[i].name, reg_name) == 0) {
            return registers[i].number;
        }
    }
    return -1;
}

OpcodeInfo* find_op_details(char *opcode_name)
 {
    int i;
    for (i = 0; i < NUM_OPCODES; i++) {
        if (strcmp(opcodes[i].name, opcode_name) == 0) {
            return &opcodes[i];
        }
    }
    return NULL;
}

void add_symbol(char *name, int address) 
{
    if (symbol_count >= MAX_SYMBOLS) {
        fprintf(stderr, "Error: Symbol table overflow\n");
        exit(1);
    }
    strcpy(symbol_table[symbol_count].name, name);
    symbol_table[symbol_count].address = address;
    symbol_count++;
}

int get_symbol_address(char *name)
 {
    int i;
    for (i = 0; i < symbol_count; i++) {
        if (strcmp(symbol_table[i].name, name) == 0) {
            return symbol_table[i].address;
        }
    }
    return -1;
}

int parse_immediate(char *imm_str)
 {
    if (isalpha(imm_str[0])) {
        return get_symbol_address(imm_str);
    }
    return parse_number(imm_str);
}

int parse_number(char *num_str)
 {
    int value;
    if (num_str[0] == '0' && (num_str[1] == 'x' || num_str[1] == 'X')) {
        value = (int)strtol(num_str, NULL, 16);
        return value & 0xFFFFF;
    }
    if ((num_str[0] == '-' && isdigit(num_str[1])) || isdigit(num_str[0])) {
        value = (int)strtol(num_str, NULL, 10);
        return value & 0xFFFFF;
    }
    fprintf(stderr, "Error: Invalid number format '%s'\n", num_str);
    exit(1);
}

//  Includes whitespace trimming 
int parse_instruction(char *line, Instruction *inst) 
{
    char opcode_str[20], rd_str[20], rs_str[20], rt_str[20], imm_str[MAX_LABEL_LEN];
    OpcodeInfo *opcode_info;

    // Sscanf grabs strings separated by commas ( , )
    if (sscanf(line, "%s %[^,], %[^,], %[^,], %s", opcode_str, rd_str, rs_str, rt_str, imm_str) != 5)
     {
        return 0; 
    }

    // הפעלת פונקציית עזר trim_whitespace על מה שחילצנו כי לנקות רווחים 
    trim_whitespace(rd_str);
    trim_whitespace(rs_str);
    trim_whitespace(rt_str);
    trim_whitespace(imm_str);

    // הוחלף מ-get_opcode_info ל-find_op_details
    opcode_info = find_op_details(opcode_str);
    if (opcode_info == NULL) {
        fprintf(stderr, "Error: Unknown opcode '%s'\n", opcode_str);
        exit(1);
    }

    inst->rd = get_register_number(rd_str);
    inst->rs = get_register_number(rs_str);
    inst->rt = get_register_number(rt_str);

    if (inst->rd == -1 || inst->rs == -1 || inst->rt == -1) {
        fprintf(stderr, "Error: Invalid register in line: %s\n", line);
        exit(1);
    }

    inst->opcode = opcode_info->opcode;
    inst->is_itype = (inst->rd == 1 || inst->rs == 1 || inst->rt == 1);

    strcpy(inst->immediate_str, imm_str);
    // Don't resolve immediate value yet (done in Pass 2)
    
    return 1;
}

unsigned int encode_instruction(Instruction *inst) 
{
    unsigned int encoded = 0;
    encoded |= ((inst->opcode & 0xFF) << 12);
    encoded |= ((inst->rd & 0xF) << 8);
    encoded |= ((inst->rs & 0xF) << 4);
    encoded |= (inst->rt & 0xF);
    return encoded & 0xFFFFF;
}

void write_output(char *filename) 
{
    FILE *fp = fopen(filename, "w");
    int i;
    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open output file '%s'\n", filename);
        exit(1);
    }
    for (i = 0; i < MEMORY_SIZE; i++) {
        fprintf(fp, "%05X\n", memory[i] & 0xFFFFF);
    }
    fclose(fp);
}


// Pass 1:  בניית טבלת סמלים

void assemble_pass1(char *input_filename) 
{
    FILE *fp;
    char line[MAX_LINE_LEN];
    int pc = 0;
    Instruction inst;

    fp = fopen(input_filename, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", input_filename);
        exit(1);
    }

    while (fgets(line, MAX_LINE_LEN, fp) != NULL) {
        // הוחלף מ-clean_line ל-remove_comments
        remove_comments(line);

        // הוחלף מ-classify_line ל-determine_row_type
        switch (determine_row_type(line)) {
            case LINE_EMPTY:
                continue;

            case LINE_LABEL:
                parse_label(line, pc);
                // Check for instruction on same line
                {
                    char *after_colon = strchr(line, ':');
                    if (after_colon != NULL) {
                        after_colon++; 
                        if (parse_instruction(after_colon, &inst)) {
                            pc++;
                            if (inst.is_itype) pc++;
                        }
                    }
                }
                break;

            case LINE_WORD:
                break; 

            case LINE_INSTRUCTION:
                if (parse_instruction(line, &inst)) {
                    pc++;
                    if (inst.is_itype) pc++;
                }
                break;
        }
    }
    fclose(fp);
}


// Pass 2: יוצר את הקוד עצמו

void assemble_pass2(char *input_filename) 
{
    FILE *fp;
    char line[MAX_LINE_LEN];
    int pc = 0;
    Instruction inst;

    fp = fopen(input_filename, "r");
    if (fp == NULL) {
        fprintf(stderr, "Error: Cannot open input file '%s'\n", input_filename);
        exit(1);
    }

    while (fgets(line, MAX_LINE_LEN, fp) != NULL) {
        // הוחלף מ-clean_line ל-remove_comments
        remove_comments(line);

        // הוחלף מ-classify_line ל-determine_row_type
        switch (determine_row_type(line)) {
            case LINE_EMPTY:
                continue;

            case LINE_LABEL:
                // Handle instruction on same line
                {
                    char *after_colon = strchr(line, ':');
                    if (after_colon != NULL) {
                        after_colon++; 
                        if (parse_instruction(after_colon, &inst)) {
                            memory[pc] = encode_instruction(&inst);
                            pc++;
                            if (inst.is_itype) {
                                inst.immediate = parse_immediate(inst.immediate_str);
                                memory[pc] = inst.immediate & 0xFFFFF;
                                pc++;
                            }
                        }
                    }
                }
                break;

            case LINE_WORD:
                parse_word(line);
                break;

            case LINE_INSTRUCTION:
                if (parse_instruction(line, &inst)) {
                    memory[pc] = encode_instruction(&inst);
                    pc++;
                    if (inst.is_itype) {
                        inst.immediate = parse_immediate(inst.immediate_str);
                        memory[pc] = inst.immediate & 0xFFFFF;
                        pc++;
                    }
                }
                break;
        }
    }
    fclose(fp);
}

int main(int argc, char *argv[])
 {
    int i;
    if (argc != 3) {
        printf("Usage: asm.exe <program.asm> <memin.txt>\n");
        return 1;
    }

    for (i = 0; i < MEMORY_SIZE; i++) {
        memory[i] = 0;
    }

    printf("Starting Assembler (Two-Pass)...\n");

    assemble_pass1(argv[1]);
    assemble_pass2(argv[1]);

    write_output(argv[2]);
    printf("Done! Output written to %s\n", argv[2]);

    return 0;
}