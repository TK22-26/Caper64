/* Accumulate each dot product as a pair of 32-bit words. A carry out
 * of the low word increments the high word before the Q12 shift. */
    lw      $a3, 0($a1)
    lw      $t0, 4($a1)
    lw      $t1, 8($a1)
    lw      $t2, 0($a0)
    lw      $t3, 4($a0)
    nop

    mult    $a3, $t2
    lw      $t5, 16($a0)
    mflo    $v0
    mfhi    $v1
    nop
    lw      $t4, 8($a0)
    nop
    mult    $t0, $t3
    lw      $t6, 20($a0)
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t7, $v0, $t8
    nop
    mult    $t1, $t4
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t7
    lw      $t7, 24($a0)
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t2, $v0, $t8

    mult    $a3, $t5
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t2
    srl     $v0, $v0, 12
    sll     $v1, $v1, 20
    or      $v0, $v0, $v1
    sw      $v0, 0($a2)
    mflo    $v0
    mfhi    $v1
    nop
    nop
    nop
    mult    $t0, $t6
    lw      $t2, 32($a0)
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t3, $v0, $t8
    nop
    mult    $t1, $t7
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t3
    lw      $t3, 36($a0)
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t4, $v0, $t8
    nop

    mult    $a3, $t2
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t4
    lw      $t4, 40($a0)
    srl     $v0, $v0, 12
    sll     $v1, $v1, 20
    mflo    $t8
    mfhi    $t9
    or      $v0, $v0, $v1
    sw      $v0, 4($a2)
    nop
    mult    $t0, $t3
    mflo    $v0
    mfhi    $v1
    addu    $v0, $v0, $t8
    sltu    $t2, $v0, $t8
    nop
    mult    $t1, $t4
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t2
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t2, $v0, $t8
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t2
    srl     $v0, $v0, 12
    sll     $v1, $v1, 20
    or      $v0, $v0, $v1
    jr      $ra
     sw     $v0, 8($a2)
