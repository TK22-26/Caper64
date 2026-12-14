.include "q12.inc"

/* Transpose the three basis columns into the first three RSP rows. */
    ori     $t8, $zero, 0xffff
    sll     $t9, $t8, 16
    lw      $a2,  0($a0)
    lw      $a3, 16($a0)
    lw      $t0, 32($a0)
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    sll     $t0, $t0, 4
    pack_basis_row 0, $t4, 0

    lw      $a2,  4($a0)
    lw      $a3, 20($a0)
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    lw      $t0, 36($a0)
    sll     $t0, $t0, 4
    pack_basis_row 8, $t3, 0

    lw      $a2,  8($a0)
    lw      $a3, 24($a0)
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    lw      $t0, 40($a0)
    sll     $t0, $t0, 4
    pack_basis_row 16, $t3, 1
