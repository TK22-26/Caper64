/* First fit, reserving a 16-byte header and rounding the payload up.
 * Allocated blocks record the caller's return address in the link slot. */
    lui     $v0, %hi(gHeapFreeList)
    lw      $v0, %lo(gHeapFreeList)($v0)
    addiu   $a0, $a0, 31
    beqz    $v0, .Llow_empty
     srl    $a0, $a0, 4
    sll     $a0, $a0, 4
    addu    $a2, $zero, $zero
.Llow_fit:
    lw      $v1, 0($v0)
    lw      $a3, 4($v0)
    subu    $a1, $v1, $a0
    bgez    $a1, .Llow_take
     nop
    addu    $a2, $v0, $zero
    bnez    $a3, .Llow_fit
     addu   $v0, $a3, $zero
.Llow_empty:
    jr      $ra
     nop

.Llow_take:
    lui     $t1, %hi(gHeapAllocationCount)
    lw      $t1, %lo(gHeapAllocationCount)($t1)
    sw      $a0, 0($v0)
    addiu   $t1, $t1, 1
    lui     $at, %hi(gHeapAllocationCount)
    sw      $t1, %lo(gHeapAllocationCount)($at)
    sw      $ra, 4($v0)
    beqz    $a1, .Llow_whole
     addu   $t0, $v0, $a0

    /* Link the trailing free portion in place of the old block. */
    beqz    $a2, .Llow_split_head
     addiu  $v0, $v0, 16
    sw      $t0, 4($a2)
    sw      $a1, 0($t0)
    jr      $ra
     sw     $a3, 4($t0)
.Llow_split_head:
    lui     $at, %hi(gHeapFreeList)
    sw      $t0, %lo(gHeapFreeList)($at)
    sw      $a1, 0($t0)
    jr      $ra
     sw     $a3, 4($t0)

.Llow_whole:
    beqz    $a2, .Llow_unlink_head
     addiu  $v0, $v0, 16
    jr      $ra
     sw     $a3, 4($a2)
.Llow_unlink_head:
    lui     $at, %hi(gHeapFreeList)
    sw      $a3, %lo(gHeapFreeList)($at)
    jr      $ra
     nop
