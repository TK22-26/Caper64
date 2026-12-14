/* Form VPN2 while preserving the ASID. The high bit of Index reports
 * a failed probe. Keep the pipeline delay before each TLB operation. */
    mfc0    $t0, $10
    andi    $t1, $t0, 0xff
    addiu   $at, $zero, -8192
    and     $t2, $a0, $at
    or      $t1, $t1, $t2
    mtc0    $t1, $10
    nop
    nop
    nop
    tlbp
    nop
    nop
    mfc0    $t3, $0
    lui     $at, 0x8000
    and     $t3, $t3, $at
    bnez    $t3, .Lprobe_virtual_address_miss
     nop

    tlbr
    nop
    nop
    nop
    mfc0    $t3, $5
    addi    $t3, $t3, 8192
    srl     $t3, $t3, 1
    and     $t4, $t3, $a0
    bnez    $t4, .Lprobe_virtual_address_odd
     addi   $t3, $t3, -1
    mfc0    $v0, $2
    b       .Lprobe_virtual_address_check
     nop
.Lprobe_virtual_address_odd:
    mfc0    $v0, $3
.Lprobe_virtual_address_check:
    andi    $t5, $v0, 2
    beqz    $t5, .Lprobe_virtual_address_miss
     nop

    /* Combine the physical frame with the within-page byte offset. */
    lui     $at, 0x3fff
    ori     $at, $at, 0xffc0
    and     $v0, $v0, $at
    sll     $v0, $v0, 6
    and     $t5, $a0, $t3
    add     $v0, $v0, $t5
    b       .Lprobe_virtual_address_done
     nop
.Lprobe_virtual_address_miss:
    addiu   $v0, $zero, -1
.Lprobe_virtual_address_done:
    mtc0    $t0, $10
    jr      $ra
     nop
