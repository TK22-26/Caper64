/* On exception only k0 and k1 are free. Spill the first temporaries to
 * scratch before looking up the running thread and taking its context. */
    lui     $k0, %hi(gExceptionScratch)
    addiu   $k0, $k0, %lo(gExceptionScratch)
    sd      $at, 32($k0)
    mfc0    $k1, $12
    sw      $k1, 280($k0)
    addiu   $at, $zero, -4
    and     $k1, $k1, $at
    mtc0    $k1, $12
    sd      $t0, 88($k0)
    sd      $t1, 96($k0)
    sd      $t2, 104($k0)
    sw      $zero, 24($k0)
    mfc0    $t0, $13
    addu    $t0, $k0, $zero
    lui     $k0, %hi(gRunningThread)
    lw      $k0, %lo(gRunningThread)($k0)
    ld      $t1, 32($t0)
    sd      $t1, 32($k0)
    ld      $t1, 280($t0)
    sd      $t1, 280($k0)
    ld      $t1, 88($t0)
    sd      $t1, 88($k0)
    ld      $t1, 96($t0)
    sd      $t1, 96($k0)
    ld      $t1, 104($t0)
    sd      $t1, 104($k0)

    sd      $v0,  40($k0)
    sd      $v1,  48($k0)
    sd      $a0,  56($k0)
    sd      $a1,  64($k0)
    sd      $a2,  72($k0)
    sd      $a3,  80($k0)
    sd      $t3, 112($k0)
    sd      $t4, 120($k0)
    sd      $t5, 128($k0)
    sd      $t6, 136($k0)
    sd      $t7, 144($k0)
    sd      $s0, 152($k0)
    sd      $s1, 160($k0)
    sd      $s2, 168($k0)
    sd      $s3, 176($k0)
    sd      $s4, 184($k0)
    sd      $s5, 192($k0)
    sd      $s6, 200($k0)
    sd      $s7, 208($k0)
    sd      $t8, 216($k0)
    sd      $t9, 224($k0)
    sd      $gp, 232($k0)
    sd      $sp, 240($k0)
    sd      $fp, 248($k0)
    sd      $ra, 256($k0)
    mflo    $t0
    sd      $t0, 264($k0)
    mfhi    $t0
    sd      $t0, 272($k0)

    /* Keep the thread's requested mask in memory. Only consider currently
     * enabled interrupt lines when dispatching this exception. */
    lw      $k1, 280($k0)
    andi    $t1, $k1, 0xff00
    beqz    $t1, .Lexception_save_rcp
     nop
    lui     $t0, %hi(gGlobalInterruptMask)
    addiu   $t0, $t0, %lo(gGlobalInterruptMask)
    lw      $t0, 0($t0)
    addiu   $at, $zero, -1
    xor     $t2, $t0, $at
    andi    $t2, $t2, 0xff00
    or      $t4, $t1, $t2
    lui     $at, 0xffff
    ori     $at, $at, 0x00ff
    and     $t3, $k1, $at
    or      $t3, $t3, $t4
    sw      $t3, 280($k0)
    andi    $t0, $t0, 0xff00
    and     $t1, $t1, $t0
    lui     $at, 0xffff
    ori     $at, $at, 0x00ff
    and     $k1, $k1, $at
    or      $k1, $k1, $t1

.Lexception_save_rcp:
    lui     $t1, 0xa430
    lw      $t1, 12($t1)
    beqz    $t1, .Lexception_save_pc
     nop
    lui     $t0, %hi(gGlobalInterruptMask)
    addiu   $t0, $t0, %lo(gGlobalInterruptMask)
    lw      $t0, 0($t0)
    srl     $t0, $t0, 16
    addiu   $at, $zero, -1
    xor     $t0, $t0, $at
    andi    $t0, $t0, 0x3f
    lw      $t4, 296($k0)
    and     $t0, $t0, $t4
    or      $t1, $t1, $t0

