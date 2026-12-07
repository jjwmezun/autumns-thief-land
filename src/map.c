#include "config.h"
#include "engine.h"
#include "map.h"
#include <stdlib.h>

map_t create_map()
{
	map_t map;
	map.width = 64;
	map.height = 32;
	map.tiles = ( tile_t * )( calloc( map.width * map.height, sizeof( tile_t ) ));

	return map;
}

void map_add_layer( map_t * map, layer_t layer )
{
	if ( map->layer_count >= MAX_LAYERS )
	{
		printf( "Maximum number of layers reached\n" );
		return;
	}
	map->layers[ map->layer_count++ ] = layer;
}

void map_clear_tile( map_t * map, unsigned int x, unsigned int y )
{
	tile_t * ref = &map->tiles[ y * map->width + x ];
	switch ( ref->type )
	{
		case ( TILE_MONEY ):
		{
			money_data_t * data = ref->data;
			engine_set_block_y( data->gfx_layer, data->gfx, -1000.0f );
			free( ref->data );
		}
		break;
	}
	ref->type = 0;
}

tile_t map_get_tile( const map_t * map, unsigned int x, unsigned int y )
{
	return map->tiles[ y * map->width + x ];
}

void map_make_tile_solid( map_t * map, int x, int y )
{
	if ( x < 0 || y < 0 || x >= map->width || y >= map->height )
	{
		return;
	}

	map->tiles[ y * map->width + x ] = create_solid_tile();
}

void map_make_tile_climb( map_t * map, int x, int y )
{
	if ( x < 0 || y < 0 || x >= map->width || y >= map->height )
	{
		return;
	}

	map->tiles[ y * map->width + x ] = create_climb_tile();
}
