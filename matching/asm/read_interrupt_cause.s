/* Read the pending interrupt and exception bits from COP0 Cause. */
    mfc0    $v0, $13
    jr      $ra
     nop