.Lexception_save_pc:
    sw      $t1, 296($k0)
    mfc0    $t0, $14
    sw      $t0, 284($k0)
    lw      $t0, 24($k0)
    beqz    $t0, .Lexception_route
     nop
    cfc1    $t0, $31
    nop
    sw      $t0, 300($k0)
    sdc1    $f0,  304($k0)
    sdc1    $f2,  312($k0)
    sdc1    $f4,  320($k0)
    sdc1    $f6,  328($k0)
    sdc1    $f8,  336($k0)
    sdc1    $f10, 344($k0)
    sdc1    $f12, 352($k0)
    sdc1    $f14, 360($k0)
    sdc1    $f16, 368($k0)
    sdc1    $f18, 376($k0)
    sdc1    $f20, 384($k0)
    sdc1    $f22, 392($k0)
    sdc1    $f24, 400($k0)
    sdc1    $f26, 408($k0)
    sdc1    $f28, 416($k0)
    sdc1    $f30, 424($k0)

.Lexception_route:
    mfc0    $t0, $13
    sw      $t0, 288($k0)
    addiu   $t1, $zero, 2
    sh      $t1, 16($k0)
    andi    $t1, $t0, 0x7c
    addiu   $t2, $zero, 36
    beq     $t1, $t2, .Lexception_break
     nop
    addiu   $t2, $zero, 44
    beq     $t1, $t2, coprocessor_unusable
     nop
    addiu   $t2, $zero, 0
    bne     $t1, $t2, .Lexception_fault
     nop
    and     $s0, $k1, $t0

.Lexception_next:
    /* The upper and lower nibbles use different priority lookup tables.
     * Each result is a byte offset into the interrupt dispatch table. */
    andi    $t1, $s0, 0xff00
    srl     $t2, $t1, 12
    bnez    $t2, .Lexception_lookup
     nop
    srl     $t2, $t1, 8
    addi    $t2, $t2, 16
.Lexception_lookup:
    lui     $at, %hi(.Linterrupt_priority)
    addu    $at, $at, $t2
    lbu     $t2, %lo(.Linterrupt_priority)($at)
    lui     $at, %hi(.Linterrupt_handlers)
    addu    $at, $at, $t2
    lw      $t2, %lo(.Linterrupt_handlers)($at)
    jr      $t2
     nop

.Lexception_ip5:
    addiu   $at, $zero, -8193
    b       .Lexception_next
     and    $s0, $s0, $at
.Lexception_ip6:
    addiu   $at, $zero, -16385
    b       .Lexception_next
     and    $s0, $s0, $at
.Lexception_timer:
    mfc0    $t1, $11
    mtc0    $t1, $11
    addiu   $a0, $zero, 24
    jal     send_event
     nop
    lui     $at, 0xffff
    ori     $at, $at, 0x7fff
    b       .Lexception_next
     and    $s0, $s0, $at

.Lexception_cart:
    addiu   $at, $zero, -2049
    and     $s0, $s0, $at
    lui     $t1, %hi(gHardwareInterruptCallbacks)
    addiu   $t1, $t1, %lo(gHardwareInterruptCallbacks)
    addi    $t1, $t1, 8
    lw      $t2, 0($t1)
    beqz    $t2, .Lexception_send_cart
     nop
    jalr    $t2
     lw     $sp, 4($t1)
    beqz    $v0, .Lexception_send_cart
     nop
    b       .Lexception_reschedule
     nop
.Lexception_send_cart:
    jal     send_event
     addiu  $a0, $zero, 16
    b       .Lexception_next
     nop

