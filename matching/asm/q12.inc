/* Round negative fixed point components toward zero before shifting. */
.macro q12_truncate reg
    bgez    \reg, .Ltruncate\@
     nop
    addiu   \reg, \reg, 4095
.Ltruncate\@:
    sra     \reg, \reg, 12
.endm

/* Keep three slots clear after reading LO in this family of routines. */
.macro read_product reg
    mflo    \reg
    nop
    nop
    nop
.endm

/* Row-major 3x3 matrix times a vector. All input components are read
 * before the first store, allowing source and destination to coincide.
 * The multiply for each new row overlaps the previous row's store. */
.macro transform_vector rescale
    lw      $a3, 0($a1)
    lw      $t0, 4($a1)
    lw      $t1, 8($a1)
    lw      $t2, 0($a0)
    lw      $t3, 4($a0)
    lw      $t4, 8($a0)
    nop
    mult    $a3, $t2
    lw      $t5, 16($a0)
    read_product $t8
    mult    $t0, $t3
    lw      $t6, 20($a0)
    read_product $t9
    mult    $t1, $t4
    addu    $t8, $t8, $t9
    lw      $t7, 24($a0)
    read_product $t9

    mult    $a3, $t5
    addu    $t8, $t8, $t9
    .if \rescale
        q12_truncate $t8
    .endif
    sw      $t8, 0($a2)
    read_product $t8
    mult    $t0, $t6
    lw      $t2, 32($a0)
    read_product $t9
    mult    $t1, $t7
    addu    $t8, $t8, $t9
    lw      $t3, 36($a0)
    read_product $t9

    mult    $a3, $t2
    addu    $t9, $t8, $t9
    lw      $t4, 40($a0)
    read_product $t8
    mult    $t0, $t3
    .if \rescale
        q12_truncate $t9
    .endif
    sw      $t9, 4($a2)
    read_product $t9
    mult    $t1, $t4
    addu    $t8, $t8, $t9
    mflo    $t9
    addu    $t8, $t8, $t9
    .if \rescale
        q12_truncate $t8
    .endif
    jr      $ra
     sw     $t8, 8($a2)
.endm

/* A packed RSP matrix stores pairs of integer halves in the first
 * 32 bytes and corresponding fractional halves in the second 32.
 * The caller supplies four Q16 values in a2, a3, t0 and t1. */
.macro pack_rsp_row offset, last
    and     $t2, $a2, $t9
    srl     $t3, $a3, 16
    or      $t2, $t2, $t3
    and     $t3, $t0, $t9
    srl     $t4, $t1, 16
    or      $t3, $t3, $t4
    sw      $t2, \offset($a1)
    sw      $t3, \offset+4($a1)

    and     $t4, $a3, $t8
    sll     $t5, $a2, 16
    or      $t4, $t4, $t5
    and     $t6, $t1, $t8
    sll     $t5, $t0, 16
    or      $t5, $t5, $t6
    sw      $t4, \offset+32($a1)
    .if \last
        jr  $ra
    .endif
    sw      $t5, \offset+36($a1)
.endm

.macro homogeneous_row x, y, z, w, offset, last
    lw      $a2, \x($a0)
    lw      $a3, \y($a0)
    lw      $t0, \z($a0)
    lw      $t1, \w($a0)
    sll     $a2, $a2, 4
    sll     $a3, $a3, 4
    sll     $t0, $t0, 4
    sll     $t1, $t1, 4
    pack_rsp_row \offset, \last
.endm

/* Last component is zero, so only the high half of the second word
 * of each pair carries data. */
.macro pack_basis_row offset, zupper, last
    and     $t2, $a2, $t9
    srl     $t3, $a3, 16
    or      $t2, $t2, $t3
    sw      $t2, \offset($a1)
    and     \zupper, $t0, $t9
    sw      \zupper, \offset+4($a1)
    and     $t4, $a3, $t8
    sll     $t5, $a2, 16
    or      $t4, $t4, $t5
    sw      $t4, \offset+32($a1)
    sll     $t5, $t0, 16
    .if \last
        jr  $ra
    .endif
    sw      $t5, \offset+36($a1)
.endm

/* Inputs for one dot product are the current left-hand row (a3,t0,t1)
 * and one right-hand column (t2,t3,t4). The first product has started
 * on entry. Update t2 with the next column's first element when needed. */
.macro basis_dot dst, col, next, first
    lw      $t3, \col+16($a1)
    read_product $v0
    mult    $t3, $t0
    lw      $t4, \col+32($a1)
    read_product $v1
    mult    $t4, $t1
    addu    $v1, $v1, $v0
    .if \first
        mflo \dst
        .if \next
            lw $t2, \next($a1)
        .endif
    .else
        .if \next
            lw $t2, \next($a1)
        .endif
        mflo \dst
    .endif
    addu    \dst, \dst, $v1
    q12_truncate \dst
.endm

