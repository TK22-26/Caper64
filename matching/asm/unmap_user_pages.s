/* Invalidate entries 0 through 30 while preserving the debug mapping
 * in the final slot. Restore the caller's EntryHi, including the ASID. */
    mfc0    $t0, $10
    addiu   $t1, $zero, 30
    lui     $t2, 0x8000
    mtc0    $t2, $10
    mtc0    $zero, $2
    mtc0    $zero, $3
.Lunmap_user_pages_slot:
    mtc0    $t1, $0
    nop
    tlbwi
    nop
    nop
    addi    $t1, $t1, -1
    bgez    $t1, .Lunmap_user_pages_slot
     nop
    mtc0    $t0, $10
    jr      $ra
     nop
