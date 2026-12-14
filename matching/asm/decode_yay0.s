/* The mask stream begins just after the header. a3 indexes the links,
 * t9 the literal bytes and extended lengths, and t8 the output limit. */
    lw      $t8, 4($a0)
    lw      $a3, 8($a0)
    lw      $t9, 12($a0)
    addu    $a2, $zero, $zero
    add     $t8, $t8, $a1
    add     $a3, $a3, $a0
    add     $t9, $t9, $a0
    addi    $a0, $a0, 16
.Lyay_next:
    bnez    $a2, .Lyay_test
     nop
    lw      $t0, 0($a0)
    addiu   $a2, $zero, 32
    addi    $a0, $a0, 4
.Lyay_test:
    slt     $t1, $t0, $zero
    beqz    $t1, .Lyay_link
     nop
    lb      $t2, 0($t9)
    addi    $t9, $t9, 1
    sb      $t2, 0($a1)
    b       .Lyay_advance
     addi   $a1, $a1, 1

.Lyay_link:
    lhu     $t2, 0($a3)
    addi    $a3, $a3, 2
    srl     $t3, $t2, 12
    andi    $t2, $t2, 0xfff
    beqz    $t3, .Lyay_extended
     sub    $t1, $a1, $t2
    addi    $t3, $t3, 2
.Lyay_copy:
    /* Distance is encoded minus one. Copy forward to permit overlap. */
    lb      $t2, -1($t1)
    addi    $t3, $t3, -1
    addi    $t1, $t1, 1
    sb      $t2, 0($a1)
    bnez    $t3, .Lyay_copy
     addi   $a1, $a1, 1
.Lyay_advance:
    sll     $t0, $t0, 1
    bne     $a1, $t8, .Lyay_next
     addi   $a2, $a2, -1
    jr      $ra
     nop
.Lyay_extended:
    lbu     $t3, 0($t9)
    addi    $t9, $t9, 1
    b       .Lyay_copy
     addi   $t3, $t3, 18
