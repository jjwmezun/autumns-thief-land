#include "sprite_system.h"
#include <stdio.h>

void sprite_system_add_sprite( sprite_system_t * system, sprite_type_t type, unsigned int gfx_layer, uint16_t x, uint16_t y )
{
    if ( system->count >= MAX_SPRITES )
    {
        printf( "Maximum number of sprites reached\n" );
        return;
    }

    system->sprites[ system->count++ ] = sprite_create( x, y, type, gfx_layer );
}

void sprite_system_update( sprite_system_t * system, map_t * map, camera_t * camera )
{
    for ( size_t i = 0; i < system->count; ++i )
    {
        sprite_update( map, &system->sprites[ i ], camera );
        for ( size_t j = 0; j < system->count; ++j )
        {
            if ( i != j )
            {
                sprite_interact( &system->sprites[ i ], &system->sprites[ j ] );
            }
        }
    }
}
