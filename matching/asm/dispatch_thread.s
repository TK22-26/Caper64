/* Select the next runnable thread. From here until eret only k0 and
 * k1 are available once a user register has been restored. */
    lui     $a0, %hi(gRunQueue)
    jal     pop_thread
     addiu  $a0, $a0, %lo(gRunQueue)
    lui     $at, %hi(gRunningThread)
    sw      $v0, %lo(gRunningThread)($at)
    addiu   $t0, $zero, 4
    sh      $t0, 16($v0)
    addu    $k0, $v0, $zero

    /* Restrict the saved CPU interrupt bits to the global mask. */
    lw      $k1, 280($k0)
    lui     $t0, %hi(gGlobalInterruptMask)
    addiu   $t0, $t0, %lo(gGlobalInterruptMask)
    lw      $t0, 0($t0)
    andi    $t0, $t0, 0xff00
    andi    $t1, $k1, 0xff00
    and     $t1, $t1, $t0
    lui     $at, 0xffff
    ori     $at, $at, 0x00ff
    and     $k1, $k1, $at
    or      $k1, $k1, $t1
    mtc0    $k1, $12

    ld      $at,  32($k0)
    ld      $v0,  40($k0)
    ld      $v1,  48($k0)
    ld      $a0,  56($k0)
    ld      $a1,  64($k0)
    ld      $a2,  72($k0)
    ld      $a3,  80($k0)
    ld      $t0,  88($k0)
    ld      $t1,  96($k0)
    ld      $t2, 104($k0)
    ld      $t3, 112($k0)
    ld      $t4, 120($k0)
    ld      $t5, 128($k0)
    ld      $t6, 136($k0)
    ld      $t7, 144($k0)
    ld      $s0, 152($k0)
    ld      $s1, 160($k0)
    ld      $s2, 168($k0)
    ld      $s3, 176($k0)
    ld      $s4, 184($k0)
    ld      $s5, 192($k0)
    ld      $s6, 200($k0)
    ld      $s7, 208($k0)
    ld      $t8, 216($k0)
    ld      $t9, 224($k0)
    ld      $gp, 232($k0)
    ld      $sp, 240($k0)
    ld      $fp, 248($k0)
    ld      $ra, 256($k0)
    ld      $k1, 264($k0)
    mtlo    $k1
    ld      $k1, 272($k0)
    mthi    $k1
    lw      $k1, 284($k0)
    mtc0    $k1, $14

    /* The coprocessor-unusable path marks a thread on first FPU use. */
    lw      $k1, 24($k0)
    beqz    $k1, .Ldispatch_thread_mi
     nop
    lw      $k1, 300($k0)
    ctc1    $k1, $31
    ldc1    $f0,  304($k0)
    ldc1    $f2,  312($k0)
    ldc1    $f4,  320($k0)
    ldc1    $f6,  328($k0)
    ldc1    $f8,  336($k0)
    ldc1    $f10, 344($k0)
    ldc1    $f12, 352($k0)
    ldc1    $f14, 360($k0)
    ldc1    $f16, 368($k0)
    ldc1    $f18, 376($k0)
    ldc1    $f20, 384($k0)
    ldc1    $f22, 392($k0)
    ldc1    $f24, 400($k0)
    ldc1    $f26, 408($k0)
    ldc1    $f28, 416($k0)
    ldc1    $f30, 424($k0)

.Ldispatch_thread_mi:
    /* Convert six requested RCP mask bits to paired MI set/clear bits. */
    lw      $k1, 296($k0)
    lui     $k0, %hi(gGlobalInterruptMask)
    addiu   $k0, $k0, %lo(gGlobalInterruptMask)
    lw      $k0, 0($k0)
    srl     $k0, $k0, 16
    and     $k1, $k1, $k0
    sll     $k1, $k1, 1
    lui     $k0, %hi(gMiMaskCommands)
    addiu   $k0, $k0, %lo(gMiMaskCommands)
    addu    $k1, $k1, $k0
    lhu     $k1, 0($k1)
    lui     $k0, 0xa430
    ori     $k0, $k0, 12
    sw      $k1, 0($k0)
    nop
    nop
    nop
    nop
    eret
