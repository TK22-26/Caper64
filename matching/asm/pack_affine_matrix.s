.include "q12.inc"

/* Use a fixed (0, 0, 0, 1) fourth column. */
    ori     $t8, $zero, 0xffff
    sll     $t9, $t8, 16
    lw      $a2,  0($a0)
    lw      $a3, 16($a0)
    lw      $t0, 32($a0)
    addu    $t1, $zero, $zero
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    sll     $t0, $t0, 4
    pack_rsp_row 0, 0

    lw      $a2, 4($a0)
    lw      $a3, 20($a0)
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    lw      $t0, 36($a0)
    addu    $t1, $zero, $zero
    sll     $t0, $t0, 4
    pack_rsp_row 8, 0

    lw      $a2, 8($a0)
    lw      $a3, 24($a0)
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    lw      $t0, 40($a0)
    addu    $t1, $zero, $zero
    sll     $t0, $t0, 4
    pack_rsp_row 16, 0

    lw      $a2, 48($a0)
    lw      $a3, 52($a0)
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    lw      $t0, 56($a0)
    addiu   $t1, $zero, 4096
    sll     $t1, $t1, 4
    sll     $t0, $t0, 4
    pack_rsp_row 24, 1
