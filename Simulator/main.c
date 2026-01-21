#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "../opcodes.h"
// --- IO Register Indexes ---
#define IRQ0ENABLE 0
#define IRQ1ENABLE 1
#define IRQ2ENABLE 2
#define IRQ0STATUS 3
#define IRQ1STATUS 4
#define IRQ2STATUS 5
#define IRQHANDLER 6
#define IRQRETURN  7
#define CLKS       8
#define LEDS       9
#define DISPLAY7SEG 10
#define TIMERENABLE 11
#define TIMERCURRENT 12
#define TIMERMAX    13
#define DISKCMD     14
#define DISKSECTOR  15
#define DISKBUFFER  16
#define DISKSTATUS  17
#define MONITORADDR 20
#define MONITORDATA 21
#define MONITORCMD  22

#define MEM_SIZE 4096
#define DISK_SIZE 16384 // 128 sectors * 128 lines
uint32_t disk[DISK_SIZE]; // The disk internal memory
int disk_timer = 0;       // Countdown timer for disk operations
#define REGS_COUNT 16

#define MONITOR_WIDTH 256
#define MONITOR_HEIGHT 256
unsigned char monitor[MONITOR_WIDTH][MONITOR_HEIGHT] = {0}; // The frame buffer

// --- IO Definitions ---
#define IO_REGS_COUNT 23
int32_t io_registers[IO_REGS_COUNT];
const char* io_reg_names[IO_REGS_COUNT] = {
    "irq0enable", "irq1enable", "irq2enable",
    "irq0status", "irq1status", "irq2status",
    "irqhandler", "irqreturn",
    "clks", "leds", "display7seg",
    "timerenable", "timercurrent", "timermax",
    "diskcmd", "disksector", "diskbuffer", "diskstatus",
    "reserved", "reserved",
    "monitoraddr", "monitordata", "monitorcmd"
};

// --- Globals ---
int in_interrupt = 0; // 1 if we are currently executing an ISR, 0 otherwise
int32_t registers[REGS_COUNT];
int32_t memory[MEM_SIZE];
int pc = 0;

// --- Prototypes ---
void load_memory(const char* filename);
void write_trace(FILE* fp, int pc, int32_t inst);

