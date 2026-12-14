/* The runtime passes dividend and divisor as high/low word pairs.
 * Reduce both to magnitudes and keep the sign of the dividend in v1. */
    lui     $t0, 0x8000
    addu    $v1, $a0, $zero
    and     $t9, $t0, $a0
    beqz    $t9, .Lsigned_long_remainder_divisor
     nop
    addiu   $t1, $zero, -1
    xor     $a1, $a1, $t1
    xor     $a0, $a0, $t1
    addiu   $a1, $a1, 1
    sltiu   $t9, $a1, 1
    addu    $a0, $a0, $t9

.Lsigned_long_remainder_divisor:
    and     $t9, $t0, $a2
    beqz    $t9, .Lsigned_long_remainder_sign
     nop
    addiu   $t1, $zero, -1
    xor     $a3, $a3, $t1
    xor     $a2, $a2, $t1
    addiu   $a3, $a3, 1
    sltiu   $t9, $a3, 1
    addu    $a2, $a2, $t9

.Lsigned_long_remainder_sign:
    and     $v1, $v1, $t0
    beqz    $v1, unsigned_long_remainder
     nop
    bnez    $a2, .Lsigned_long_remainder_wide
     nop

    /* The narrow helper returns its remainder in t1. Both helpers
     * preserve t5 so the call needs no stack frame. */
    addu    $t5, $ra, $zero
    jal     divide_long_by_word
     nop
    addu    $ra, $t5, $zero
    addu    $v1, $t1, $zero
    j       .Lsigned_long_remainder_negate
     xor    $v0, $v0, $v0

.Lsigned_long_remainder_wide:
    addu    $t5, $ra, $zero
    jal     divide_long_by_wide
     nop
    addu    $ra, $t5, $zero
    addu    $v1, $a1, $zero
    addu    $v0, $a0, $zero

.Lsigned_long_remainder_negate:
    addiu   $a3, $zero, -1
    xor     $v1, $v1, $a3
    xor     $v0, $v0, $a3
    addiu   $v1, $v1, 1
    sltiu   $t9, $v1, 1
    jr      $ra
     addu   $v0, $v0, $t9
