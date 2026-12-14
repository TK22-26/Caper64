/* This is a continuation of exception_handler, physically after
 * send_event. Only COP1 can be enabled lazily. For another coprocessor
 * rejoin the fault path at instruction 339 of the handler. */
    lui     $at, 0x3000
    and     $t1, $t0, $at
    srl     $t1, $t1, 28
    addiu   $t2, $zero, 1
    bne     $t1, $t2, exception_handler+0x54c
     nop

    /* Enable CU1 in the saved status and requeue the interrupted thread. */
    addiu   $t1, $zero, 1
    sw      $t1, 24($k0)
    lw      $k1, 280($k0)
    lui     $at, 0x2000
    or      $k1, $k1, $at
    b       exception_handler+0x534
     sw     $k1, 280($k0)
