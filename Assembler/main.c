#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../opcodes.h"

#define MAX_LINE_LEN 500
#define MAX_LABEL_LEN 50
#define MAX_LABELS 100

// --- Data Structures ---
typedef struct {
    char name[MAX_LABEL_LEN];
    int address;
} Label;

// --- Global Variables ---
Label labels[MAX_LABELS];
int label_count = 0;
int memory[MEM_SIZE];

// --- Function Prototypes ---
void pass_one(FILE* fp);
void pass_two(FILE* fp);
void add_label(char* name, int address);
int get_label_address(char* name);
int is_imm_register(char* token);

// --- Main Program ---
int main(int argc, char* argv[]) {
    if (argc != 3) {
        printf("Usage: asm program.asm memin.txt\n");
        return 1;
    }

    FILE* inputFile = fopen(argv[1], "r");
    if (inputFile == NULL) {
        printf("Error: Could not open %s\n", argv[1]);
        return 1;
    }

    // --- Pass 1: Find Labels ---
    printf("--- Running Pass 1 ---\n");
    pass_one(inputFile);
    
    // --- Between Passes ---
    rewind(inputFile); // Go back to start of file

    // --- Pass 2: Generate Code ---
    printf("--- Running Pass 2 ---\n");
    pass_two(inputFile); // (This is still empty for now)

    // --- Write Output ---
    FILE* outputFile = fopen(argv[2], "w");
    if (outputFile == NULL) {
        printf("Error: Could not open output %s\n", argv[2]);
        fclose(inputFile);
        return 1;
    }
    
    // Output header check (Temporary)
    fprintf(outputFile, "00000\n"); 
    printf("Assembly Complete.\n");

    fclose(inputFile);
    fclose(outputFile);
    return 0;
}

// --- Implementation ---

void pass_one(FILE* fp) {
    char line[MAX_LINE_LEN];
    int ic = 0; // Instruction Counter (Memory Address)

    while (fgets(line, MAX_LINE_LEN, fp) != NULL) {
        // 1. Clean up line (remove whitespace at end)
        line[strcspn(line, "\r\n")] = 0;
        
        // 2. Skip empty lines or full comments
        char* start = line;
        while (*start == ' ' || *start == '\t') start++; // Skip leading spaces
        if (*start == 0 || *start == '#') continue;

        // 3. Make a copy for tokenizing (strtok destroys the string)
        char line_copy[MAX_LINE_LEN];
        strcpy(line_copy, start);

        // 4. Tokenize: Split by space, tab, comma
        char* token = strtok(line_copy, " \t,");
        if (token == NULL) continue;

        // 5. Check for Label (Ends with ':')
        int len = strlen(token);
        if (token[len - 1] == ':') {
            // Found a label!
            token[len - 1] = '\0'; // Remove the ':'
            add_label(token, ic);
            
            // Get next token (instruction after label?)
            token = strtok(NULL, " \t,");
            if (token == NULL) continue; // Label on a line by itself
        }

        // 6. Check for .word directive
        if (strcmp(token, ".word") == 0) {
            // .word does NOT increase the instruction counter 
            // because it writes to a specific address manually.
            continue; 
        }

        // 7. Determine Instruction Length (1 or 2 words?)
        // Rule: If any register is named "$imm", length is 2. Otherwise 1.
        int L = 1; 
        
        // Check the arguments (registers)
        char* arg = strtok(NULL, " \t,");
        while (arg != NULL) {
            // Stop if we hit a comment
            if (arg[0] == '#') break;
            
            if (is_imm_register(arg)) {
                L = 2; // Found usage of $imm
            }
            arg = strtok(NULL, " \t,");
        }

        // Increment Instruction Counter
        ic += L;
    }
}

// Placeholder for Pass 2 (Next Step)
void pass_two(FILE* fp) {
    // We will implement this next
}

// Helper: Stores label in array
void add_label(char* name, int address) {
    if (label_count >= MAX_LABELS) return;
    strcpy(labels[label_count].name, name);
    labels[label_count].address = address;
    label_count++;
    printf("DEBUG: Label '%s' mapped to address %d\n", name, address);
}

// Helper: Checks if token is "$imm"
int is_imm_register(char* token) {
    if (strcmp(token, "$imm") == 0) return 1;
    // Note: The spec implies "imm" is the name, but technically register 1 is also $imm.
    // Usually assembly writes "$imm".
    return 0;
}