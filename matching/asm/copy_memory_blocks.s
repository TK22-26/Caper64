/* A0 is source, A1 destination, A2 length. Keep the original destination
 * in A3 for the return value. The overlap tests use signed addresses and
 * the end pointers use the trapping ADD instruction. */

    beq     $a2, $zero, .Lcopy_memory_blocks_done
     addu   $a3, $a1, $zero
    beq     $a0, $a1, .Lcopy_memory_blocks_done
     nop
    slt     $at, $a1, $a0
    bne     $at, $zero, .Lcopy_memory_blocks_forward
     nop
    add     $v0, $a0, $a2
    slt     $at, $a1, $v0
    beq     $at, $zero, .Lcopy_memory_blocks_forward
     nop
    beq     $zero, $zero, .Lcopy_memory_blocks_reverse
     nop

/* The aligned loops load an entire group before storing it. In reverse
 * order the pointers are one byte beyond the group at the start. */
.macro load_word reg, offset, reverse
.if \reverse
    lw      \reg, -4-\offset($a0)
.else
    lw      \reg, \offset($a0)
.endif
.endm

.macro store_word reg, offset, reverse
.if \reverse
    sw      \reg, -4-\offset($a1)
.else
    sw      \reg, \offset($a1)
.endif
.endm

.macro copy_group size, reverse, four, eight, tail
.Lcopy_memory_blocks_group\@:
    slti    $at, $a2, \size
    bne     $at, $zero, \tail
     nop
    load_word $v0, 0, \reverse
.if \four
    load_word $v1, 4, \reverse
    load_word $t0, 8, \reverse
    load_word $t1, 12, \reverse
.endif
.if \eight
    load_word $t2, 16, \reverse
    load_word $t3, 20, \reverse
    load_word $t4, 24, \reverse
    load_word $t5, 28, \reverse
.endif
.if \reverse
    addiu   $a0, $a0, -\size
.else
    addiu   $a0, $a0, \size
.endif
    store_word $v0, 0, \reverse
.if \four
    store_word $v1, 4, \reverse
    store_word $t0, 8, \reverse
    store_word $t1, 12, \reverse
.endif
.if \eight
    store_word $t2, 16, \reverse
    store_word $t3, 20, \reverse
    store_word $t4, 24, \reverse
    store_word $t5, 28, \reverse
.endif
.if \reverse
    addiu   $a1, $a1, -\size
.else
    addiu   $a1, $a1, \size
.endif
    beq     $zero, $zero, .Lcopy_memory_blocks_group\@
     addiu  $a2, $a2, -\size
.endm

.Lcopy_memory_blocks_forward:
    slti    $at, $a2, 16
    bne     $at, $zero, .Lcopy_memory_blocks_front_bytes
     nop
    andi    $v0, $a0, 3
    andi    $v1, $a1, 3
    beq     $v0, $v1, .Lcopy_memory_blocks_align_front
     nop

.Lcopy_memory_blocks_front_bytes:
    beq     $a2, $zero, .Lcopy_memory_blocks_done
     nop
    addu    $v1, $a0, $a2
.Lcopy_memory_blocks_front_byte_loop:
    lb      $v0, 0($a0)
    addiu   $a0, $a0, 1
    sb      $v0, 0($a1)
    bne     $a0, $v1, .Lcopy_memory_blocks_front_byte_loop
     addiu  $a1, $a1, 1
.Lcopy_memory_blocks_done:
    jr      $ra
     addu   $v0, $a3, $zero

.Lcopy_memory_blocks_align_front:
    beq     $v0, $zero, .Lcopy_memory_blocks_front_32
     nop
    addiu   $at, $zero, 1
    beq     $v0, $at, .Lcopy_memory_blocks_prefix_three
     nop
    addiu   $at, $zero, 2
    beq     $v0, $at, .Lcopy_memory_blocks_prefix_two
     nop
    lb      $v0, 0($a0)
    addiu   $a0, $a0, 1
    sb      $v0, 0($a1)
    addiu   $a1, $a1, 1
    beq     $zero, $zero, .Lcopy_memory_blocks_front_32
     addiu  $a2, $a2, -1
