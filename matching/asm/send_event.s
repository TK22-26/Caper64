/* Called from the exception handler without a C stack. s2 holds the
 * interrupted dispatcher's link. a0 is the byte offset of the event. */
    addu    $s2, $ra, $zero
    lui     $t2, %hi(gEventBindings)
    addiu   $t2, $t2, %lo(gEventBindings)
    addu    $t2, $t2, $a0
    lw      $t1, 0($t2)
    beqz    $t1, .Lsend_event_done
     nop

    /* Drop the message when the queue is full. Calculate the tail as
     * (first + valid) modulo capacity, retaining the runtime's traps. */
    lw      $t3, 8($t1)
    lw      $t4, 16($t1)
    slt     $at, $t3, $t4
    beqz    $at, .Lsend_event_done
     nop
    lw      $t5, 12($t1)
    addu    $t5, $t5, $t3
    div     $zero, $t5, $t4
    bnez    $t4, .Lsend_event_nonzero
     nop
    break   7
.Lsend_event_nonzero:
    addiu   $at, $zero, -1
    bne     $t4, $at, .Lsend_event_slot
     lui    $at, 0x8000
    bne     $t5, $at, .Lsend_event_slot
     nop
    break   6
.Lsend_event_slot:
    mfhi    $t5
    lw      $t4, 20($t1)
    addiu   $at, $zero, 4
    mult    $t5, $at
    mflo    $t5
    addu    $t4, $t4, $t5
    lw      $t5, 4($t2)
    sw      $t5, 0($t4)
    addiu   $t2, $t3, 1
    sw      $t2, 8($t1)

    /* Wake the highest priority receiver, if one is waiting. */
    lw      $t2, 0($t1)
    lw      $t3, 0($t2)
    beqz    $t3, .Lsend_event_done
     nop
    jal     pop_thread
     addu   $a0, $t1, $zero
    addu    $t2, $v0, $zero
    addu    $a1, $t2, $zero
    lui     $a0, %hi(gRunQueue)
    jal     enqueue_thread
     addiu  $a0, $a0, %lo(gRunQueue)
.Lsend_event_done:
    jr      $s2
     nop
