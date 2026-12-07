#include "layer.h"
#include "rand.h"

#define RAIN_H() ( rand_range( 32.0f, 320.0f ) )
#define RAIN_Y( h ) ( rand_range( -( h ) - 4.0f, -( h ) - 224.0f ) )
#define RAIN_VY() ( rand_range( 0.2f, 4.0f ) )


layer_t layer_add_img(
	unsigned int layer_group,
	unsigned int gfx_layer,
	float offsetx,
	float offsety,
	float movex,
	float movey,
    float width,
    float height
)
{
	layer_t layer = { 0 };
	layer.type = LAYER_TYPE_IMAGE;
	layer.data.img.layer_group = layer_group;
	layer.data.img.gfx_layer = gfx_layer;
	layer.data.img.offsetx = offsetx;
	layer.data.img.offsety = offsety;
	layer.data.img.movex = movex;
	layer.data.img.movey = movey;
	layer.data.img.width = width;
	layer.data.img.height = height;
	return layer;
}

layer_t layer_add_rain( unsigned int layer_group, unsigned int gfx_layer )
{
	layer_t layer = { 0 };
	layer.type = LAYER_TYPE_RAIN;
	layer.data.rain.layer_group = layer_group;
	layer.data.rain.gfx_layer = gfx_layer;
	for ( size_t i = 0; i < RAIN_COUNT; ++i )
	{
		layer.data.rain.drops[ i ].h = RAIN_H();
		layer.data.rain.drops[ i ].y = rand_range( -layer.data.rain.drops[ i ].h - 32.0f, 224.0f );
		layer.data.rain.drops[ i ].vy = RAIN_VY();
		unsigned int x = ( unsigned int )( i ) % ( WINDOW_WIDTH_PIXELS / 2 );
		layer.data.rain.drops[ i ].gfx = engine_add_rect(
            gfx_layer,
			( rect_t ){ ( float )( x * 2 ), layer.data.rain.drops[ i ].y, 1.0f, layer.data.rain.drops[ i ].h },
			4,
            0.5f
		);
	}
	return layer;
}

void layer_update( layer_t * layer )
{
    switch ( layer->type )
    {
        case LAYER_TYPE_IMAGE:
        {
            // Update logic for image layers if needed
            const float movex = layer->data.img.movex;
            const float movey = layer->data.img.movey;
            const float width = layer->data.img.width;
            const float height = layer->data.img.height;
            layer->data.img.offsetx += movex;
            layer->data.img.offsety += movey;
            while ( layer->data.img.offsetx < -width )
            {
                layer->data.img.offsetx += width;
            }
            while ( layer->data.img.offsetx > width )
            {
                layer->data.img.offsetx -= width;
            }
            while ( layer->data.img.offsety < -height )
            {
                layer->data.img.offsety += height;
            }
            while ( layer->data.img.offsety > height )
            {
                layer->data.img.offsety -= height;
            }
            const float offsetx = layer->data.img.offsetx;
            const float offsety = layer->data.img.offsety;
            engine_update_img_layer_offset( layer->data.img.layer_group, layer->data.img.gfx_layer, offsetx, offsety );
        }
        break;
        case LAYER_TYPE_RAIN:
        {
            for ( size_t i = 0; i < RAIN_COUNT; ++i )
            {
                layer->data.rain.drops[ i ].y += layer->data.rain.drops[ i ].vy;
                if ( layer->data.rain.drops[ i ].y > WINDOW_HEIGHT_PIXELS_F )
                {
                    layer->data.rain.drops[ i ].h = RAIN_H();
                    layer->data.rain.drops[ i ].y = RAIN_Y( layer->data.rain.drops[ i ].h );
                    layer->data.rain.drops[ i ].vy = RAIN_VY();
                }
                engine_set_rect_y( layer->data.rain.layer_group, layer->data.rain.gfx_layer, layer->data.rain.drops[ i ].gfx, layer->data.rain.drops[ i ].y );
                engine_set_rect_h( layer->data.rain.layer_group, layer->data.rain.gfx_layer, layer->data.rain.drops[ i ].gfx, layer->data.rain.drops[ i ].h );
            }
        }
        break;
    }
}
