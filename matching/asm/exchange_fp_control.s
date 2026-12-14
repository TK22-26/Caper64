/* Swap FCSR, preserving the caller's previous rounding mode and flags. */
    cfc1    $v0, $31
    ctc1    $a0, $31
    jr      $ra
     nop
