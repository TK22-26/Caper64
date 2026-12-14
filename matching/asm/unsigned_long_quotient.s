/* Select the division leaf by the divisor's high word. Each leaf returns
 * the quotient in V0/V1, so the caller's RA can pass through unchanged. */
    bne     $a2, $zero, .Lunsigned_long_quotient_wide
     nop
    j       divide_long_by_word
     nop
.Lunsigned_long_quotient_wide:
    j       divide_long_by_wide
     nop
