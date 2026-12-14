/* a0 is the transfer address and a1 its byte count. If a boundary
 * line contains unrelated dirty bytes, write it back before invalidation. */
    blez    $a1, .Linvalidate_data_cache_done
     nop
    addiu   $t3, $zero, 8192
    sltu    $at, $a1, $t3
    beqz    $at, .Linvalidate_data_cache_all
     nop

    addu    $t0, $a0, $zero
    addu    $t1, $a0, $a1
    sltu    $at, $t0, $t1
    beqz    $at, .Linvalidate_data_cache_done
     nop
    addiu   $t1, $t1, -16
    andi    $t2, $t0, 15
    beqz    $t2, .Linvalidate_data_cache_end
     nop
    subu    $t0, $t0, $t2
    cache   0x15, 0($t0)
    sltu    $at, $t0, $t1
    beqz    $at, .Linvalidate_data_cache_done
     nop
    addiu   $t0, $t0, 16

.Linvalidate_data_cache_end:
    andi    $t2, $t1, 15
    beqz    $t2, .Linvalidate_data_cache_middle
     nop
    subu    $t1, $t1, $t2
    cache   0x15, 16($t1)
    sltu    $at, $t1, $t0
    bnez    $at, .Linvalidate_data_cache_done
     nop

.Linvalidate_data_cache_middle:
    cache   0x11, 0($t0)
    sltu    $at, $t0, $t1
    bnez    $at, .Linvalidate_data_cache_middle
     addiu  $t0, $t0, 16
.Linvalidate_data_cache_done:
    jr      $ra
     nop

.Linvalidate_data_cache_all:
    lui     $t0, 0x8000
    addu    $t1, $t0, $t3
    addiu   $t1, $t1, -16
.Linvalidate_data_cache_index:
    cache   0x01, 0($t0)
    sltu    $at, $t0, $t1
    bnez    $at, .Linvalidate_data_cache_index
     addiu  $t0, $t0, 16
    jr      $ra
     nop
