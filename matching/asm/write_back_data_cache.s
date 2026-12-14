/* Use hit writeback for short ranges and sweep the 8 KiB cache by
 * index for larger requests. A wrapped range has no valid last line. */
    blez    $a1, .Lwrite_back_data_cache_done
     nop
    addiu   $t3, $zero, 8192
    sltu    $at, $a1, $t3
    beqz    $at, .Lwrite_back_data_cache_all
     nop
    addu    $t0, $a0, $zero
    addu    $t1, $a0, $a1
    sltu    $at, $t0, $t1
    beqz    $at, .Lwrite_back_data_cache_done
     nop
    addiu   $t1, $t1, -16
    andi    $t2, $t0, 15
    subu    $t0, $t0, $t2
.Lwrite_back_data_cache_hit:
    cache   0x19, 0($t0)
    sltu    $at, $t0, $t1
    bnez    $at, .Lwrite_back_data_cache_hit
     addiu  $t0, $t0, 16
.Lwrite_back_data_cache_done:
    jr      $ra
     nop

.Lwrite_back_data_cache_all:
    lui     $t0, 0x8000
    addu    $t1, $t0, $t3
    addiu   $t1, $t1, -16
.Lwrite_back_data_cache_index:
    cache   0x01, 0($t0)
    sltu    $at, $t0, $t1
    bnez    $at, .Lwrite_back_data_cache_index
     addiu  $t0, $t0, 16
    jr      $ra
     nop
