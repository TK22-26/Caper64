#include "sound_source.h"

void update_listener_orientation(Basis *matrix) {
    transpose_basis(matrix, &gListenerBasis);
}
