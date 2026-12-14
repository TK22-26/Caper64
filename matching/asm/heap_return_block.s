/* Recover the header and find the address-ordered insertion point.
 * a1 is the lower free block, v0 the upper one. */
    lui     $t1, %hi(D_800BB870)
    lw      $t1, %lo(D_800BB870)($t1)
    addu    $a1, $zero, $zero
    addiu   $t1, $t1, -1
    lui     $at, %hi(D_800BB870)
    sw      $t1, %lo(D_800BB870)($at)
    lui     $v0, %hi(D_800C0E0C)
    lw      $v0, %lo(D_800C0E0C)($v0)
    addiu   $a0, $a0, -16
    b       .Lreturn_find
     lw     $a2, 0($a0)
.Lreturn_next:
    addu    $a1, $v0, $zero
    lw      $v0, 4($a1)
    nop
.Lreturn_find:
    beqz    $v0, .Lreturn_insert
     subu   $v1, $v0, $a0
    blez    $v1, .Lreturn_next
     nop

.Lreturn_insert:
    beqz    $a1, .Lreturn_head
     sw     $v0, 4($a0)
    lw      $v1, 0($a1)
    sw      $a0, 4($a1)
    addu    $a3, $v1, $a1
    bne     $a3, $a0, .Lreturn_upper
     nop
    /* The lower block ends here. Extend it through this allocation. */
    addu    $a2, $v1, $a2
    sw      $a2, 0($a1)
    sw      $v0, 4($a1)
    b       .Lreturn_upper
     addu   $a0, $a1, $zero
.Lreturn_head:
    lui     $at, %hi(D_800C0E0C)
    sw      $a0, %lo(D_800C0E0C)($at)
.Lreturn_upper:
    beqz    $v0, .Lreturn_done
     addu   $v1, $a2, $a0
    bne     $v1, $v0, .Lreturn_done
     lw     $v1, 4($v0)
    lw      $a3, 0($v0)
    sw      $v1, 4($a0)
    addu    $a2, $a2, $a3
    sw      $a2, 0($a0)
.Lreturn_done:
    jr      $ra
     nop
