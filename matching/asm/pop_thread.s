/* The dispatcher and event handler call this without a stack frame.
 * Replace the head through T9, returning the removed thread in V0. */
    lw      $v0, 0($a0)
    lw      $t9, 0($v0)
    jr      $ra
     sw     $t9, 0($a0)
