/* The exception handler uses the high temporary registers for queue work.
 * A0 is the queue head, A1 the new thread. T9 points to the link to replace.
 * The tail sentinel has priority -1. Skip peers to preserve FIFO order. */
    addu    $t9, $a0, $zero
    lw      $t8, 0($a0)
    lw      $t7, 4($a1)
    lw      $t6, 4($t8)
    slt     $at, $t6, $t7
    bne     $at, $zero, .Lenqueue_thread_insert
     nop
.Lenqueue_thread_next:
    addu    $t9, $t8, $zero
    lw      $t8, 0($t8)
    lw      $t6, 4($t8)
    slt     $at, $t6, $t7
    beq     $at, $zero, .Lenqueue_thread_next
     nop

.Lenqueue_thread_insert:
    lw      $t8, 0($t9)
    sw      $t8, 0($a1)
    sw      $a1, 0($t9)
    jr      $ra
     sw     $a0, 8($a1)
