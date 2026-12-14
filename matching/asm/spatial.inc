/* Filter a candidate sphere by the squared distance. For a combined
 * radius of at least 65536 the 32-bit square no longer fits. The game
 * keeps the earlier axis test alone in that case. */
.macro check_sphere range, dx, dy, dz, tmp, hit, miss
    bnez    \tmp, \hit
     nop
    multu   \range, \range
    mflo    \range
    nop
    nop
    nop
    multu   \dx, \dx
    mflo    \dx
    nop
    nop
    nop
    multu   \dy, \dy
    mflo    \dy
    nop
    nop
    nop
    multu   \dz, \dz
    mflo    \dz
    addu    \dx, \dx, \dy
    addu    \dx, \dx, \dz
    sltu    \tmp, \dx, \range
    beqz    \tmp, \miss
     nop
.endm

/* The two lists differ only in the next pointer's offset. a3 begins as
 * the head of the existing result and is reused as a mask. A nonzero
 * fifth argument zeros the link on the first hit, ending the loop. */
.macro query_chain link
    beqz    $a0, .Lquery_done
     addu   $v0, $a3, $zero
    lw      $a3, 16($sp)
    lw      $t4, 0($a1)
    lw      $t5, 4($a1)
    lw      $t6, 8($a1)
    sltu    $a3, $zero, $a3
    addiu   $a3, $a3, -1

.Lquery_x:
    lw      $t1, 12($a0)
    lw      $t8, 60($a0)
    subu    $t1, $t4, $t1
    addu    $t8, $t8, $a2
    bgez    $t1, .Lquery_x_range
     subu   $t0, $t8, $t1
    addu    $t0, $t8, $t1
.Lquery_x_range:
    lw      $t7, \link($a0)
    blez    $t0, .Lquery_next
     nop
    lw      $t3, 20($a0)
    subu    $t3, $t6, $t3
    bgez    $t3, .Lquery_z_range
     subu   $t0, $t8, $t3
    addu    $t0, $t8, $t3
.Lquery_z_range:
    blez    $t0, .Lquery_next
     nop
    lw      $t2, 16($a0)
    subu    $t2, $t5, $t2
    bgez    $t2, .Lquery_y_range
     subu   $t0, $t8, $t2
    addu    $t0, $t8, $t2
.Lquery_y_range:
    blez    $t0, .Lquery_next
     srl    $t0, $t8, 16
    check_sphere $t8, $t1, $t2, $t3, $t0, .Lquery_hit, .Lquery_next

.Lquery_hit:
    sw      $v0, 136($a0)
    addu    $v0, $a0, $zero
    and     $t7, $t7, $a3
.Lquery_next:
    bnez    $t7, .Lquery_x
     addu   $a0, $t7, $zero
.Lquery_done:
    jr      $ra
     nop
.endm
