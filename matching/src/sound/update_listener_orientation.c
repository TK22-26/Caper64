#include "common.h"

extern void transpose_basis(void *from, void *to);
extern u8 D_80094700[];

void update_listener_orientation(void *matrix) {
    transpose_basis(matrix, D_80094700);
}
