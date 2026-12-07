#ifndef LAYER_H
#define LAYER_H

#include "config.h"
#include "engine.h"

#define LAYER_TYPE_EMPTY 0
#define LAYER_TYPE_IMAGE 1
#define LAYER_TYPE_RAIN  2

#define LAYER_GROUP_BG 0
#define LAYER_GROUP_FG 1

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
			unsigned int layer_group;
            unsigned int gfx_layer;
            raindrop_t drops[ RAIN_COUNT ];
        }
        rain;
		struct
		{
			unsigned int layer_group;
            unsigned int gfx_layer;
            float offsetx;
            float offsety;
			float movex;
			float movey;
			float width;
			float height;
		}
		img;
	}
    data;
}
layer_t;

layer_t layer_add_img(
	unsigned int layer_group,
	unsigned int gfx_layer,
	float offsetx,
	float offsety,
	float movex,
	float movey,
	float width,
	float height
);
layer_t layer_add_rain( unsigned int layer_group, unsigned int gfx_layer );
void layer_update( layer_t * layer );

#endif // LAYER_H
