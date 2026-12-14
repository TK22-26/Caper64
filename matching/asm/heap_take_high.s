/* Search the entire address-ordered free list. Save the latest fit
 * in t0 and its remainder, predecessor and successor in t2..t4. */
    lui     $v0, %hi(gHeapFreeList)
    lw      $v0, %lo(gHeapFreeList)($v0)
    addiu   $a0, $a0, 31
    beqz    $v0, .Lhigh_empty
     srl    $a0, $a0, 4
    sll     $a0, $a0, 4
    addu    $t0, $zero, $zero
    addu    $a2, $zero, $zero
.Lhigh_fit:
    lw      $v1, 0($v0)
    lw      $a3, 4($v0)
    subu    $a1, $v1, $a0
    bltz    $a1, .Lhigh_next
     nop
    addu    $t0, $v0, $zero
    addu    $t2, $a1, $zero
    addu    $t3, $a2, $zero
    addu    $t4, $a3, $zero
.Lhigh_next:
    addu    $a2, $v0, $zero
    bnez    $a3, .Lhigh_fit
     addu   $v0, $a3, $zero
    bnez    $t0, .Lhigh_take
     addu   $v0, $t0, $zero
.Lhigh_empty:
    jr      $ra
     nop

.Lhigh_take:
    addu    $a1, $t2, $zero
    addu    $a2, $t3, $zero
    addu    $a3, $t4, $zero
    beqz    $a1, .Lhigh_whole
     nop
    /* Split the allocation off the top. Its link now holds the caller. */
    lui     $t1, %hi(gHeapAllocationCount)
    lw      $t1, %lo(gHeapAllocationCount)($t1)
    addu    $t8, $v0, $a1
    addu    $t9, $v0, $zero
    addiu   $t1, $t1, 1
    lui     $at, %hi(gHeapAllocationCount)
    sw      $t1, %lo(gHeapAllocationCount)($at)
    sw      $a0, 0($t8)
    sw      $ra, 4($t8)
    beqz    $a2, .Lhigh_split_head
     addiu  $v0, $t8, 16
    sw      $t9, 4($a2)
    sw      $a1, 0($t9)
    jr      $ra
     sw     $a3, 4($t9)
.Lhigh_split_head:
    lui     $at, %hi(gHeapFreeList)
    sw      $t9, %lo(gHeapFreeList)($at)
    sw      $a1, 0($t9)
    jr      $ra
     sw     $a3, 4($t9)

.Lhigh_unlink_head:
    lui     $at, %hi(gHeapFreeList)
    sw      $a3, %lo(gHeapFreeList)($at)
    jr      $ra
     nop
.Lhigh_whole:
    lui     $t1, %hi(gHeapAllocationCount)
    lw      $t1, %lo(gHeapAllocationCount)($t1)
    sw      $a0, 0($v0)
    addiu   $t1, $t1, 1
    lui     $at, %hi(gHeapAllocationCount)
    sw      $t1, %lo(gHeapAllocationCount)($at)
    sw      $ra, 4($v0)
    addu    $t0, $v0, $a0
    beqz    $a2, .Lhigh_unlink_head
     addiu  $v0, $v0, 16
    jr      $ra
     sw     $a3, 4($a2)
