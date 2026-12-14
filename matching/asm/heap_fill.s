/* Fill a0 with a1 bytes of the byte in a2. Skip the aligned loop if
 * the leading bytes exhaust the count. A zero count writes nothing. */
    andi    $v0, $a0, 3
    beqz    $v0, .Lfill_aligned
     sll    $v1, $a2, 8
.Lfill_prefix:
    beqz    $a1, .Lfill_done
     addiu  $a1, $a1, -1
    addiu   $a0, $a0, 1
    andi    $v0, $a0, 3
    bnez    $v0, .Lfill_prefix
     sb     $a2, -1($a0)

.Lfill_aligned:
    /* Keep the byte remainder in a1 and count whole words in a3. */
    srl     $a3, $a1, 2
    beqz    $a3, .Lfill_tail
     andi   $a1, $a1, 3
    addiu   $a3, $a3, -1
    or      $v0, $v1, $a2
    sll     $a2, $v0, 16
    or      $a2, $v0, $a2
.Lfill_word:
    sw      $a2, 0($a0)
    addiu   $a0, $a0, 4
    bnez    $a3, .Lfill_word
     addiu  $a3, $a3, -1

.Lfill_tail:
    /* Replicating the byte above preserved the low byte of a2. */
    beqz    $a1, .Lfill_done
     addiu  $a1, $a1, -1
.Lfill_byte:
    sb      $a2, 0($a0)
    addiu   $a0, $a0, 1
    bnez    $a1, .Lfill_byte
     addiu  $a1, $a1, -1
.Lfill_done:
    jr      $ra
     nop
