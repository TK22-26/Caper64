/* The two division leaves preserve T5 but return their remainders in
 * different registers. Restore RA and adapt each result to o32 V0/V1. */
    bne     $a2, $zero, .Lunsigned_long_remainder_wide
     nop
    addu    $t5, $ra, $zero
    jal     divide_long_by_word
     nop
    addu    $ra, $t5, $zero
    addu    $v1, $t1, $zero
    jr      $ra
     xor    $v0, $v0, $v0

.Lunsigned_long_remainder_wide:
    addu    $t5, $ra, $zero
    jal     divide_long_by_wide
     nop
    addu    $ra, $t5, $zero
    addu    $v1, $a1, $zero
    jr      $ra
     addu   $v0, $a0, $zero
