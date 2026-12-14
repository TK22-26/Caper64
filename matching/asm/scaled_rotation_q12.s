.include "q12.inc"

/* Save the scale vector and build the basis at the third argument. */
    addu    $v0, $a1, $zero
    addu    $a1, $a2, $zero
    rotation_basis 1

.Lscale_rotation:
    lw      $a3, 0($v0)
    lw      $t0, 4($v0)
    lw      $t1, 8($v0)
    scale_column $a3, 0
    scale_column $t0, 4
    scale_column $t1, 8
    jr      $ra
     nop
