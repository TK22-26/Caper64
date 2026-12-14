/* Write only the upper-left 3x3 of the matrix. */
    lw      $t0, 0($a0)
    lw      $t1, 4($a0)
    lw      $t2, 8($a0)
    sw      $t0,  0($a1)
    sw      $zero, 4($a1)
    sw      $zero, 8($a1)
    sw      $zero, 16($a1)
    sw      $t1, 20($a1)
    sw      $zero, 24($a1)
    sw      $zero, 32($a1)
    sw      $zero, 36($a1)
    jr      $ra
     sw     $t2, 40($a1)
