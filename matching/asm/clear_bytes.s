/* A0 is the destination and A1 is the byte count. A partial big-endian
 * SWL clears just the prefix up to the first aligned word. */
    subu    $v1, $zero, $a0
    slti    $at, $a1, 12
    bne     $at, $zero, .Lclear_bytes_tail
     nop
    andi    $v1, $v1, 3
    beq     $v1, $zero, .Lclear_bytes_blocks
     subu   $a1, $a1, $v1
    swl     $zero, 0($a0)
    addu    $a0, $a0, $v1

.Lclear_bytes_blocks:
    addiu   $at, $zero, -32
    and     $a3, $a1, $at
    beq     $a3, $zero, .Lclear_bytes_words
     subu   $a1, $a1, $a3
    addu    $a3, $a3, $a0
.Lclear_bytes_block_loop:
    sw      $zero, 0($a0)
    sw      $zero, 4($a0)
    sw      $zero, 8($a0)
    sw      $zero, 12($a0)
    addiu   $a0, $a0, 32
    sw      $zero, -16($a0)
    sw      $zero, -12($a0)
    sw      $zero, -8($a0)
    bne     $a0, $a3, .Lclear_bytes_block_loop
     sw     $zero, -4($a0)

.Lclear_bytes_words:
    addiu   $at, $zero, -4
    and     $a3, $a1, $at
    beq     $a3, $zero, .Lclear_bytes_tail
     subu   $a1, $a1, $a3
    addu    $a3, $a3, $a0
.Lclear_bytes_word_loop:
    addiu   $a0, $a0, 4
    bne     $a0, $a3, .Lclear_bytes_word_loop
     sw     $zero, -4($a0)

.Lclear_bytes_tail:
    blez    $a1, .Lclear_bytes_done
     nop
    addu    $a1, $a1, $a0
.Lclear_bytes_byte_loop:
    addiu   $a0, $a0, 1
    bne     $a0, $a1, .Lclear_bytes_byte_loop
     sb     $zero, -1($a0)
.Lclear_bytes_done:
    jr      $ra
     nop
