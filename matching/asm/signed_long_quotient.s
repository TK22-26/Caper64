/* Preserve the sign difference and take the magnitude of each o32 pair. */
    lui     $t0, 0x8000
    addu    $v1, $a0, $zero
    xor     $v1, $v1, $a2
    and     $t9, $t0, $a0
    beq     $t9, $zero, .Lsigned_long_quotient_divisor
     nop
    addiu   $t1, $zero, -1
    xor     $a1, $a1, $t1
    xor     $a0, $a0, $t1
    addiu   $a1, $a1, 1
    sltiu   $t9, $a1, 1
    addu    $a0, $a0, $t9

.Lsigned_long_quotient_divisor:
    and     $t9, $t0, $a2
    beq     $t9, $zero, .Lsigned_long_quotient_sign
     nop
    addiu   $t1, $zero, -1
    xor     $a3, $a3, $t1
    xor     $a2, $a2, $t1
    addiu   $a3, $a3, 1
    sltiu   $t9, $a3, 1
    addu    $a2, $a2, $t9

    /* Equal signs can tail-call the unsigned routine. For opposite signs
     * both division leaves preserve T5 as a private return-address slot. */
.Lsigned_long_quotient_sign:
    and     $v1, $v1, $t0
    beq     $v1, $zero, unsigned_long_quotient
     nop
    bne     $a2, $zero, .Lsigned_long_quotient_wide
     nop
    addu    $t5, $ra, $zero
    jal     divide_long_by_word
     nop
    j       .Lsigned_long_quotient_negate
     addu   $ra, $t5, $zero
.Lsigned_long_quotient_wide:
    addu    $t5, $ra, $zero
    jal     divide_long_by_wide
     nop
    addu    $ra, $t5, $zero
.Lsigned_long_quotient_negate:
    addiu   $a3, $zero, -1
    xor     $v1, $v1, $a3
    xor     $v0, $v0, $a3
    addiu   $v1, $v1, 1
    sltiu   $t9, $v1, 1
    jr      $ra
     addu   $v0, $v0, $t9
