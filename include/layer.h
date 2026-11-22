#ifndef LAYER_H
#define LAYER_H

#include "config.h"
#include "engine.h"

#define LAYER_TYPE_BLOCK      0
#define LAYER_TYPE_SPRITE     1
#define LAYER_TYPE_BACKGROUND 2
#define LAYER_TYPE_RAIN       3

#define RAIN_COUNT ( WINDOW_WIDTH_PIXELS * 2 )

typedef struct raindrop_t
{
	rect_gfx_id_t gfx;
	float y;
	float h;
	float vy;
}
raindrop_t;

typedef struct layer_t
{
	unsigned int type;
	union
	{
        struct
        {
            unsigned int gfx_layer;
            raindrop_t drops[ RAIN_COUNT ];
        }
        rain;
	}
    data;
}
layer_t;

layer_t layer_add_rain( unsigned int gfx_layer );
void layer_update( layer_t * layer );

#endif // LAYER_H
