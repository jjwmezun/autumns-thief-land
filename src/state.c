#include "data.h"
#include "dir.h"
#include "event.h"
#include "inventory.h"
#include "state.h"
#include <stdlib.h>
#include <string.h>

#include <stdio.h>

#define STATE_TRANS_NORMAL 0
#define STATE_TRANS_OUT    1
#define STATE_TRANS_IN     2

#define ZOOM_SPEED 0.25f

static state_t global_state;
static unsigned int state_trans = STATE_TRANS_NORMAL;
static float zoom = 1.0f;
static unsigned int next_state = STATE_TITLE;

static void state_init_lv( camera_t * camera );
static void state_init_ow( camera_t * camera );
static void state_update_lv( camera_t * camera );
static void state_update_ow( camera_t * camera );
static void state_update_title( camera_t * camera );

void state_change( unsigned int new_state )
{
    next_state = new_state;
    state_trans = STATE_TRANS_OUT;
}

void state_update( camera_t * camera )
{
    switch ( state_trans )
    {
        // Update current state in normal transition.
        case STATE_TRANS_NORMAL:
        {
            switch ( global_state.type )
            {
                case STATE_TITLE:
                    state_update_title( camera );
                break;
                case STATE_LEVEL:
                    state_update_lv( camera );
                break;
                case STATE_OVERWORLD:
                    state_update_ow( camera );
                break;
            }
        }
        break;
        case STATE_TRANS_OUT:
            // Blur out as transitioning out.
			zoom += ZOOM_SPEED;
			engine_set_blur_zoom( zoom );

            // When blur has completed…
            if ( zoom >= 12.0f )
            {
                // Set to blur out.
                state_trans = STATE_TRANS_IN;

                // Reset gfx & state.
                switch ( global_state.type )
                {
                    case STATE_LEVEL:
                        map_free( &global_state.data.level.map );
                    break;
                }
                engine_clear_gfx();
                memset( &global_state, 0, sizeof( global_state ) );

                // Init next state.
                switch ( next_state )
                {
                    case STATE_TITLE:
                        state_init_title( camera );
                    break;
                    case STATE_LEVEL:
                        state_init_lv( camera );
                    break;
                    case STATE_OVERWORLD:
                        state_init_ow( camera );
                    break;
                }

                global_state.type = next_state;
            }
        break;
        case STATE_TRANS_IN:
            // Blur in as transitioning in.
            zoom -= ZOOM_SPEED;

            // Clamp zoom to minimum value.
            if ( zoom <= 1.0f )
            {
                zoom = 1.0f;
            }

            engine_set_blur_zoom( zoom );

            // When done blurring in, switch to normal transition state.
            if ( zoom <= 1.0f )
            {
                state_trans = STATE_TRANS_NORMAL;
            }
        break;
    }
}

static void state_init_lv( camera_t * camera )
{
    event_reset();

    // Init level.
	level_data_t level_data = data_get_level_data( 2 );
	data_get_map_data( level_data.map_pointers[ 0 ], &global_state.data.level.map, &global_state.data.level.sprite_system );

	// Init texture.
	unsigned char pixels[ 2048 * 2048 ];
	memset( pixels, 0, 2048 * 2048 );
	unsigned char * block_gfx_data = data_get_universal_block_gfx_data();
	for ( size_t y = 0; y < 1024; ++y )
	{
		for ( size_t x = 0; x < 1024; ++x )
		{
			pixels[ y * 2048 + x ] = block_gfx_data[ y * 1024 + x ] * 32;
		}
	}
	unsigned char * sprite_gfx_data = data_get_sprite_gfx_data();
	for ( size_t y = 0; y < 1024; ++y )
	{
		for ( size_t x = 0; x < 512; ++x )
		{
			pixels[ y * 2048 + 1024 + x ] = sprite_gfx_data[ y * 512 + x ] * 32;
		}
	}
	unsigned char * charset_gfx_data = data_get_charset_gfx_data();
	for ( size_t y = 0; y < 1024; ++y )
	{
		for ( size_t x = 0; x < 512; ++x )
		{
			pixels[ y * 2048 + 1536 + x ] = charset_gfx_data[ y * 512 + x ] * 32;
		}
	}
	engine_change_texture( pixels );
    free( block_gfx_data );
    free( sprite_gfx_data );
    free( charset_gfx_data );

	// Init palette.
	const size_t palette_count = data_get_main_palette_count();
	unsigned char * colors = data_get_main_palette_data();
	engine_set_palettes( colors, palette_count );
	free( colors );
	engine_set_palette_index( global_state.data.level.map.palette );

    // Reset camera.
    camera->x = 0.0f;
    camera->y = 0.0f;
}

