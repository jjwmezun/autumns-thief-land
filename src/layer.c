#include "layer.h"
#include "rand.h"

#define RAIN_H() ( rand_range( 32.0f, 320.0f ) )
#define RAIN_Y( h ) ( rand_range( -( h ) - 4.0f, -( h ) - 224.0f ) )
#define RAIN_VY() ( rand_range( 0.2f, 4.0f ) )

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