.Lexception_rcp:
    /* The six RCP devices share IP2. Service each pending device once
     * before returning to the CPU priority scan. */
    lui     $s1, 0xa430
    lw      $s1, 8($s1)
    lui     $t0, %hi(gGlobalInterruptMask)
    addiu   $t0, $t0, %lo(gGlobalInterruptMask)
    lw      $t0, 0($t0)
    srl     $t0, $t0, 16
    and     $s1, $s1, $t0

    /* SP status distinguishes task completion from a break. */
    andi    $t1, $s1, 1
    beqz    $t1, .Lexception_vi
     nop
    andi    $s1, $s1, 0x3e
    lui     $t4, 0xa404
    lw      $t4, 16($t4)
    ori     $t1, $zero, 0x8008
    lui     $at, 0xa404
    sw      $t1, 16($at)
    andi    $t4, $t4, 0x300
    beqz    $t4, .Lexception_sp_break
     nop
    jal     send_event
     addiu  $a0, $zero, 32
    beqz    $s1, .Lexception_rcp_done
     nop
    b       .Lexception_vi
     nop
.Lexception_sp_break:
    jal     send_event
     addiu  $a0, $zero, 88
    beqz    $s1, .Lexception_rcp_done
     nop

.Lexception_vi:
    andi    $t1, $s1, 8
    beqz    $t1, .Lexception_ai
     nop
    andi    $s1, $s1, 0x37
    lui     $at, 0xa440
    sw      $zero, 16($at)
    jal     send_event
     addiu  $a0, $zero, 56
    beqz    $s1, .Lexception_rcp_done
     nop
.Lexception_ai:
    andi    $t1, $s1, 4
    beqz    $t1, .Lexception_si
     nop
    andi    $s1, $s1, 0x3b
    addiu   $t1, $zero, 1
    lui     $at, 0xa450
    sw      $t1, 12($at)
    jal     send_event
     addiu  $a0, $zero, 48
    beqz    $s1, .Lexception_rcp_done
     nop
.Lexception_si:
    andi    $t1, $s1, 2
    beqz    $t1, .Lexception_pi
     nop
    andi    $s1, $s1, 0x3d
    lui     $at, 0xa480
    sw      $zero, 24($at)
    jal     send_event
     addiu  $a0, $zero, 40
    beqz    $s1, .Lexception_rcp_done
     nop
.Lexception_pi:
    /* Allow a registered PI callback to consume this event. */
    andi    $t1, $s1, 0x10
    beqz    $t1, .Lexception_dp
     nop
    andi    $s1, $s1, 0x2f
    addiu   $t1, $zero, 2
    lui     $at, 0xa460
    sw      $t1, 16($at)
    lui     $t1, %hi(gPiInterruptCallback)
    addiu   $t1, $t1, %lo(gPiInterruptCallback)
    lw      $t2, 0($t1)
    beqz    $t2, .Lexception_send_pi
     nop
    lw      $sp, 4($t1)
    jalr    $t2
     addu   $a0, $v0, $zero
    bnez    $v0, .Lexception_pi_done
     nop
.Lexception_send_pi:
    jal     send_event
     addiu  $a0, $zero, 64
.Lexception_pi_done:
    beqz    $s1, .Lexception_rcp_done
     nop
.Lexception_dp:
    andi    $t1, $s1, 0x20
    beqz    $t1, .Lexception_rcp_done
     nop
    andi    $s1, $s1, 0x1f
    addiu   $t1, $zero, 0x800
    lui     $at, 0xa430
    sw      $t1, 0($at)
    jal     send_event
     addiu  $a0, $zero, 72
.Lexception_rcp_done:
    addiu   $at, $zero, -1025
    b       .Lexception_next
     and    $s0, $s0, $at

.Lexception_prenmi:
    /* Send the reset notification only once. Mask IP4 on both the
     * interrupted thread and the head of the run queue. */
    lw      $k1, 280($k0)
    addiu   $at, $zero, -4097
    and     $k1, $k1, $at
    sw      $k1, 280($k0)
    lui     $t1, %hi(gPreNmiReceived)
    addiu   $t1, $t1, %lo(gPreNmiReceived)
    lw      $t2, 0($t1)
    beqz    $t2, .Lexception_notify_reset
     nop
    addiu   $at, $zero, -4097
    b       .Lexception_reschedule
     and    $s0, $s0, $at
