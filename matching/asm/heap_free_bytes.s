/* Count usable payload only. As in the two allocation paths, a3
 * holds the next link while v1 holds the physical block length. */
    lui     $a0, %hi(D_800C0E0C)
    lw      $a0, %lo(D_800C0E0C)($a0)
    addu    $v0, $zero, $zero
    beqz    $a0, .Lfree_total
     nop
.Lfree_count:
    lw      $v1, 0($a0)
    lw      $a3, 4($a0)
    addu    $v0, $v0, $v1
    addiu   $v0, $v0, -16
    bnez    $a3, .Lfree_count
     addu   $a0, $a3, $zero
.Lfree_total:
    jr      $ra
     nop
