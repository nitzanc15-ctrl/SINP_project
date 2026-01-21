#include "simulator.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- Sign Extension [cite: 33, 48] ---
static int32_t sign_extend_20(int32_t val) {
    if (val & 0x80000) return val | 0xFFF00000;
    return val & 0x000FFFFF;
}

// --- IO Helpers [cite: 122, 127, 128] ---
static const char* IO_REG_NAMES[] = {
    "irq0enable", "irq1enable", "irq2enable", "irq0status", "irq1status", "irq2status",
    "irqhandler", "irqreturn", "clks", "leds", "display7seg", "timerenable",
    "timercurrent", "timermax", "diskcmd", "disksector", "diskbuffer", "diskstatus",
    "reserved1", "reserved2", "monitoraddr", "monitordata", "monitorcmd"
};

void trace_io_event(CPUState* cpu, int io_idx, int32_t val, bool is_write) {
    if (io_idx < 0 || io_idx >= NUM_IO_REGISTERS) return;
    if (cpu->fp_hwregtrace) {
        fprintf(cpu->fp_hwregtrace, "%llu %s %s %08X\n", cpu->cycle, is_write ? "WRITE" : "READ", IO_REG_NAMES[io_idx], (uint32_t)val);
    }
    if (is_write && io_idx == IO_LEDS && cpu->fp_leds) fprintf(cpu->fp_leds, "%llu %08X\n", cpu->cycle, (uint32_t)val);
    if (is_write && io_idx == IO_DISPLAY7SEG && cpu->fp_display7seg) fprintf(cpu->fp_display7seg, "%llu %08X\n", cpu->cycle, (uint32_t)val);
}

// --- File IO [cite: 105, 109, 111, 114, 115, 129, 130] ---
int load_hex_to_array(const char* filename, int32_t* array, int max_size) {
    FILE* fp = fopen(filename, "r");
    if (!fp) return 0;
    int i = 0;
    char buf[128];
    while (i < max_size && fscanf(fp, "%s", buf) != EOF) {
        array[i++] = (int32_t)strtol(buf, NULL, 16);
    }
    while (i < max_size) array[i++] = 0;
    fclose(fp);
    return 1;
}

void write_final_output_files(CPUState* cpu, char* filenames[]) {
    FILE* f;
    if ((f = fopen(cpu->output_paths[FILE_MEMOUT], "w"))) {
        for (int i = 0; i < MEMORY_SIZE; i++) fprintf(f, "%05X\n", cpu->memory[i] & 0xFFFFF);
        fclose(f);
    }
    if ((f = fopen(cpu->output_paths[FILE_REGOUT], "w"))) {
        for (int i = 2; i < NUM_REGISTERS; i++) fprintf(f, "%08X\n", (uint32_t)cpu->registers[i]);
        fclose(f);
    }
    if ((f = fopen(cpu->output_paths[FILE_CYCLES], "w"))) {
        fprintf(f, "%llu\n", cpu->cycle);
        fclose(f);
    }
    if ((f = fopen(cpu->output_paths[FILE_DISKOUT], "w"))) {
        for (int i = 0; i < DISK_SIZE; i++) fprintf(f, "%05X\n", cpu->disk[i] & 0xFFFFF);
        fclose(f);
    }
    if ((f = fopen(cpu->output_paths[FILE_MONITOR_TXT], "w"))) {
        for (int i = 0; i < MONITOR_SIZE; i++) fprintf(f, "%02X\n", cpu->frame_buffer[i]);
        fclose(f);
    }
    if ((f = fopen(cpu->output_paths[FILE_MONITOR_YUV], "wb"))) {
        fwrite(cpu->frame_buffer, 1, MONITOR_SIZE, f);
        fclose(f);
    }
}

// --- Simulation Logic [cite: 102] ---
void init_cpu(CPUState *cpu) {
    cpu->pc = 0; cpu->next_pc = 0; cpu->cycle = 0; cpu->halt = false; cpu->interrupt_pending = false;
    load_hex_to_array(cpu->input_paths[FILE_MEMIN], cpu->memory, MEMORY_SIZE);
    load_hex_to_array(cpu->input_paths[FILE_DISKIN], cpu->disk, DISK_SIZE);
    
    FILE* f_irq = fopen(cpu->input_paths[FILE_IRQ2IN], "r");
    for (int i=0; i<MAX_IRQ2_SIZE; i++) cpu->irq2_cycles[i] = -1;
    if (f_irq) {
        int i=0; while(i < MAX_IRQ2_SIZE && fscanf(f_irq, "%d", &cpu->irq2_cycles[i]) != EOF) i++;
        fclose(f_irq);
    }
    cpu->fp_trace = fopen(cpu->output_paths[FILE_TRACE], "w");
    cpu->fp_hwregtrace = fopen(cpu->output_paths[FILE_HWREGTRACE], "w");
    cpu->fp_leds = fopen(cpu->output_paths[FILE_LEDS], "w");
    cpu->fp_display7seg = fopen(cpu->output_paths[FILE_DISPLAY], "w");
}

