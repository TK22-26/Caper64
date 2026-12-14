/* This helper receives each operand low word first in A0:A1 and A2:A3.
 * Accumulate the two cross products modulo 2^32. Leave two instructions
 * after each MFLO before reusing the multiply unit. */
    multu   $a1, $a2
    mflo    $t0
    nop
    nop
    multu   $a0, $a3
    mflo    $v1
    addu    $t0, $t0, $v1
    nop

    /* The low-word product supplies the low result and its carry. */
    multu   $a0, $a2
    mflo    $v1
    mfhi    $v0
    jr      $ra
     addu   $v0, $v0, $t0
