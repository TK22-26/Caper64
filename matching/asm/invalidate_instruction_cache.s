/* The instruction cache holds 16 KiB in 32-byte lines. For a small
 * range, round the start down and stop after the last intersecting line. */
    blez    $a1, .Linvalidate_instruction_cache_done
     nop
    addiu   $t3, $zero, 16384
    sltu    $at, $a1, $t3
    beqz    $at, .Linvalidate_instruction_cache_all
     nop
    addu    $t0, $a0, $zero
    addu    $t1, $a0, $a1
    sltu    $at, $t0, $t1
    beqz    $at, .Linvalidate_instruction_cache_done
     nop
    addiu   $t1, $t1, -32
    andi    $t2, $t0, 31
    subu    $t0, $t0, $t2
.Linvalidate_instruction_cache_hit:
    cache   0x10, 0($t0)
    sltu    $at, $t0, $t1
    bnez    $at, .Linvalidate_instruction_cache_hit
     addiu  $t0, $t0, 32
.Linvalidate_instruction_cache_done:
    jr      $ra
     nop

.Linvalidate_instruction_cache_all:
    lui     $t0, 0x8000
    addu    $t1, $t0, $t3
    addiu   $t1, $t1, -32
.Linvalidate_instruction_cache_index:
    cache   0x00, 0($t0)
    sltu    $at, $t0, $t1
    bnez    $at, .Linvalidate_instruction_cache_index
     addiu  $t0, $t0, 32
    jr      $ra
     nop
