/* Convert a 4 x 4 float matrix in A0 to the RSP matrix layout at A1.
 * Paired COP1 pipelines use distinct temporaries through TRUNC.W.S so
 * neither conversion depends on the caller's FP rounding mode. */
    lui     $at, 0x4780
    mtc1    $at, $f0
    lui     $t9, 0xFFFF
    addiu   $t8, $a1, 32

.Lpack_fixed_matrix_pair:
    lwc1    $f4, 0($a0)
    mul.s   $f6, $f4, $f0
    trunc.w.s $f8, $f6
    lwc1    $f10, 4($a0)
    mul.s   $f16, $f10, $f0
    trunc.w.s $f18, $f16
    mfc1    $t0, $f8
    mfc1    $t1, $f18

    /* Store each pair of 16.16 values as two packed integer halves,
     * followed 32 bytes later by the corresponding fractional halves. */
    and     $t2, $t0, $t9
    srl     $t3, $t1, 16
    or      $t4, $t2, $t3
    sw      $t4, 0($a1)
    sll     $t5, $t0, 16
    andi    $t6, $t1, 0xFFFF
    or      $t7, $t5, $t6
    sw      $t7, 32($a1)
    addiu   $a1, $a1, 4
    bne     $a1, $t8, .Lpack_fixed_matrix_pair
     addiu  $a0, $a0, 8
    jr      $ra
     nop
