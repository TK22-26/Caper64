/* Multiply a0 by a signed fraction a1/a2. If the ratio is exactly
 * one, return the input without overflowing the 32-bit fraction. */
    beq     $a1, $a2, .Lscale_return
     addu   $v0, $a0, $zero
    xor     $t7, $a1, $a2
    xor     $t7, $t7, $a0
    bgez    $a0, .Lscale_numerator
     nop
    sub     $a0, $zero, $a0
.Lscale_numerator:
    bgez    $a1, .Lscale_denominator
     nop
    sub     $a1, $zero, $a1
.Lscale_denominator:
    bgez    $a2, .Lscale_divide
     nop
    sub     $a2, $zero, $a2
.Lscale_divide:
    /* Each pass shifts one fractional bit into t0. The 32 iterations
     * displace every bit of its original value. */
    addiu   $a3, $zero, 32
.Lscale_bit:
    sll     $a1, $a1, 1
    subu    $v0, $a1, $a2
    bltz    $v0, .Lscale_next
     sll    $t0, $t0, 1
    ori     $t0, $t0, 1
    addu    $a1, $v0, $zero
.Lscale_next:
    addiu   $a3, $a3, -1
    bnez    $a3, .Lscale_bit
     nop
    nop
    multu   $a0, $t0
    bgez    $t7, .Lscale_return
     mfhi   $v0
    sub     $v0, $zero, $v0
.Lscale_return:
    jr      $ra
     nop
