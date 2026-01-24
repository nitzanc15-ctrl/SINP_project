# Disk Operations Test

    add $s2, $zero, $imm, 0x0468              # int* sumBuf = (int*)0x0468;
    add $s0, $zero, $imm, 128                 # int len = 128;

Reset_Buffer_Loop:                             # while (len != 0)
        sw  $zero, $s2, $zero, 0              # *sumBuf = 0;
        add $s2, $s2, $imm, 1                 # sumBuf++;
        sub $s0, $s0, $imm, 1                 # len--;
        bne $imm, $zero, $s0, Reset_Buffer_Loop # if (len != 0) goto Reset_Buffer_Loop;
        add $t0, $zero, $imm, 8               # int sector = 8;

Disk_Read_Loop:                                # while (sector != 0)
        jal $ra, $imm, $zero, Poll_Status     # while (diskstatus != 0) {}
        sub $t0, $t0, $imm, 1                 # sector--;
        out $t0, $zero, $imm, 0x0F            # disksector = sector;
        add $t2, $zero, $imm, 0x03E8          # int* readBuf = (int*)0x03E8;
        out $t2, $zero, $imm, 0x10            # diskbuffer = readBuf;
        add $t2, $zero, $imm, 1               # cmd = 1;
        out $t2, $zero, $imm, 0x0E            # diskcmd = cmd;   // read
        jal $ra, $imm, $zero, Poll_Status     # while (diskstatus != 0) {}

        add $s0, $zero, $imm, 128             # int i = 128;
        add $s1, $zero, $imm, 0x03E8          # int* p = (int*)0x03E8;
        add $s2, $zero, $imm, 0x0468          # int* q = (int*)0x0468;

Calculate_Sum:                                 # while (i != 0)
        lw  $t1, $s1, $zero, 0                # x = *p;
        lw  $t2, $s2, $zero, 0                # y = *q;
        add $t2, $t2, $t1, 0                  # y = y + x;
        sw  $t2, $s2, $zero, 0                # *q = y;
        sub $s0, $s0, $imm, 1                 # i--;
        add $s1, $s1, $imm, 1                 # p++;
        add $s2, $s2, $imm, 1                 # q++;
        bne $imm, $zero, $s0, Calculate_Sum    # if (i != 0) goto Calculate_Sum;
        bne $imm, $zero, $t0, Disk_Read_Loop   # if (sector != 0) goto Disk_Read_Loop;

Commit_To_Disk:
        jal $ra, $imm, $zero, Poll_Status     # while (diskstatus != 0) {}
        add $t2, $zero, $imm, 8               # sector = 8;
        out $t2, $zero, $imm, 0x0F            # disksector = sector;
        add $t2, $zero, $imm, 0x0468          # writeBuf = (int*)0x0468;
        out $t2, $zero, $imm, 0x10            # diskbuffer = writeBuf;
        add $t2, $zero, $imm, 2               # cmd = 2;
        out $t2, $zero, $imm, 0x0E            # diskcmd = cmd;   // write
        jal $ra, $imm, $zero, Poll_Status     # while (diskstatus != 0) {}
        halt $zero, $zero, $zero, 0           # return;

Poll_Status:
        in  $t2, $zero, $imm, 0x11            # status = diskstatus;
        beq $ra, $t2, $zero, 0                # if (status == 0) return;
        beq $imm, $zero, $zero, Poll_Status   # goto Poll_Status;