int main(int argc, char* argv[]) {
    // --- Pulse Check ---
    setvbuf(stdout, NULL, _IONBF, 0); 

    // -------------------

    if (argc < 2) {
        printf("Usage: sim.exe memin.txt ...\n");
        return 1;
    }

    // 2. Load Memory
    load_memory(argv[1]);

    // --- SANITY CHECK: Did memory load? ---
    if (memory[0] == 0 && memory[1] == 0) {
        printf("CRITICAL ERROR: Memory appears empty after loading %s!\n", argv[1]);
        printf("Please check that %s contains hex numbers (e.g., 00201000).\n", argv[1]);
        // We continue anyway to see what happens, but this is the red flag.
    } else {
        printf("SUCCESS: Memory loaded. First instruction: %08X\n", memory[0]);
    }

    // 3. Reset Registers & PC
    memset(registers, 0, sizeof(registers));
    memset(io_registers, 0, sizeof(io_registers));
    pc = 0;

    // 4. Open Output Files
    FILE* traceFile = fopen("trace.txt", "w");
    FILE* hwRegTrace = fopen("hwregtrace.txt", "w");
    if (!traceFile || !hwRegTrace) {
        printf("Error: Cannot open trace output files.\n");
        return 1;
    }

    printf("--- Simulator Engine Started ---\n");

    int running = 1;
    int cycles = 0;


    // --- MAIN SIMULATION LOOP ---
    while (pc < MEM_SIZE && running) {
        // 1. Interrupt Logic
        int irq = (io_registers[IRQ0ENABLE] && io_registers[IRQ0STATUS]) ||
                  (io_registers[IRQ1ENABLE] && io_registers[IRQ1STATUS]) ||
                  (io_registers[IRQ2ENABLE] && io_registers[IRQ2STATUS]);

        if (irq && !in_interrupt) {
            in_interrupt = 1;
            io_registers[IRQRETURN] = pc;
            pc = io_registers[IRQHANDLER];
        }

        // 2. Fetch
        int32_t inst = memory[pc];
        write_trace(traceFile, pc, inst);

        // 3. Decode
        int opcode = (inst >> 24) & 0xFF;
        int rd     = (inst >> 20) & 0xF;
        int rs     = (inst >> 16) & 0xF;
        int rt     = (inst >> 12) & 0xF;

        // 4. Execute
        switch (opcode) {
            case 0: // ADD
                registers[rd] = registers[rs] + registers[rt];
                break;
            // ... (keep your other cases here) ...
            case 13: // OUT instruction
            // Write the value from register rd to the I/O register at address rs+rt
            io_registers[registers[rs] + registers[rt]] = registers[rd];
            
            // Log this I/O write operation to the hardware register trace file
            fprintf(hwRegTrace, "%d WRITE %d %08X\n", cycles, registers[rs] + registers[rt], registers[rd]);

            // MONITOR LOGIC: Check if the write target is the Monitor Command register (22)
            // and if the command is to draw/update (value 1)
            if ((registers[rs] + registers[rt] == MONITORCMD) && (registers[rd] == 1)) {
                int addr = io_registers[MONITORADDR];
                // Check bounds to ensure we don't write outside the 256x256 frame buffer
                if (addr >= 0 && addr < MONITOR_WIDTH * MONITOR_HEIGHT) {
                    // Update the pixel in the monitor array (Row = addr/256, Col = addr%256)
                    monitor[addr / MONITOR_WIDTH][addr % MONITOR_WIDTH] = (unsigned char)io_registers[MONITORDATA];
                }
            }
            break;
            case 21: // HALT
                printf("HALT instruction reached at Cycle %d\n", cycles);
                running = 0;
                break;
            case 22: // RETI
                pc = io_registers[IRQRETURN];
                in_interrupt = 0;
                continue; // Skip the pc++ below
            default:
                break;
            


        }

        // --- DISK LOGIC ---
        // 1. Check if a new command was issued (and disk is not busy)
        if (io_registers[DISKCMD] != 0 && io_registers[DISKSTATUS] == 0) {
            io_registers[DISKSTATUS] = 1; // Mark disk as BUSY
            disk_timer = 1024;           // Start countdown
        }

        // 2. If disk is busy, handle the countdown
        if (io_registers[DISKSTATUS] == 1) {
            if (disk_timer > 0) {
                disk_timer--; // Countdown
            }
            
            // 3. If timer finished, perform the actual transfer
            if (disk_timer == 0) {
                int sector = io_registers[DISKSECTOR];
                int buffer_addr = io_registers[DISKBUFFER];

                if (io_registers[DISKCMD] == 1) { // READ sector to memory
                    for (int i = 0; i < 128; i++) {
                        memory[buffer_addr + i] = disk[sector * 128 + i];
                    }
                } 
                else if (io_registers[DISKCMD] == 2) { // WRITE memory to sector
                    for (int i = 0; i < 128; i++) {
                        disk[sector * 128 + i] = memory[buffer_addr + i];
                    }
                }

                io_registers[DISKSTATUS] = 0; // Clear BUSY flag
                io_registers[DISKCMD] = 0;    // Clear command
                io_registers[IRQ1STATUS] = 1; // Trigger DISK Interrupt
            }
        }

        // 5. Timer Update
        if (io_registers[TIMERENABLE]) {
            if (io_registers[TIMERCURRENT] >= io_registers[TIMERMAX]) {
                io_registers[IRQ0STATUS] = 1;
                io_registers[TIMERCURRENT] = 0;
            } else {
                io_registers[TIMERCURRENT]++;
            }
        }

        pc++;
        cycles++;
    } // End of While Loop

    printf("Simulation finished. Cycles: %d\n", cycles);

    // --- FINAL OUTPUT WRITING ---
    // Start writing results to files after simulation ends

    // 1. Write memout.txt (Final state of memory)
   // --- FINAL OUTPUT GENERATION ---
    
    // Write final memory state to memout.txt
    FILE* memout = fopen(argv[4], "w");
    if (memout) {
        for (int i = 0; i < MEM_SIZE; i++) {
            fprintf(memout, "%05X\n", memory[i] & 0xFFFFF);
        }
        fclose(memout);
    }

    // Write final register state (R2-R15) to regout.txt
    FILE* regout = fopen(argv[5], "w");
    if (regout) {
        for (int i = 2; i < 16; i++) {
            fprintf(regout, "%08X\n", registers[i]);
        }
        fclose(regout);
    }

    // Write final disk state to diskout.txt
    FILE* diskout = fopen(argv[11], "w");
    if (diskout) {
        for (int i = 0; i < DISK_SIZE; i++) {
            fprintf(diskout, "%08X\n", disk[i]);
        }
        fclose(diskout);
    }

    // Write final cycle count to cycles.txt
    FILE* cycles_file = fopen(argv[8], "w");
    if (cycles_file) {
        fprintf(cycles_file, "%d\n", cycles);
        fclose(cycles_file);
    }

    // Write final frame buffer to monitor.yuv (Binary format)
    if (argc > 13) {
        FILE* mon_file = fopen(argv[13], "wb");
        if (mon_file) {
            fwrite(monitor, 1, MONITOR_WIDTH * MONITOR_HEIGHT, mon_file);
            fclose(mon_file);
        }
    }

    // Close global trace files
    if (traceFile) fclose(traceFile);
    if (hwRegTrace) fclose(hwRegTrace);

    return 0;


    // 6. Write monitor.txt (If required by the project to see pixel changes)
    // Some projects ask for a text log of monitor writes, but the .yuv is the main output.

    printf("All output files have been generated successfully.\n");

    if (traceFile) fclose(traceFile);
    if (hwRegTrace) fclose(hwRegTrace);

    return 0;
} // End of Main Function

// --- Helper Functions Implementation ---

// Function to load memory from file
void load_memory(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("Error opening memory file: %s\n", filename);
        exit(1);
    }
    char line[500];
    int addr = 0;
    while (fgets(line, sizeof(line), fp) && addr < MEM_SIZE) {
        unsigned int val;
        if (sscanf(line, "%x", &val) == 1) {
            memory[addr] = val;
            addr++;
        }
    }
    printf("Loaded %d words from %s\n", addr, filename);
    fclose(fp);
}

// Function to load disk from file
void load_disk(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        return; // If file doesn't exist, disk remains zeros - not an error
    }
    char line[500];
    int addr = 0;
    while (fgets(line, sizeof(line), fp) && addr < DISK_SIZE) {
        unsigned int val;
        if (sscanf(line, "%x", &val) == 1) {
            disk[addr] = val;
            addr++;
        }
    }
    fclose(fp);
}

// Function to write a single line to the trace file
void write_trace(FILE* fp, int pc, int32_t inst) {
    if (!fp) return;
    // Print PC and Instruction (20 bits)
    fprintf(fp, "%03X %05X", pc, inst & 0xFFFFF);
    // Print all 16 registers
    for (int i = 0; i < 16; i++) {
        fprintf(fp, " %08X", registers[i]);
    }
    fprintf(fp, "\n");
}