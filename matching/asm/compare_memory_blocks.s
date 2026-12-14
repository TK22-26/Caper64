/* Return zero for equal byte strings and one on the first difference.
 * Equal low address bits allow both pointers to be aligned together. */
    xor     $v0, $a0, $a1
    slti    $at, $a2, 16
    bne     $at, $zero, .Lcompare_memory_blocks_tail
     nop
    andi    $v0, $v0, 3
    bne     $v0, $zero, .Lcompare_memory_blocks_align_second
     subu   $t8, $zero, $a0

    /* Seed both LWL merges with the same bits so unused bytes compare equal. */
    andi    $t8, $t8, 3
    beq     $t8, $zero, .Lcompare_memory_blocks_words
     subu   $a2, $a2, $t8
    addu    $v0, $v1, $zero
    lwl     $v0, 0($a0)
    lwl     $v1, 0($a1)
    addu    $a0, $a0, $t8
    bne     $v0, $v1, .Lcompare_memory_blocks_different
     addu   $a1, $a1, $t8

.Lcompare_memory_blocks_words:
    addiu   $at, $zero, -4
    and     $a3, $a2, $at
    beq     $a3, $zero, .Lcompare_memory_blocks_tail
     subu   $a2, $a2, $a3
    addu    $a3, $a3, $a0
.Lcompare_memory_blocks_word_loop:
    lw      $v0, 0($a0)
    lw      $v1, 0($a1)
    addiu   $a0, $a0, 4
    bne     $v0, $v1, .Lcompare_memory_blocks_different
     addiu  $a1, $a1, 4
    bne     $a0, $a3, .Lcompare_memory_blocks_word_loop
     nop
    beq     $zero, $zero, .Lcompare_memory_blocks_tail
     nop

.Lcompare_memory_blocks_align_second:
    subu    $a3, $zero, $a1
    andi    $a3, $a3, 3
    beq     $a3, $zero, .Lcompare_memory_blocks_unaligned
     subu   $a2, $a2, $a3
    addu    $a3, $a3, $a0
.Lcompare_memory_blocks_prefix:
    lbu     $v0, 0($a0)
    lbu     $v1, 0($a1)
    addiu   $a0, $a0, 1
    bne     $v0, $v1, .Lcompare_memory_blocks_different
     addiu  $a1, $a1, 1
    bne     $a0, $a3, .Lcompare_memory_blocks_prefix
     nop

.Lcompare_memory_blocks_unaligned:
    /* Form each unaligned word from A0 using the big-endian LWL/LWR pair. */
    addiu   $at, $zero, -4
    and     $a3, $a2, $at
    beq     $a3, $zero, .Lcompare_memory_blocks_tail
     subu   $a2, $a2, $a3
    addu    $a3, $a3, $a0
.Lcompare_memory_blocks_merge:
    lwl     $v0, 0($a0)
    lwr     $v0, 3($a0)
    lw      $v1, 0($a1)
    addiu   $a0, $a0, 4
    bne     $v0, $v1, .Lcompare_memory_blocks_different
     addiu  $a1, $a1, 4
    bne     $a0, $a3, .Lcompare_memory_blocks_merge
     nop

.Lcompare_memory_blocks_tail:
    blez    $a2, .Lcompare_memory_blocks_equal
     addu   $a3, $a2, $a0
.Lcompare_memory_blocks_byte_loop:
    lbu     $v0, 0($a0)
    lbu     $v1, 0($a1)
    addiu   $a0, $a0, 1
    bne     $v0, $v1, .Lcompare_memory_blocks_different
     addiu  $a1, $a1, 1
    bne     $a0, $a3, .Lcompare_memory_blocks_byte_loop
     nop
.Lcompare_memory_blocks_equal:
    jr      $ra
     addu   $v0, $zero, $zero
.Lcompare_memory_blocks_different:
    jr      $ra
     addiu  $v0, $zero, 1
