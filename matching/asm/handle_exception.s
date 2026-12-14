/* The kernel copies this four-instruction trampoline to each vector. */
    lui     $k0, %hi(exception_handler)
    addiu   $k0, $k0, %lo(exception_handler)
    jr      $k0
     nop
