/* Each result is the low word of the signed square. */
    lw      $t0, 0($a0)
    mult    $t0, $t0
    mflo    $t0
    lw      $t1, 4($a0)
    lw      $t2, 8($a0)
    mult    $t1, $t1
    mflo    $t1
    sw      $t0, 0($a1)
    sw      $t1, 4($a1)
    mult    $t2, $t2
    mflo    $t2
    jr      $ra
     sw     $t2, 8($a1)
