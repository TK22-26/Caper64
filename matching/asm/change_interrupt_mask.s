/* Reconstruct the previous CPU and RCP masks, including lines temporarily
 * disabled by the global mask. Status.IE survives the update. */
    mfc0    $t4, $12
    andi    $v0, $t4, 0xFF01
    lui     $t0, %hi(gGlobalInterruptMask)
    addiu   $t0, $t0, %lo(gGlobalInterruptMask)
    lw      $t3, 0($t0)
    addiu   $at, $zero, -1
    xor     $t0, $t3, $at
    andi    $t0, $t0, 0xFF00
    or      $v0, $v0, $t0
    lui     $t2, 0xA430
    lw      $t2, 12($t2)
    beq     $t2, $zero, .Lchange_interrupt_mask_pack
     srl    $t1, $t3, 16
    addiu   $at, $zero, -1
    xor     $t1, $t1, $at
    andi    $t1, $t1, 0x3F
    or      $t2, $t2, $t1
.Lchange_interrupt_mask_pack:
    sll     $t2, $t2, 16
    or      $v0, $v0, $t2

    /* MI_INTR_MASK takes a clear/set command pair for each of six lines. */
    lui     $at, 0x003F
    and     $t0, $a0, $at
    and     $t0, $t0, $t3
    srl     $t0, $t0, 15
    lui     $t2, %hi(gMiMaskCommands)
    addu    $t2, $t2, $t0
    lhu     $t2, %lo(gMiMaskCommands)($t2)
    lui     $at, 0xA430
    sw      $t2, 12($at)

    /* Install the enabled CPU lines in COP0 Status.IM. */
    andi    $t0, $a0, 0xFF01
    andi    $t1, $t3, 0xFF00
    and     $t0, $t0, $t1
    lui     $at, 0xFFFF
    ori     $at, $at, 0x00FF
    and     $t4, $t4, $at
    or      $t4, $t4, $t0
    mtc0    $t4, $12
    nop
    nop
    jr      $ra
     nop
