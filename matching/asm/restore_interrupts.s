/* Restore only the saved IE bit without disturbing the current CPU mask. */
    mfc0    $t0, $12
    or      $t0, $t0, $a0
    mtc0    $t0, $12
    nop
    nop
    jr      $ra
     nop
