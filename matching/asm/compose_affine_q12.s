.include "q12.inc"

/* Compose the two bases, then rotate the right-hand translation
 * through the left-hand basis and add the left-hand translation. */
    multiply_rows 1

    lw      $a3, 48($a1)
    lw      $t0, 52($a1)
    lw      $t1, 56($a1)
    lw      $t2, 0($a0)
    lw      $t3, 4($a0)
    lw      $t4, 8($a0)
    nop
    mult    $a3, $t2
    lw      $t5, 16($a0)
    mflo    $v0
    mfhi    $v1
    nop
    nop
    nop
    mult    $t0, $t3
    lw      $t6, 20($a0)
    /* Both cartridges read LO twice here. Changing the second read
     * to HI would alter the upper bits of the X translation. */
    mflo    $t8
    mflo    $t9
    addu    $v0, $v0, $t8
    sltu    $t7, $v0, $t8
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t7
    nop
    mult    $t1, $t4
    lw      $t7, 24($a0)
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t2, $v0, $t8
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t2
    mult    $a3, $t5
    srl     $v0, $v0, 12
    sll     $v1, $v1, 20
    or      $v0, $v0, $v1
    lw      $t9, 48($a0)
    addu    $v0, $v0, $t9
    sw      $v0, 48($a2)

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
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t3
    nop
    mult    $t1, $t7
    lw      $t3, 36($a0)
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t4, $v0, $t8
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t4
    nop
    mult    $a3, $t2
    lw      $t4, 40($a0)
    srl     $v0, $v0, 12
    sll     $v1, $v1, 20
    or      $v0, $v0, $v1
    lw      $t9, 52($a0)
    addu    $v0, $v0, $t9
    sw      $v0, 52($a2)

    mflo    $v0
    mfhi    $v1
    nop
    nop
    mult    $t0, $t3
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t2, $v0, $t8
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t2
    nop
    mult    $t1, $t4
    mflo    $t8
    mfhi    $t9
    addu    $v0, $v0, $t8
    sltu    $t2, $v0, $t8
    addu    $v1, $v1, $t9
    addu    $v1, $v1, $t2
    srl     $v0, $v0, 12
    sll     $v1, $v1, 20
    or      $v0, $v0, $v1
    lw      $t9, 56($a0)
    addu    $v0, $v0, $t9
    sw      $v0, 56($a2)
    finish_matrix