void decode_instruction(int32_t inst, Cmd* cmd, CPUState* cpu) {
    cmd->opcode = (inst >> 12) & 0xFF;
    cmd->rd = (inst >> 8) & 0xF;
    cmd->rs = (inst >> 4) & 0xF;
    cmd->rt = inst & 0xF;
    cmd->is_imm = (cmd->rd == REG_IMM || cmd->rs == REG_IMM || cmd->rt == REG_IMM);
    if (cmd->is_imm) cmd->imm_val = sign_extend_20(cpu->memory[cpu->pc + 1]);
    else cmd->imm_val = 0;
}

void execute_instruction(CPUState* cpu, Cmd* cmd) {
    if (cmd->is_imm) cpu->registers[REG_IMM] = cmd->imm_val;
    cpu->next_pc = (cpu->pc + (cmd->is_imm ? 2 : 1)) & 0xFFF;
    cpu->registers[REG_ZERO] = 0;

    bool can_write = (cmd->rd != REG_ZERO && cmd->rd != REG_IMM);
    switch (cmd->opcode) {
        case Add: if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] + cpu->registers[cmd->rt]; break;
        case Sub: if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] - cpu->registers[cmd->rt]; break;
        case Mul: if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] * cpu->registers[cmd->rt]; break;
        case And: if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] & cpu->registers[cmd->rt]; break;
        case Or:  if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] | cpu->registers[cmd->rt]; break;
        case Xor: if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] ^ cpu->registers[cmd->rt]; break;
        case Sll: if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] << (cpu->registers[cmd->rt] & 31); break;
        case Sra: if(can_write) cpu->registers[cmd->rd] = cpu->registers[cmd->rs] >> (cpu->registers[cmd->rt] & 31); break;
        case Srl: if(can_write) cpu->registers[cmd->rd] = (uint32_t)cpu->registers[cmd->rs] >> (cpu->registers[cmd->rt] & 31); break;
        case Beq: if (cpu->registers[cmd->rs] == cpu->registers[cmd->rt]) cpu->next_pc = cpu->registers[cmd->rd] & 0xFFF; break;
        case Bne: if (cpu->registers[cmd->rs] != cpu->registers[cmd->rt]) cpu->next_pc = cpu->registers[cmd->rd] & 0xFFF; break;
        case Blt: if (cpu->registers[cmd->rs] <  cpu->registers[cmd->rt]) cpu->next_pc = cpu->registers[cmd->rd] & 0xFFF; break;
        case Bgt: if (cpu->registers[cmd->rs] >  cpu->registers[cmd->rt]) cpu->next_pc = cpu->registers[cmd->rd] & 0xFFF; break;
        case Ble: if (cpu->registers[cmd->rs] <= cpu->registers[cmd->rt]) cpu->next_pc = cpu->registers[cmd->rd] & 0xFFF; break;
        case Bge: if (cpu->registers[cmd->rs] >= cpu->registers[cmd->rt]) cpu->next_pc = cpu->registers[cmd->rd] & 0xFFF; break;
        case Jal: if(can_write) cpu->registers[cmd->rd] = cpu->next_pc; cpu->next_pc = cpu->registers[cmd->rs] & 0xFFF; break;
        case Lw:  if(can_write) cpu->registers[cmd->rd] = sign_extend_20(cpu->memory[(cpu->registers[cmd->rs] + cpu->registers[cmd->rt]) & 0xFFF]); break;
        case Sw:  cpu->memory[(cpu->registers[cmd->rs] + cpu->registers[cmd->rt]) & 0xFFF] = cpu->registers[cmd->rd] & 0xFFFFF; break;
        case In: {
            int idx = cpu->registers[cmd->rs] + cpu->registers[cmd->rt];
            if (idx >= 0 && idx < NUM_IO_REGISTERS && can_write) {
                cpu->registers[cmd->rd] = (idx == IO_MONITORCMD) ? 0 : cpu->io_registers[idx];
                trace_io_event(cpu, idx, cpu->registers[cmd->rd], false);
            }
            break;
        }
        case Out: {
            int idx = cpu->registers[cmd->rs] + cpu->registers[cmd->rt];
            if (idx >= 0 && idx < NUM_IO_REGISTERS) {
                if (idx == IO_DISKCMD && cpu->io_registers[IO_DISKSTATUS]) break;
                cpu->io_registers[idx] = cpu->registers[cmd->rd];
                trace_io_event(cpu, idx, cpu->registers[cmd->rd], true);
            }
            break;
        }
        case Reti: cpu->next_pc = cpu->io_registers[IO_IRQRETURN] & 0xFFF; cpu->interrupt_pending = false; break;
        case Halt: cpu->halt = true; break;
    }
}