.Lcopy_memory_blocks_prefix_two:
    lh      $v0, 0($a0)
    addiu   $a0, $a0, 2
    sh      $v0, 0($a1)
    addiu   $a1, $a1, 2
    beq     $zero, $zero, .Lcopy_memory_blocks_front_32
     addiu  $a2, $a2, -2
.Lcopy_memory_blocks_prefix_three:
    lb      $v0, 0($a0)
    lh      $v1, 1($a0)
    addiu   $a0, $a0, 3
    sb      $v0, 0($a1)
    sh      $v1, 1($a1)
    addiu   $a1, $a1, 3
    addiu   $a2, $a2, -3

.Lcopy_memory_blocks_front_32:
    copy_group 32, 0, 1, 1, .Lcopy_memory_blocks_front_16
.Lcopy_memory_blocks_front_16:
    copy_group 16, 0, 1, 0, .Lcopy_memory_blocks_front_4
.Lcopy_memory_blocks_front_4:
    copy_group 4, 0, 0, 0, .Lcopy_memory_blocks_front_bytes

.Lcopy_memory_blocks_reverse:
    add     $a0, $a0, $a2
    add     $a1, $a1, $a2
    slti    $at, $a2, 16
    bne     $at, $zero, .Lcopy_memory_blocks_back_bytes
     nop
    andi    $v0, $a0, 3
    andi    $v1, $a1, 3
    beq     $v0, $v1, .Lcopy_memory_blocks_align_back
     nop

.Lcopy_memory_blocks_back_bytes:
    beq     $a2, $zero, .Lcopy_memory_blocks_done
     nop
    addiu   $a0, $a0, -1
    addiu   $a1, $a1, -1
    subu    $v1, $a0, $a2
.Lcopy_memory_blocks_back_byte_loop:
    lb      $v0, 0($a0)
    addiu   $a0, $a0, -1
    sb      $v0, 0($a1)
    bne     $a0, $v1, .Lcopy_memory_blocks_back_byte_loop
     addiu  $a1, $a1, -1
    jr      $ra
     addu   $v0, $a3, $zero

.Lcopy_memory_blocks_align_back:
    beq     $v0, $zero, .Lcopy_memory_blocks_back_32
     nop
    addiu   $at, $zero, 3
    beq     $v0, $at, .Lcopy_memory_blocks_suffix_three
     nop
    addiu   $at, $zero, 2
    beq     $v0, $at, .Lcopy_memory_blocks_suffix_two
     nop
    lb      $v0, -1($a0)
    addiu   $a0, $a0, -1
    sb      $v0, -1($a1)
    addiu   $a1, $a1, -1
    beq     $zero, $zero, .Lcopy_memory_blocks_back_32
     addiu  $a2, $a2, -1
.Lcopy_memory_blocks_suffix_two:
    lh      $v0, -2($a0)
    addiu   $a0, $a0, -2
    sh      $v0, -2($a1)
    addiu   $a1, $a1, -2
    beq     $zero, $zero, .Lcopy_memory_blocks_back_32
     addiu  $a2, $a2, -2
.Lcopy_memory_blocks_suffix_three:
    lb      $v0, -1($a0)
    lh      $v1, -3($a0)
    addiu   $a0, $a0, -3
    sb      $v0, -1($a1)
    sh      $v1, -3($a1)
    addiu   $a1, $a1, -3
    addiu   $a2, $a2, -3

.Lcopy_memory_blocks_back_32:
    copy_group 32, 1, 1, 1, .Lcopy_memory_blocks_back_16
.Lcopy_memory_blocks_back_16:
    copy_group 16, 1, 1, 0, .Lcopy_memory_blocks_back_4
.Lcopy_memory_blocks_back_4:
    copy_group 4, 1, 0, 0, .Lcopy_memory_blocks_back_bytes
