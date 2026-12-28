#include <ultra64.h>
#include "model.h"

#include "chr.h"

void init_weapon_animation_groups_maybe(void) {
    set_vtxallocator((s32) get_ptr_allocated_block_for_vertices);
    initWeaponAnimGroups();
}
