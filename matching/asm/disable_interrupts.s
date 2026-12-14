/* Return the old COP0 Status.IE bit to the caller. The global interrupt
 * mask may change between the first load and disabling interrupts. */
    lui     $t2, %hi(gGlobalInterruptMask)
    addiu   $t2, $t2, %lo(gGlobalInterruptMask)
    lw      $t3, 0($t2)
    andi    $t3, $t3, 0xFF00
    mfc0    $t0, $12
    addiu   $at, $zero, -2
    and     $t1, $t0, $at
    mtc0    $t1, $12
    andi    $v0, $t0, 1
    lw      $t0, 0($t2)
    andi    $t0, $t0, 0xFF00
    beq     $t0, $t3, .Ldisable_interrupts_done
     lui    $t2, %hi(gRunningThread)

    /* Reconcile the saved status with the new mask, keeping IE clear. */
    addiu   $t2, $t2, %lo(gRunningThread)
    lw      $t1, 0x118($t2)
    andi    $t2, $t1, 0xFF00
    and     $t2, $t2, $t0
    lui     $at, 0xFFFF
    ori     $at, $at, 0x00FF
    and     $t1, $t1, $at
    or      $t1, $t1, $t2
    addiu   $at, $zero, -2
    and     $t1, $t1, $at
    mtc0    $t1, $12
    nop
    nop
.Ldisable_interrupts_done:
    jr      $ra
     nop
