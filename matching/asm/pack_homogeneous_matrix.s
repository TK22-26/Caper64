.include "q12.inc"

/* Preserve the fourth component of every row for projection matrices. */
    ori     $t8, $zero, 0xffff
    sll     $t9, $t8, 16
    homogeneous_row  0, 16, 32, 12,  0, 0
    homogeneous_row  4, 20, 36, 28,  8, 0
    homogeneous_row  8, 24, 40, 44, 16, 0
    homogeneous_row 48, 52, 56, 60, 24, 1