.Lexception_notify_reset:
    addiu   $t2, $zero, 1
    sw      $t2, 0($t1)
    jal     send_event
     addiu  $a0, $zero, 112
    addiu   $at, $zero, -4097
    and     $s0, $s0, $at
    lui     $t2, %hi(gRunQueue)
    lw      $t2, %lo(gRunQueue)($t2)
    lw      $k1, 280($t2)
    addiu   $at, $zero, -4097
    and     $k1, $k1, $at
    b       .Lexception_reschedule
     sw     $k1, 280($t2)

.Lexception_sw2:
    addiu   $at, $zero, -513
    and     $t0, $t0, $at
    mtc0    $t0, $13
    addiu   $a0, $zero, 8
    jal     send_event
     nop
    addiu   $at, $zero, -513
    b       .Lexception_next
     and    $s0, $s0, $at
.Lexception_sw1:
    addiu   $at, $zero, -257
    and     $t0, $t0, $at
    mtc0    $t0, $13
    addiu   $a0, $zero, 0
    jal     send_event
     nop
    addiu   $at, $zero, -257
    b       .Lexception_next
     and    $s0, $s0, $at

.Lexception_break:
    addiu   $t1, $zero, 1
    sh      $t1, 18($k0)
    jal     send_event
     addiu  $a0, $zero, 80
    b       .Lexception_reschedule
     nop

.Lexception_reschedule:
    lw      $t1, 4($k0)
    lui     $t2, %hi(gRunQueue)
    lw      $t2, %lo(gRunQueue)($t2)
    lw      $t3, 4($t2)
    slt     $at, $t1, $t3
    beqz    $at, .Lexception_front
     nop
    addu    $a1, $k0, $zero
    lui     $a0, %hi(gRunQueue)
    jal     enqueue_thread
     addiu  $a0, $a0, %lo(gRunQueue)
    j       dispatch_thread
     nop

.Lexception_front:
    /* No higher priority thread woke up. Restore this one first. */
    lui     $t1, %hi(gRunQueue)
    addiu   $t1, $t1, %lo(gRunQueue)
    lw      $t2, 0($t1)
    sw      $t2, 0($k0)
    j       dispatch_thread
     sw     $k0, 0($t1)

.Lexception_fault:
    lui     $at, %hi(gFaultedThread)
    sw      $k0, %lo(gFaultedThread)($at)
    addiu   $t1, $zero, 1
    sh      $t1, 16($k0)
    addiu   $t1, $zero, 2
    sh      $t1, 18($k0)
    mfc0    $t2, $8
    sw      $t2, 292($k0)
    jal     send_event
     addiu  $a0, $zero, 96
    j       dispatch_thread
     nop

.section .rodata
/* The highest pending bit selects a handler. The high nibble is checked
 * first. A zero low nibble selects the rescheduler. The indices are byte
 * offsets into the array of 32-bit handler addresses below. */
.Linterrupt_priority:
    .byte 0*4, 5*4, 6*4, 6*4, 7*4, 7*4, 7*4, 7*4
    .byte 8*4, 8*4, 8*4, 8*4, 8*4, 8*4, 8*4, 8*4
    .byte 0*4, 1*4, 2*4, 2*4, 3*4, 3*4, 3*4, 3*4
    .byte 4*4, 4*4, 4*4, 4*4, 4*4, 4*4, 4*4, 4*4
.Linterrupt_handlers:
    .word .Lexception_reschedule
    .word .Lexception_sw1
    .word .Lexception_sw2
    .word .Lexception_rcp
    .word .Lexception_cart
    .word .Lexception_prenmi
    .word .Lexception_ip5
    .word .Lexception_ip6
    .word .Lexception_timer
