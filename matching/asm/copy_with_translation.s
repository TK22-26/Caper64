/* Update the packed translation in both matrices and reuse the rest
 * of the source. The two pointers can point to the same matrix. */
    lw      $t7, 0($a0)
    lw      $a3, 4($a0)
    lw      $t0, 8($a0)
    ori     $t8, $zero, 0xffff
    sll     $t9, $t8, 16
    addiu   $t1, $zero, 4096
    sll     $t7, $t7, 4
    sll     $a3, $a3, 4
    sll     $t1, $t1, 4
    sll     $t0, $t0, 4
    and     $t2, $t7, $t9
    srl     $t3, $a3, 16
    or      $t2, $t2, $t3
    sw      $t2, 24($a1)
    sw      $t2, 24($a2)
    and     $t3, $t0, $t9
    srl     $t4, $t1, 16
    or      $t3, $t3, $t4
    sw      $t3, 28($a1)
    sw      $t3, 28($a2)
    and     $t4, $a3, $t8
    sll     $t5, $t7, 16
    or      $t4, $t4, $t5
    sw      $t4, 56($a1)
    sw      $t4, 56($a2)
    and     $t6, $t1, $t8
    sll     $t5, $t0, 16
    or      $t5, $t5, $t6
    sw      $t5, 60($a1)
    sw      $t5, 60($a2)

    lw      $v0,  0($a1)
    lw      $v1,  4($a1)
    lw      $a0,  8($a1)
    lw      $a3, 12($a1)
    lw      $t0, 16($a1)
    lw      $t1, 20($a1)
    sw      $v0,  0($a2)
    sw      $v1,  4($a2)
    sw      $a0,  8($a2)
    sw      $a3, 12($a2)
    sw      $t0, 16($a2)
    sw      $t1, 20($a2)

    lw      $t2, 32($a1)
    lw      $t3, 36($a1)
    lw      $t4, 40($a1)
    lw      $t5, 44($a1)
    lw      $t6, 48($a1)
    lw      $t7, 52($a1)
    sw      $t2, 32($a2)
    sw      $t3, 36($a2)
    sw      $t4, 40($a2)
    sw      $t5, 44($a2)
    sw      $t6, 48($a2)
    jr      $ra
     sw     $t7, 52($a2)
