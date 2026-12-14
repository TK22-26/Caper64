/* Cooperative yield saves the running thread's callee-saved registers.
 * The dispatcher returns through EPC, so use RA as the resumption PC and
 * set EXL in the stored COP0 Status. A0 holds the optional wait queue. */
    lui     $a1, %hi(gRunningThread)
    lw      $a1, %lo(gRunningThread)($a1)
    mfc0    $t0, $12
    ori     $t0, $t0, 2
    sw      $t0, 0x118($a1)
    sd      $s0, 0x098($a1)
    sd      $s1, 0x0A0($a1)
    sd      $s2, 0x0A8($a1)
    sd      $s3, 0x0B0($a1)
    sd      $s4, 0x0B8($a1)
    sd      $s5, 0x0C0($a1)
    sd      $s6, 0x0C8($a1)
    sd      $s7, 0x0D0($a1)
    sd      $gp, 0x0E8($a1)
    sd      $sp, 0x0F0($a1)
    sd      $fp, 0x0F8($a1)
    sd      $ra, 0x100($a1)
    sw      $ra, 0x11C($a1)

    /* Save FCSR and the six preserved double registers only for FP users. */
    lw      $k1, 0x18($a1)
    beq     $k1, $zero, .Lsave_thread_context_cpu_mask
     nop
    cfc1    $k1, $31
    nop
    sw      $k1, 0x12C($a1)
    sdc1    $f20, 0x180($a1)
    sdc1    $f22, 0x188($a1)
    sdc1    $f24, 0x190($a1)
    sdc1    $f26, 0x198($a1)
    sdc1    $f28, 0x1A0($a1)
    sdc1    $f30, 0x1A8($a1)

.Lsave_thread_context_cpu_mask:
    lw      $k1, 0x118($a1)
    andi    $t1, $k1, 0xFF00
    beq     $t1, $zero, .Lsave_thread_context_rcp_mask
     nop
    lui     $t0, %hi(gGlobalInterruptMask)
    addiu   $t0, $t0, %lo(gGlobalInterruptMask)
    lw      $t0, 0($t0)
    addiu   $at, $zero, -1
    xor     $t0, $t0, $at
    andi    $t0, $t0, 0xFF00
    or      $t1, $t1, $t0
    lui     $at, 0xFFFF
    ori     $at, $at, 0x00FF
    and     $k1, $k1, $at
    or      $k1, $k1, $t1
    sw      $k1, 0x118($a1)

.Lsave_thread_context_rcp_mask:
    /* Retain saved RCP lines hidden by the current global interrupt mask. */
    lui     $k1, 0xA430
    lw      $k1, 12($k1)
    beq     $k1, $zero, .Lsave_thread_context_queue
     nop
    lui     $k0, %hi(gGlobalInterruptMask)
    addiu   $k0, $k0, %lo(gGlobalInterruptMask)
    lw      $k0, 0($k0)
    srl     $k0, $k0, 16
    addiu   $at, $zero, -1
    xor     $k0, $k0, $at
    andi    $k0, $k0, 0x3F
    lw      $t0, 0x128($a1)
    and     $k0, $k0, $t0
    or      $k1, $k1, $k0

.Lsave_thread_context_queue:
    beq     $a0, $zero, .Lsave_thread_context_dispatch
     sw     $k1, 0x128($a1)
    jal     enqueue_thread
     nop
.Lsave_thread_context_dispatch:
    j       dispatch_thread
     nop