static void state_init_ow( camera_t * camera )
{
    // Init BG.
    unsigned int bg_color_type = DIR_NONE;
    color_t bg_color = { 0.345f, 0.722f, 0.973f, 1.0f };
	engine_set_bg_color_gradient( bg_color_type, bg_color, bg_color );

	// Init texture.
	unsigned char pixels[ 2048 * 2048 ];
	memset( pixels, 0, 2048 * 2048 );
    unsigned char * overworld_gfx_data = data_get_overworld_gfx_data();
    for ( size_t y = 0; y < 1024; ++y )
    {
        for ( size_t x = 0; x < 1024; ++x )
        {
            pixels[ y * 2048 + x ] = overworld_gfx_data[ y * 1024 + x ] * 32;
        }
    }
	unsigned char * charset_gfx_data = data_get_charset_gfx_data();
	for ( size_t y = 0; y < 1024; ++y )
	{
		for ( size_t x = 0; x < 512; ++x )
		{
			pixels[ y * 2048 + 1536 + x ] = charset_gfx_data[ y * 512 + x ] * 32;
		}
	}
	engine_change_texture( pixels );
    free( overworld_gfx_data );
    free( charset_gfx_data );

	// Init palette.
	const size_t palette_count = data_get_overworld_palette_count();
	unsigned char * colors = data_get_overworld_palette_data();
	engine_set_palettes( colors, palette_count );
	free( colors );

    ow_init( &global_state.data.overworld, camera );
}

void state_init_title( camera_t * camera )
{
    // Init BG.
    unsigned int bg_color_type = DIR_NONE;
    color_t bg_color = { 1.0f, 1.0f, 1.0f, 1.0f };
	engine_set_bg_color_gradient( bg_color_type, bg_color, bg_color );

	// Init texture.
	unsigned char pixels[ 2048 * 2048 ];
	memset( pixels, 0, 2048 * 2048 );
	unsigned char * charset_gfx_data = data_get_charset_gfx_data();
	for ( size_t y = 0; y < 1024; ++y )
	{
		for ( size_t x = 0; x < 512; ++x )
		{
			pixels[ y * 2048 + 1536 + x ] = charset_gfx_data[ y * 512 + x ] * 32;
		}
	}
	engine_change_texture( pixels );
    free( charset_gfx_data );

	// Init palette.
	const size_t palette_count = data_get_main_palette_count();
	unsigned char * colors = data_get_main_palette_data();
	engine_set_palettes( colors, palette_count );
	free( colors );

    // Reset camera.
    camera->x = 0.0f;
    camera->y = 0.0f;

    // Init title text.
    char * title = "AUTUMN'S THIEF LAND";
    float x = 0.0f;
    unsigned int i = 0;

    engine_init_layer( LAYER_GROUP_FG, 0, GFX_LAYER_TYPE_TILE );

    while ( *title != '\0' )
    {
        float srcx = 0.0f;

        switch ( *title )
        {
            case ( '\'' ):
                srcx = 54.0f;
            break;
            case ( ' ' ):
                // Skip spaces.
                srcx = -1.0f;
            break;
            default:
                srcx = ( float )( *title - 'A' ) + 10.0f;
            break;
        }

        // Skip spaces.
        if ( srcx >= 0.0f )
        {
            global_state.data.title.letters[ i ].diry = DIRY_UP;
            global_state.data.title.letters[ i ].y = 0.0f;
            global_state.data.title.letters[ i ].accy = 0.0f;
            global_state.data.title.letters[ i ].vy = 0.0f;
            global_state.data.title.letters[ i ].delay = i * 8;
            global_state.data.title.letters[ i ].gfx = engine_add_tile(
                LAYER_GROUP_FG,
                0,
                ( tile_gfx_args_t ){
                    .x = 16.0f + x,
                    .y = 16.0f,
                    .srcx = get_tileset_charset_x( srcx ),
                    .srcy = get_tileset_charset_y( 0.0f )
                }
            );
            ++i;
        }

        ++title;
        x += 8.0f;
    }
}

static void state_update_lv( camera_t * camera )
{
    // Update sprites.
    sprite_system_update( &global_state.data.level.sprite_system, &global_state.data.level.map, camera );

    // Update map layers.
    for ( size_t i = 0; i < global_state.data.level.map.layer_count; ++i )
    {
        layer_update( &global_state.data.level.map.layers[ i ] );
    }

    // Update inventory.
    inventory_update();
    engine_lv_inventory_update( inventory_get_lv_pts_display() );

    // If failure, return to o’erworld.
    if ( event_get_failure() )
    {
        state_trans = STATE_TRANS_OUT;
        next_state = STATE_OVERWORLD;
    }
}

static void state_update_ow( camera_t * camera )
{
    ow_update( &global_state.data.overworld, camera );
}

static void state_update_title( camera_t * camera )
{
    // Update letter positioning.
    for ( unsigned int i = 0; i < 17; ++i )
    {
        letter_t * letter = &global_state.data.title.letters[ i ];

        if ( letter->delay > 0 )
        {
            --letter->delay;
            continue;
        }

        switch ( letter->diry )
        {
            case DIRY_UP:
                letter->accy = -0.1f;
            break;
            case DIRY_DOWN:
                letter->accy = 0.1f;
            break;
        }

        letter->vy += letter->accy;

        if ( letter->vy < -1.0f )
        {
            letter->vy = -1.0f;
        }
        else if ( letter->vy > 1.0f )
        {
            letter->vy = 1.0f;
        }

        letter->y += letter->vy;

        if ( letter->y < 12.0f )
        {
            letter->diry = DIRY_DOWN;
        }
        else if ( letter->y > 20.0f )
        {
            letter->diry = DIRY_UP;
        }

        engine_set_tile_y(
            LAYER_GROUP_FG,
            0,
            letter->gfx,
            letter->y
        );
    }

    // When pressing the main button, move on to level state.
    if ( input_pressed_jump() )
    {
        state_trans = STATE_TRANS_OUT;
        next_state = STATE_OVERWORLD;
    }
}