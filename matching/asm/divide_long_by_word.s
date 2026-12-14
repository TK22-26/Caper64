/* The 32-bit divisor is in A3. This internal division ABI also returns
 * the remainder in T1. T5 must survive to carry the caller's return PC. */
    divu    $zero, $a0, $a3
    bne     $a3, $zero, .Ldivide_long_by_word_high
     nop
    break   7

.Ldivide_long_by_word_high:
    mflo    $t2
    mfhi    $a0
    xor     $t0, $t0, $t0

.Ldivide_long_by_word_reduce:
    beq     $a0, $zero, .Ldivide_long_by_word_low
     nop
    addu    $v1, $a1, $zero
    addu    $v0, $a0, $zero
    addu    $t1, $a3, $zero

    /* Shift the residual dividend and divisor together. Round the shifted
     * divisor up so that each estimate can be subtracted without underflow. */
.Ldivide_long_by_word_scale:
    sll     $t9, $v0, 31
    srl     $v1, $v1, 1
    or      $v1, $v1, $t9
    srl     $v0, $v0, 1
    bne     $v0, $zero, .Ldivide_long_by_word_scale
     srl    $t1, $t1, 1
    addiu   $t1, $t1, 1
    divu    $zero, $v1, $t1
    bne     $t1, $zero, .Ldivide_long_by_word_accumulate
     nop
    break   7

.Ldivide_long_by_word_accumulate:
    mflo    $v1
    xor     $v0, $v0, $v0
    addu    $t0, $t0, $v1
    sltu    $t9, $t0, $v1
    addu    $t2, $t2, $v0
    addu    $t2, $t2, $t9
    nop
    multu   $v1, $a3
    mflo    $v1
    mfhi    $v0
    sltu    $t9, $a1, $v1
    subu    $a1, $a1, $v1
    subu    $a0, $a0, $v0
    j       .Ldivide_long_by_word_reduce
     subu   $a0, $a0, $t9

.Ldivide_long_by_word_low:
    divu    $zero, $a1, $a3
    bne     $a3, $zero, .Ldivide_long_by_word_finish
     nop
    break   7
.Ldivide_long_by_word_finish:
    mflo    $v1
    mfhi    $t1
    xor     $v0, $v0, $v0
    addu    $v1, $v1, $t0
    sltu    $t9, $v1, $t0
    addu    $v0, $v0, $t2
    jr      $ra
     addu   $v0, $v0, $t9
