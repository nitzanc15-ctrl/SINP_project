# Draw Triangle Logic
# Register Usage:
# $a0,$t0 = Ax,Ay | $a1,$t1 = Bx,By | $a2 = Cx
# $s0 = dy, $s1 = dx

        lw  $a0, $zero, $imm, 0x100        # A = *(int*)0x100;
        lw  $a1, $zero, $imm, 0x101        # B = *(int*)0x101;
        lw  $a2, $zero, $imm, 0x102        # C = *(int*)0x102;
        srl $t0, $a0, $imm, 8              # Ay = A >> 8;
        srl $t1, $a1, $imm, 8              # By = B >> 8;
        and $a0, $a0, $imm, 0x00FF         # Ax = A & 0xFF;
        and $a2, $a2, $imm, 0x00FF         # Cx = C & 0xFF;
        add $t2, $a0, $zero, 0             # x = Ax;
        add $s2, $t0, $zero, 0             # y = Ay;
        sub $s0, $t1, $t0, 0               # dy = By - Ay;
        sub $s1, $a2, $a0, 0               # dx = Cx - Ax;

Row_Loop:                                   # while (y <= By)
        bgt $imm, $s2, $t1, End_Program    # if (y > By) break;
        add $t2, $a0, $zero, 0             # x = Ax;

Col_Loop:                                   # while (x <= Cx)
        bgt $imm, $t2, $a2, Inc_Line       # if (x > Cx) goto next_row;

        sub $a1, $t2, $a0, 0               # tmp1 = x - Ax;
        mul $a1, $a1, $s0, 0               # tmp1 = tmp1 * dy;
        sub $a3, $s2, $t0, 0               # tmp2 = y - Ay;
        mul $a3, $a3, $s1, 0               # tmp2 = tmp2 * dx;
        ble $imm, $a1, $a3, Paint_Pixel    # if (tmp1 <= tmp2) goto paint;

        add $t2, $t2, $imm, 1              # x++;
        beq $imm, $zero, $zero, Col_Loop   # continue;

Paint_Pixel:                                # *(pixel(y,x)) = 255;
        sll $a1, $s2, $imm, 8              # addr = (y << 8);
        add $a1, $a1, $t2, 0               # addr = addr + x;
        out $a1, $zero, $imm, 0x14         # monitoraddr = addr;
        add $a1, $zero, $imm, 0x00FF       # color = 255;
        out $a1, $zero, $imm, 0x15         # monitordata = color;
        add $a1, $zero, $imm, 0x0001       # cmd = 1;
        out $a1, $zero, $imm, 0x16         # monitorcmd = cmd;
        add $t2, $t2, $imm, 1              # x++;
        beq $imm, $zero, $zero, Col_Loop   # continue;

Inc_Line:                                   # y++;
        add $s2, $s2, $imm, 1              # y++;
        beq $imm, $zero, $zero, Row_Loop   # continue;

End_Program:                                # return;
        halt $zero, $zero, $zero, 0        # return;

    .word 256 3
    .word 257 12803
    .word 258 12853