.macro basis_row row, x, y, z, first, affine
    .if \first
        lw  $a3, \row($a0)
        lw  $t2, 0($a1)
    .else
        lw  $t2, 0($a1)
        lw  $a3, \row($a0)
    .endif
    .if \affine
        lw  $t0, \row+4($a0)
        lw  $t1, \row+8($a0)
        nop
        mult $t2, $a3
    .else
        nop
        mult $t2, $a3
        lw  $t0, \row+4($a0)
        lw  $t1, \row+8($a0)
    .endif
    basis_dot \x, 0, 4, \first
    nop
    mult    $t2, $a3
    basis_dot \y, 4, 8, \first
    nop
    mult    $t2, $a3
    basis_dot \z, 8, 0, \first
.endm

/* Hold all nine outputs in registers until the final dot product. */
.macro multiply_rows affine
    addiu   $sp, $sp, -32
    sw      $s0, 28($sp)
    sw      $s1, 24($sp)
    sw      $s2, 20($sp)
    sw      $s3, 16($sp)
    sw      $s4, 12($sp)
    sw      $s5, 8($sp)
    sw      $s6, 4($sp)
    sw      $s7, 0($sp)
    basis_row  0, $t6, $t7, $s0, 1, \affine
    basis_row 16, $s1, $s2, $s3, 0, \affine
    basis_row 32, $s4, $s5, $s6, 0, \affine
    sw      $t6,  0($a2)
    sw      $t7,  4($a2)
    sw      $s0,  8($a2)
    sw      $s1, 16($a2)
    sw      $s2, 20($a2)
    sw      $s3, 24($a2)
    sw      $s4, 32($a2)
    sw      $s5, 36($a2)
    sw      $s6, 40($a2)
.endm

.macro finish_matrix
    lw      $s0, 28($sp)
    lw      $s1, 24($sp)
    lw      $s2, 20($sp)
    lw      $s3, 16($sp)
    lw      $s4, 12($sp)
    lw      $s5, 8($sp)
    lw      $s6, 4($sp)
    lw      $s7, 0($sp)
    jr      $ra
     addiu  $sp, $sp, 32
.endm

/* A turn has 4096 samples, each a pair of signed Q12 values. */
.macro sincos_q12 angle, sine, cosine
    lui     \sine, %hi(gSinCosTableQ12)
    addu    \sine, \sine, \angle
    lh      \sine, %lo(gSinCosTableQ12)(\sine)
    lui     \cosine, %hi(gSinCosTableQ12+2)
    addu    \cosine, \cosine, \angle
    lh      \cosine, %lo(gSinCosTableQ12+2)(\cosine)
.endm

.macro rotation_done scaled
    .if \scaled
        j   .Lscale_rotation
    .else
        jr  $ra
    .endif
.endm

/* Euler product Rx Ry Rz. Each zero angle removes a pair of table reads
 * and has a specialized path. The two triple products round their first
 * factor to nearest, then use the usual truncation for the final sum. */
.macro rotation_basis scaled
    lw      $a2, 4($a0)
    lw      $a3, 8($a0)
    lw      $a0, 0($a0)
    addiu   $t9, $zero, 4096
    andi    $a0, $a0, 4095
    andi    $a2, $a2, 4095
    andi    $a3, $a3, 4095
    sll     $a0, $a0, 2
    beqz    $a0, .Lrotation_yz
     sll    $a2, $a2, 2
    sincos_q12 $a0, $t0, $t1
    beqz    $a2, .Lrotation_xz
     sll    $a3, $a3, 2
    sincos_q12 $a2, $t2, $t3
    beqz    $a3, .Lrotation_xy
     sincos_q12 $a3, $t4, $t5

    /* General case, first row. */
    sw      $t2, 8($a1)
    mult    $t3, $t5
    sub     $a0, $zero, $t3
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 0($a1)
    nop
    mult    $a0, $t4
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 4($a1)

    /* Second row, sharing the rounded sin(x) sin(y) term. */
    mult    $t0, $t2
    mflo    $a0
    addiu   $a0, $a0, 2048
    sra     $a0, $a0, 12
    mult    $a0, $t5
    read_product $t8
    mult    $t1, $t4
    sub     $a0, $zero, $a0
    mflo    $a2
    addu    $t8, $t8, $a2
    q12_truncate $t8
    sw      $t8, 16($a1)
    mult    $a0, $t4
    mflo    $t8
    nop
    nop
    mult    $t1, $t5
    mflo    $a0
    addu    $t8, $t8, $a0
    q12_truncate $t8
    sw      $t8, 20($a1)
    sub     $a0, $zero, $t0
    mult    $a0, $t3
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 24($a1)
    nop

    /* Third row, sharing the rounded cos(x) sin(y) term. */
    mult    $t1, $t2
    mflo    $a0
    addiu   $a0, $a0, 2048
    sra     $a0, $a0, 12
    sub     $a2, $zero, $a0
    mult    $a2, $t5
    mflo    $t8
    nop
    nop
    mult    $t0, $t4
    mflo    $a2
    addu    $t8, $t8, $a2
    q12_truncate $t8
    sw      $t8, 32($a1)
    mult    $a0, $t4
    read_product $t8
    mult    $t0, $t5
    mflo    $a0
    addu    $t8, $t8, $a0
    q12_truncate $t8
    sw      $t8, 36($a1)
    nop
    mult    $t1, $t3
    mflo    $t8
    q12_truncate $t8
    rotation_done \scaled
     sw     $t8, 40($a1)

