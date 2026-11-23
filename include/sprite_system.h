#ifndef SPRITE_SYSTEM_H
#define SPRITE_SYSTEM_H

#include "sprite.h"

#define MAX_SPRITES 100

typedef struct sprite_system_t
{
    sprite_t sprites[ MAX_SPRITES ];
    unsigned int count;
}
sprite_system_t;

void sprite_system_add_sprite( sprite_system_t * system, sprite_type_t type, unsigned int gfx_layer, uint16_t x, uint16_t y );
void sprite_system_update( sprite_system_t * system, map_t * map, camera_t * camera );

#endif // SPRITE_SYSTEM_H