void trace_reg(CPUState *cpu, Cmd *cmd, int32_t instruction) {
    if (!cpu->fp_trace) return;
    fprintf(cpu->fp_trace, "%03X %05X ", cpu->pc, instruction & 0xFFFFF);
    for (int i = 0; i < NUM_REGISTERS; i++) {
        uint32_t val = (i == REG_IMM && !cmd->is_imm) ? 0 : (uint32_t)cpu->registers[i];
        fprintf(cpu->fp_trace, "%08X%s", val, (i == NUM_REGISTERS - 1) ? "" : " ");
    }
    fprintf(cpu->fp_trace, "\n");
}

// --- Peripherals [cite: 71, 72, 96, 97, 112] ---
void handle_timer(CPUState *cpu) {
    if (cpu->io_registers[IO_TIMERENABLE] & 1) {
        if (cpu->io_registers[IO_TIMERCURRENT] >= cpu->io_registers[IO_TIMERMAX]) {
            cpu->io_registers[IO_IRQ0STATUS] = 1; cpu->io_registers[IO_TIMERCURRENT] = 0;
        } else cpu->io_registers[IO_TIMERCURRENT]++;
    }
}

void handle_disk(CPUState *cpu) {
    if (cpu->io_registers[IO_DISKSTATUS]) {
        if (cpu->disk_cycle_counter >= 1023) {
            int sector = cpu->io_registers[IO_DISKSECTOR], buffer = cpu->io_registers[IO_DISKBUFFER];
            if (cpu->io_registers[IO_DISKCMD] == 1) for(int i=0;i<128;i++) cpu->memory[(buffer+i)&0xFFF] = cpu->disk[sector*128+i];
            else if (cpu->io_registers[IO_DISKCMD] == 2) for(int i=0;i<128;i++) cpu->disk[sector*128+i] = cpu->memory[(buffer+i)&0xFFF];
            cpu->io_registers[IO_DISKSTATUS] = 0; cpu->io_registers[IO_DISKCMD] = 0; cpu->io_registers[IO_IRQ1STATUS] = 1; cpu->disk_cycle_counter = 0;
        } else cpu->disk_cycle_counter++;
    }
}

void handle_monitor(CPUState *cpu) {
    if (cpu->io_registers[IO_MONITORCMD] & 1) cpu->frame_buffer[cpu->io_registers[IO_MONITORADDR] & 0xFFFF] = cpu->io_registers[IO_MONITORDATA] & 0xFF;
}

void handle_irq2(CPUState *cpu) {
    if (cpu->irq2_cycles[cpu->irq2_index] != -1 && (int)cpu->cycle == cpu->irq2_cycles[cpu->irq2_index]) {
        cpu->io_registers[IO_IRQ2STATUS] = 1; cpu->irq2_index++;
    }
}

void close_trace_files(CPUState* cpu) {
    if(cpu->fp_trace) fclose(cpu->fp_trace); if(cpu->fp_hwregtrace) fclose(cpu->fp_hwregtrace);
    if(cpu->fp_leds) fclose(cpu->fp_leds); if(cpu->fp_display7seg) fclose(cpu->fp_display7seg);
}

void run_simulator(CPUState *cpu) {
    Cmd cmd;
    while (!cpu->halt) {
        handle_timer(cpu); handle_disk(cpu); handle_monitor(cpu); handle_irq2(cpu);
        cpu->pc = cpu->next_pc;
        int32_t instruction = cpu->memory[cpu->pc];
        decode_instruction(instruction, &cmd, cpu);
        trace_reg(cpu, &cmd, instruction);
        execute_instruction(cpu, &cmd);
        
        bool irq = (cpu->io_registers[IO_IRQ0ENABLE] & cpu->io_registers[IO_IRQ0STATUS]) ||
                   (cpu->io_registers[IO_IRQ1ENABLE] & cpu->io_registers[IO_IRQ1STATUS]) ||
                   (cpu->io_registers[IO_IRQ2ENABLE] & cpu->io_registers[IO_IRQ2STATUS]);
        if (irq && !cpu->interrupt_pending) {
            cpu->io_registers[IO_IRQRETURN] = cpu->next_pc;
            cpu->next_pc = cpu->io_registers[IO_IRQHANDLER] & 0xFFF;
            cpu->interrupt_pending = true;
        }
        cpu->cycle++; cpu->io_registers[IO_CLKS] = (int32_t)(cpu->cycle & 0xFFFFFFFF);
    }
    write_final_output_files(cpu, cpu->output_paths);
    close_trace_files(cpu);
}

int main(int argc, char* argv[]) {
    if (argc != 14) return 1;
    CPUState cpu = {0};
    for (int i=0; i<3; i++) cpu.input_paths[i] = argv[i+1];
    for (int i=0; i<10; i++) cpu.output_paths[i] = argv[i+4];
    init_cpu(&cpu);
    run_simulator(&cpu);
    return 0;
}