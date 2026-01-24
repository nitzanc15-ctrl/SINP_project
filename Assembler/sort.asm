    
# Bubble Sort Algorithm - Refactored
# Register Mapping :
# $s0 = Array Base Address
# $s1 = Array Size
# $t0 = Outer loop counter (i)
# $t1 = Inner loop counter (j)
# $t2 = Limit for inner loop
# $a0-$a3 = Pointers and values for comparison
    
    
    .word 0x100 8
    .word 0x101 7
    .word 0x102 10
    .word 0x103 6
    .word 0x104 5
    .word 0x105 4
    .word 0x106 3
    .word 0x107 2
    .word 0x108 1
    .word 0x109 11
    .word 0x10A 12
    .word 0x10B 13
    .word 0x10C 14
    .word 0x10D 15
    .word 0x10E 16
    .word 0x10F 17

    add  $s0, $zero, $imm, 0x100        # int* arr = (int*)0x100;
    add  $s1, $zero, $imm, 15           # int n = 15;
    add  $t0, $zero, $zero, 0           # int i = 0;

Main_Sort_Loop:                          # for (i = 0; i < n; i++)
    bge  $imm, $t0, $s1, Finish_Sort    # if (i >= n) break;
    sub  $t2, $s1, $t0, 0               # int limit = n - i;
    add  $t1, $zero, $zero, 0           # int j = 0;

Compare_Loop:                            # for (j = 0; j < limit; j++)
    bge  $imm, $t1, $t2, Next_Iter      # if (j >= limit) break;
    add  $a0, $s0, $t1, 0               # int* p = &arr[j];
    add  $a1, $a0, $imm, 1              # int* q = &arr[j + 1];
    lw   $a2, $a0, $zero, 0             # int x = arr[j];
    lw   $a3, $a1, $zero, 0             # int y = arr[j + 1];
    ble  $imm, $a2, $a3, Skip_Exchange  # if (x <= y) continue;

    sw   $a3, $a0, $zero, 0             # arr[j]     = y;
    sw   $a2, $a1, $zero, 0             # arr[j + 1] = x;

Skip_Exchange:                           # continue;
    add  $t1, $t1, $imm, 1              # j++;
    beq  $imm, $zero, $zero, Compare_Loop # goto Compare_Loop;

Next_Iter:                               # end inner loop
    add  $t0, $t0, $imm, 1              # i++;
    beq  $imm, $zero, $zero, Main_Sort_Loop # goto Main_Sort_Loop;

Finish_Sort:                             # end of program
    halt $zero, $zero, $zero, 0         # return 0;
