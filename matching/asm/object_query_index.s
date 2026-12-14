.include "spatial.inc"

/* Search an X-sorted array of 16-byte groups, each holding a Z-sorted
 * range of 8-byte entries. Pad the search by the largest object radius. */
    addiu   $sp, $sp, -28
    sw      $s6, 24($sp)
    sw      $s5, 20($sp)
    sw      $s4, 16($sp)
    sw      $s3, 12($sp)
    sw      $s2, 8($sp)
    sw      $s1, 4($sp)
    sw      $s0, 0($sp)
    lw      $t3, 4($a0)
    addiu   $v1, $a0, 12
    beq     $t3, $v1, .Lindex_done
     addu   $v0, $a3, $zero
    lw      $s4, 0($a1)
    lw      $t4, 0($a0)
    subu    $t9, $s4, $a2
    subu    $t9, $t9, $t4
    sra     $t9, $t9, 15
    addu    $a3, $t3, $zero
    subu    $t0, $a3, $v1

.Lindex_find_x:
    srl     $t0, $t0, 5
    sll     $t0, $t0, 4
    addu    $t1, $v1, $t0
    lw      $t0, 0($t1)
    addiu   $t2, $t1, 16
    subu    $t0, $t0, $t9
    bgez    $t0, .Lindex_left_x
     subu   $t0, $a3, $t2
    bgtz    $t0, .Lindex_find_x
     addu   $v1, $t2, $zero
    bne     $v1, $t3, .Lindex_limits
     nop
    b       .Lindex_done
.Lindex_left_x:
     subu   $t0, $t1, $v1
    bgtz    $t0, .Lindex_find_x
     addu   $a3, $t1, $zero

.Lindex_limits:
    lw      $s5, 4($a1)
    lw      $s6, 8($a1)
    addu    $t5, $s4, $a2
    addu    $t5, $t5, $t4
    sra     $t5, $t5, 15
    subu    $t9, $s6, $a2
    subu    $t9, $t9, $t4
    addu    $t6, $s6, $a2
    addu    $t6, $t6, $t4

.Lindex_group:
    lw      $a3, 0($v1)
    nop
    subu    $a3, $a3, $t5
    bgtz    $a3, .Lindex_done
     nop
    lw      $s0, 8($v1)
    lw      $t8, 4($v1)
    addu    $a3, $s0, $zero
    subu    $t0, $a3, $t8
.Lindex_find_z:
    srl     $t0, $t0, 4
    sll     $t0, $t0, 3
    addu    $t1, $t8, $t0
    lw      $t0, 0($t1)
    addiu   $t2, $t1, 8
    subu    $t0, $t0, $t9
    bgez    $t0, .Lindex_left_z
     subu   $t0, $a3, $t2
    bgtz    $t0, .Lindex_find_z
     addu   $t8, $t2, $zero
    bne     $t8, $s0, .Lindex_test
     nop
    b       .Lindex_next_group
.Lindex_left_z:
     subu   $t0, $t1, $t8
    bgtz    $t0, .Lindex_find_z
     addu   $a3, $t1, $zero

.Lindex_test:
    /* Stop this group at the upper Z limit. Check the absolute
     * component distances before the more expensive sphere test. */
    lw      $a3, 0($t8)
    nop
    subu    $t0, $a3, $t6
    bgez    $t0, .Lindex_next_group
     nop
    lw      $t0, 4($t8)
    nop
    lw      $s1, 12($t0)
    lw      $s2, 16($t0)
    subu    $s1, $s4, $s1
    bgez    $s1, .Lindex_y
     subu   $s2, $s5, $s2
    subu    $s1, $zero, $s1
.Lindex_y:
    bgez    $s2, .Lindex_z
     subu   $s3, $s6, $a3
    subu    $s2, $zero, $s2
.Lindex_z:
    bgez    $s3, .Lindex_radius
     lw     $a3, 60($t0)
    subu    $s3, $zero, $s3
.Lindex_radius:
    nop
    addu    $a3, $a3, $a2
    subu    $t1, $s1, $a3
    bgez    $t1, .Lindex_next
     subu   $t1, $s2, $a3
    bgez    $t1, .Lindex_next
     subu   $t1, $s3, $a3
    bgez    $t1, .Lindex_next
     srl    $t1, $a3, 16
    check_sphere $a3, $s1, $s2, $s3, $t1, .Lindex_hit, .Lindex_next
.Lindex_hit:
    sw      $v0, 136($t0)
    addu    $v0, $t0, $zero
.Lindex_next:
    addiu   $t8, $t8, 8
    bne     $t8, $s0, .Lindex_test
     nop
.Lindex_next_group:
    addiu   $v1, $v1, 16
    bne     $v1, $t3, .Lindex_group
     nop
.Lindex_done:
    lw      $s6, 24($sp)
    lw      $s5, 20($sp)
    lw      $s4, 16($sp)
    lw      $s3, 12($sp)
    lw      $s2, 8($sp)
    lw      $s1, 4($sp)
    lw      $s0, 0($sp)
    jr      $ra
     addiu  $sp, $sp, 28
