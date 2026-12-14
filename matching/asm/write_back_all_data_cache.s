/* One indexed writeback and invalidate per 16-byte cache line. */
    lui     $t0, 0x8000
    addiu   $t2, $zero, 8192
    addu    $t1, $t0, $t2
    addiu   $t1, $t1, -16
.Lwrite_back_all_data_cache_line:
    cache   0x01, 0($t0)
    sltu    $at, $t0, $t1
    bnez    $at, .Lwrite_back_all_data_cache_line
     addiu  $t0, $t0, 16
    jr      $ra
     nop
