#ifndef DATA_H
#define DATA_H

#include <stddef.h>
#include <stdint.h>

#include "config.h"
#include "map.h"
#include "ow.h"
#include "sprite_system.h"

typedef struct data_t
{
	unsigned char * data;
	size_t size;
}
data_t;

typedef struct gfx_data_t
{
	unsigned char * pixels;
	size_t width;
	size_t height;
}
gfx_data_t;

typedef struct goal_data_t
{
	uint8_t goal_type;
	union
	{
		struct
		{
			uint32_t amount;
		}
		collect_pts;
	}
	data;
}
goal_data_t;

typedef struct level_data_t
{
	uint32_t map_pointers[ MAX_MAPS_PER_LEVEL ];
	uint8_t map_count;
	goal_data_t goal;
}
level_data_t;

unsigned int data_load();
void data_free();

// Returns dynamic memory that must be freed by caller.
gfx_data_t data_get_background_gfx_data( unsigned int n );

// Returns dynamic memory that must be freed by caller.
unsigned char * data_get_charset_gfx_data();

// Returns dynamic memory that must be freed by caller.
unsigned char * data_get_overworld_gfx_data();

// Returns dynamic memory that must be freed by caller.
unsigned char * data_get_tileset_block_gfx_data( unsigned int n );

level_data_t data_get_level_data( unsigned int n );
void data_get_map_data( uint32_t pointer, map_t * map, sprite_system_t * sprite_system );
void data_get_overworld( ow_t * ow );

// Returns dynamic memory that must be freed by caller.
unsigned char * data_get_universal_block_gfx_data();

size_t data_get_main_palette_count();
color_t data_get_main_palette_color( unsigned int palette, unsigned int color );

// Returns dynamic memory that must be freed by caller.
unsigned char * data_get_main_palette_data();

size_t data_get_overworld_palette_count();
unsigned char * data_get_overworld_palette_data();

// Returns dynamic memory that must be freed by caller.
unsigned char * data_get_sprite_gfx_data();

#endif // DATA_H