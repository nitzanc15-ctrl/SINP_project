#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

// Software Register definitions [cite: 28, 29]
#define REG_ZERO 0
#define REG_IMM  1
#define REG_RA   15

// IO Register definitions [cite: 51]
#define IO_IRQ0ENABLE    0
#define IO_IRQ1ENABLE    1
#define IO_IRQ2ENABLE    2
#define IO_IRQ0STATUS    3
#define IO_IRQ1STATUS    4
#define IO_IRQ2STATUS    5
#define IO_IRQHANDLER    6
#define IO_IRQRETURN     7
#define IO_CLKS          8
#define IO_LEDS          9
#define IO_DISPLAY7SEG   10
#define IO_TIMERENABLE   11
#define IO_TIMERCURRENT  12
#define IO_TIMERMAX      13
#define IO_DISKCMD       14
#define IO_DISKSECTOR    15
#define IO_DISKBUFFER    16
#define IO_DISKSTATUS    17
#define IO_MONITORADDR   20
#define IO_MONITORDATA   21
#define IO_MONITORCMD    22

// Constants [cite: 37, 52, 88]
#define MEMORY_SIZE 4096
#define NUM_REGISTERS 16
#define NUM_IO_REGISTERS 23
#define MONITOR_SIZE 65536
#define DISK_SIZE 16384
#define MAX_IRQ2_SIZE 4096

// File Indices [cite: 104]
#define FILE_MEMIN        0
#define FILE_DISKIN       1
#define FILE_IRQ2IN       2
#define FILE_MEMOUT       0
#define FILE_REGOUT       1
#define FILE_TRACE        2
#define FILE_HWREGTRACE   3
#define FILE_CYCLES       4
#define FILE_LEDS         5
#define FILE_DISPLAY      6
#define FILE_DISKOUT      7
#define FILE_MONITOR_TXT  8
#define FILE_MONITOR_YUV  9

#define NUM_INPUT_FILES   3
#define NUM_OUTPUT_FILES  10

typedef struct {
    int32_t registers[NUM_REGISTERS];
    int32_t memory[MEMORY_SIZE];
    uint16_t pc;
    uint16_t next_pc;
    int32_t io_registers[NUM_IO_REGISTERS];
    uint8_t frame_buffer[MONITOR_SIZE];
    int32_t disk[DISK_SIZE];
    
    uint64_t cycle; 
    bool interrupt_pending;
    uint16_t disk_cycle_counter;
    bool halt;

    int irq2_cycles[MAX_IRQ2_SIZE];
    int irq2_index;

    char* input_paths[NUM_INPUT_FILES];
    char* output_paths[NUM_OUTPUT_FILES];

    FILE* fp_trace;
    FILE* fp_hwregtrace;
    FILE* fp_leds;
    FILE* fp_display7seg;
} CPUState;

typedef enum {
    Add = 0, Sub = 1, Mul = 2, And = 3, Or = 4, Xor = 5,
    Sll = 6, Sra = 7, Srl = 8, Beq = 9, Bne = 10, Blt = 11,
    Bgt = 12, Ble = 13, Bge = 14, Jal = 15, Lw = 16, Sw = 17,
    Reti = 18, In = 19, Out = 20, Halt = 21
} Opcode;

typedef struct {
    int opcode;
    int rd;
    int rs;
    int rt;
    bool is_imm;
    int32_t imm_val;
} Cmd;

// Function Prototypes
void init_cpu(CPUState *cpu);
void run_simulator(CPUState *cpu);
void decode_instruction(int32_t inst, Cmd* cmd, CPUState* cpu);
void execute_instruction(CPUState* cpu, Cmd* cmd);
void handle_timer(CPUState *cpu);
void handle_disk(CPUState *cpu);
void handle_monitor(CPUState *cpu);
void handle_irq2(CPUState *cpu);
void write_final_output_files(CPUState* cpu, char* filenames[]);
void close_trace_files(CPUState* cpu);
void trace_reg(CPUState *cpu, Cmd *cmd, int32_t instruction);

#endif