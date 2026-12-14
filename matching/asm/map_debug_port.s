/* Reserve TLB slot 31. The even page is global, uncached, valid and
 * writable. The odd page is global but invalid. */
    mfc0    $t0, $10
    addiu   $t1, $zero, 31
    mtc0    $t1, $0
    mtc0    $zero, $5
    addiu   $t2, $zero, 0x17
    lui     $t1, 0xc000
    mtc0    $t1, $10
    lui     $t1, 0x8000
    srl     $t3, $t1, 6
    or      $t3, $t3, $t2
    mtc0    $t3, $2
    addiu   $t1, $zero, 1
    mtc0    $t1, $3
    nop
    tlbwi
    nop
    nop
    nop
    nop
    mtc0    $t0, $10
    jr      $ra
     nop
