/* A2 is nonzero, so the quotient fits in V1. The remainder stays in
 * the dividend pair A0/A1 and the caller holds its return PC in T5. */
    xor     $v1, $v1, $v1
    sltu    $t9, $a2, $a0
    bne     $t9, $zero, .Ldivide_long_by_wide_start
     nop
    bne     $a0, $a2, .Ldivide_long_by_wide_smaller
     nop
    sltu    $t9, $a3, $a1
    bne     $t9, $zero, .Ldivide_long_by_wide_start
     nop
    bne     $a1, $a3, .Ldivide_long_by_wide_smaller
     nop

    /* Equal operands leave no remainder. */
    xor     $a1, $a1, $a1
    xor     $a0, $a0, $a0
    addiu   $v1, $zero, 1
    jr      $ra
     xor    $v0, $v0, $v0
.Ldivide_long_by_wide_smaller:
    jr      $ra
     xor    $v0, $v0, $v0

.Ldivide_long_by_wide_start:
    addiu   $v0, $zero, 1
    lui     $t0, 0x8000

    /* Left-align the divisor while tracking the quotient bit in V0. */
.Ldivide_long_by_wide_align:
    and     $t9, $a2, $t0
    bne     $t9, $zero, .Ldivide_long_by_wide_compare
     nop
    srl     $t9, $a3, 31
    sll     $a2, $a2, 1
    or      $a2, $a2, $t9
    sll     $a3, $a3, 1
    sltu    $t9, $a2, $a0
    bne     $t9, $zero, .Ldivide_long_by_wide_next_bit
     nop
    bne     $a0, $a2, .Ldivide_long_by_wide_back_up
     nop
    sltu    $t9, $a3, $a1
    beq     $t9, $zero, .Ldivide_long_by_wide_back_up
     nop
.Ldivide_long_by_wide_next_bit:
    j       .Ldivide_long_by_wide_align
     sll    $v0, $v0, 1
.Ldivide_long_by_wide_back_up:
    sll     $t9, $a2, 31
    srl     $a3, $a3, 1
    or      $a3, $a3, $t9
    srl     $a2, $a2, 1

    /* Subtract a shifted divisor whenever it fits the current remainder. */
.Ldivide_long_by_wide_compare:
    sltu    $t9, $a2, $a0
    bne     $t9, $zero, .Ldivide_long_by_wide_subtract
     nop
    bne     $a0, $a2, .Ldivide_long_by_wide_shift
     nop
    sltu    $t9, $a1, $a3
    bne     $t9, $zero, .Ldivide_long_by_wide_shift
     nop
.Ldivide_long_by_wide_subtract:
    sltu    $t9, $a1, $a3
    subu    $a1, $a1, $a3
    subu    $a0, $a0, $a2
    subu    $a0, $a0, $t9
    or      $v1, $v1, $v0
.Ldivide_long_by_wide_shift:
    sll     $t9, $a2, 31
    srl     $a3, $a3, 1
    or      $a3, $a3, $t9
    srl     $a2, $a2, 1
    srl     $v0, $v0, 1
    bne     $v0, $zero, .Ldivide_long_by_wide_compare
     nop
    jr      $ra
     xor    $v0, $v0, $v0
