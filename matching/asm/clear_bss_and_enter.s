/* IPL3 enters before the C stack exists. The loaded segment ends at
 * the first BSS word. Clear 0x2E4F0 bytes in doubleword strides. */
    lui     $t0, %hi(gBssStart)
    addiu   $t0, $t0, %lo(gBssStart)
    lui     $t1, %hi(0x2e4f0)
    addiu   $t1, $t1, %lo(0x2e4f0)
.Lclear_bss_and_enter_pair:
    sw      $zero, 0($t0)
    sw      $zero, 4($t0)
    addi    $t0, $t0, 8
    addi    $t1, $t1, -8
    bnez    $t1, .Lclear_bss_and_enter_pair
     nop

    lui     $t2, %hi(start_game_thread)
    addiu   $t2, $t2, %lo(start_game_thread)
    lui     $sp, %hi(gBootStackTop)
    jr      $t2
     addiu  $sp, $sp, %lo(gBootStackTop)
