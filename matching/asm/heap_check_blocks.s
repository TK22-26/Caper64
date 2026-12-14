/* Walk the physical heap, including allocations. Return the first
 * misaligned or overlong block, or zero at the exact end of the arena. */
    lui     $v0, %hi(gHeapBase)
    lw      $v0, %lo(gHeapBase)($v0)
    lui     $a1, %hi(gHeapSizeBytes)
    lw      $a1, %lo(gHeapSizeBytes)($a1)
    nop
    addu    $a1, $v0, $a1
.Lcheck_block:
    beq     $v0, $a1, .Lheap_valid
     nop
    lw      $a0, 4($v0)
    lw      $v1, 0($v0)
    andi    $a2, $a0, 3
    bnez    $a2, .Lbad_block
     andi   $a2, $v1, 3
    bnez    $a2, .Lbad_block
     nop
    addu    $v0, $v1, $v0
    subu    $a2, $a1, $v0
    bgez    $a2, .Lcheck_block
     nop
    subu    $v0, $v0, $v1
.Lbad_block:
    jr      $ra
     nop
.Lheap_valid:
    jr      $ra
     addu   $v0, $zero, $zero