.Lrotation_yz:
    beqz    $a2, .Lrotation_z
     sll    $a3, $a3, 2
    sincos_q12 $a2, $t2, $t3
    beqz    $a3, .Lrotation_y
     sincos_q12 $a3, $t4, $t5
    nop
    mult    $t3, $t5
    sw      $t2, 8($a1)
    sub     $a0, $zero, $t3
    sw      $t4, 16($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 0($a1)
    mult    $a0, $t4
    sub     $a2, $zero, $t2
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 4($a1)
    nop
    mult    $a2, $t5
    sw      $t5, 20($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $zero, 24($a1)
    nop
    mult    $t2, $t4
    sw      $t8, 32($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 36($a1)
    rotation_done \scaled
     sw     $t3, 40($a1)

.Lrotation_y:
    sw      $t3, 0($a1)
    sw      $zero, 4($a1)
    sw      $t2, 8($a1)
    sw      $zero, 16($a1)
    sw      $t9, 20($a1)
    sw      $zero, 24($a1)
    sub     $t8, $zero, $t2
    sw      $t8, 32($a1)
    sw      $zero, 36($a1)
    rotation_done \scaled
     sw     $t3, 40($a1)

.Lrotation_z:
    beqz    $a3, .Lrotation_identity
     sincos_q12 $a3, $t4, $t5
    sw      $t5, 0($a1)
    sub     $t8, $zero, $t4
    sw      $t8, 4($a1)
    sw      $zero, 8($a1)
    sw      $t4, 16($a1)
    sw      $t5, 20($a1)
    sw      $zero, 24($a1)
    sw      $zero, 32($a1)
    sw      $zero, 36($a1)
    rotation_done \scaled
     sw     $t9, 40($a1)

.Lrotation_xy:
    nop
    mult    $t0, $t2
    sw      $t3, 0($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 16($a1)
    sub     $t8, $zero, $t0
    mult    $t8, $t3
    sw      $t1, 20($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 24($a1)
    sub     $t8, $zero, $t1
    mult    $t8, $t2
    sw      $t2, 8($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 32($a1)
    sw      $t0, 36($a1)
    nop
    mult    $t1, $t3
    sw      $zero, 4($a1)
    mflo    $t8
    q12_truncate $t8
    rotation_done \scaled
     sw     $t8, 40($a1)

.Lrotation_xz:
    beqz    $a3, .Lrotation_x
     sincos_q12 $a3, $t4, $t5
    nop
    mult    $t1, $t4
    sub     $a0, $zero, $t4
    sw      $a0, 4($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 16($a1)
    mult    $t1, $t5
    sw      $t5, 0($a1)
    sw      $zero, 8($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 20($a1)
    nop
    mult    $t0, $t4
    sub     $a0, $zero, $t0
    sw      $a0, 24($a1)
    mflo    $t8
    q12_truncate $t8
    sw      $t8, 32($a1)
    mult    $t0, $t5
    sw      $t1, 40($a1)
    mflo    $t8
    q12_truncate $t8
    rotation_done \scaled
     sw     $t8, 36($a1)

.Lrotation_x:
    sw      $t9, 0($a1)
    sw      $zero, 4($a1)
    sw      $zero, 8($a1)
    sw      $zero, 16($a1)
    sw      $t1, 20($a1)
    sub     $t8, $zero, $t0
    sw      $t8, 24($a1)
    sw      $zero, 32($a1)
    sw      $t0, 36($a1)
    rotation_done \scaled
     sw     $t1, 40($a1)

.Lrotation_identity:
    sw      $t9, 0($a1)
    sw      $zero, 4($a1)
    sw      $zero, 8($a1)
    sw      $zero, 16($a1)
    sw      $t9, 20($a1)
    sw      $zero, 24($a1)
    sw      $zero, 32($a1)
    sw      $zero, 36($a1)
    rotation_done \scaled
     sw     $t9, 40($a1)
.endm

.macro scale_column factor, col
    beq     \factor, $t9, .Lunit_scale\@
     lw     $t2, \col($a1)
    lw      $t3, \col+16($a1)
    lw      $t4, \col+32($a1)
    mult    \factor, $t2
    mflo    $t8
    q12_truncate $t8
    sw      $t8, \col($a1)
    nop
    mult    \factor, $t3
    mflo    $t8
    q12_truncate $t8
    sw      $t8, \col+16($a1)
    nop
    mult    \factor, $t4
    mflo    $t8
    q12_truncate $t8
    sw      $t8, \col+32($a1)
.Lunit_scale\@:
.endm
