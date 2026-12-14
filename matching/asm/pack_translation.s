.include "q12.inc"

/* Convert a Q12 position to the final RSP row (x, y, z, 1). */
    lw      $a2, 0($a0)
    lw      $a3, 4($a0)
    ori     $t8, $zero, 0xffff
    sll     $t9, $t8, 16
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    lw      $t0, 8($a0)
    addiu   $t1, $zero, 4096
    sll     $t1, $t1, 4
    sll     $t0, $t0, 4
    pack_rsp_row 24, 1
