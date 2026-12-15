#ifndef MAP_H
#define MAP_H

#include "tile.h"
#include <stdint.h>
#include "layer.h"

#define MAX_LAYERS 8

typedef struct map_t {
    tile_t * tiles;
    uint_fast16_t width;
    uint_fast16_t height;
    unsigned int palette;
    layer_t layers[ MAX_LAYERS ];
    unsigned int layer_count;
} map_t;

void map_add_layer( map_t * map, layer_t layer );
void map_clear_tile( map_t * map, unsigned int x, unsigned int y );
void map_free( map_t * map );
tile_t map_get_tile( const map_t * map, unsigned int x, unsigned int y );
void map_make_tile_solid( map_t * map, int x, int y );
void map_make_tile_climb( map_t * map, int x, int y );

#endif // MAP_H