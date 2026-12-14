/* A thread returning from its entry point lands here via the saved
 * return address. A null thread selects the running thread itself. */
    addu    $a0, $zero, $zero
    jal     destroy_system_thread
     nop
