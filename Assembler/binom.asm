
# Recursive Binomial Calculation
# Register Mapping:
# $a0 = n, $a1 = k
# $v0 = result

# Initialization
    add $sp, $zero, $imm, 0x400             # sp = 0x400;
    lw  $a0, $zero, $imm, 0x100             # n = *(int*)0x100;
    lw  $a1, $zero, $imm, 0x101             # k = *(int*)0x101;
    jal $ra, $imm, $zero, Calc_Binom        # result = Calc_Binom(n, k);
    sw  $v0, $zero, $imm, 0x102             # *(int*)0x102 = result;
    halt $zero, $zero, $zero, 0             # return;

# Function: int Calc_Binom(int n, int k)
Calc_Binom:
    beq $imm, $a1, $zero, Base_Case_Ret     # if (k == 0) return 1;
    beq $imm, $a1, $a0, Base_Case_Ret       # if (k == n) return 1;

    sub $sp, $sp, $imm, 4                   # sp -= 4;
    sw  $ra, $sp, $zero, 0                  # stack[0] = ra;
    sw  $a0, $sp, $imm, 1                   # stack[1] = n;
    sw  $a1, $sp, $imm, 2                   # stack[2] = k;
    sw  $s0, $sp, $imm, 3                   # stack[3] = s0;

    sub $a0, $a0, $imm, 1                   # n = n - 1;
    sub $a1, $a1, $imm, 1                   # k = k - 1;
    jal $ra, $imm, $zero, Calc_Binom        # t = Calc_Binom(n, k);
    add $s0, $v0, $zero, 0                  # s0 = t;

    lw  $a0, $sp, $imm, 1                   # n = stack[1];
    lw  $a1, $sp, $imm, 2                   # k = stack[2];

    sub $a0, $a0, $imm, 1                   # n = n - 1;
    jal $ra, $imm, $zero, Calc_Binom        # result = Calc_Binom(n, k);

    add $v0, $v0, $s0, 0                    # result = result + s0;

    lw  $s0, $sp, $imm, 3                   # s0 = stack[3];
    lw  $ra, $sp, $zero, 0                  # ra = stack[0];
    add $sp, $sp, $imm, 4                   # sp += 4;
    beq $ra, $zero, $zero, 0                # return;

Base_Case_Ret:
    add $v0, $zero, $imm, 1                 # return 1;
    beq $ra, $zero, $zero, 0                # return;

    .word 256 12
    .word 257 4
```
