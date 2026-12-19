#include "data.h"
#include "ow.h"
#include "state.h"

#define OW_PLAYER_MAXSPEED 2.0f

void ow_init( ow_t * overworld, camera_t * camera )
{
    data_get_overworld( overworld );

    // Generate water BG covering bottom o’ whole map.
    engine_init_layer( LAYER_GROUP_BG, 0, GFX_LAYER_TYPE_TILEMAP16 );
    char water_tilemap[ overworld->map.width * overworld->map.height * 4 ];
    for ( unsigned int y = 0; y < overworld->map.height; ++y )
    {
        for ( unsigned int x = 0; x < overworld->map.width; ++x )
        {
            // Use water tile with 8-frame animation for all tiles.
            const unsigned int i = ( y * overworld->map.width + x ) * 4;
            water_tilemap[ i + GFX_TILE_SRCX ] = 0;
            water_tilemap[ i + GFX_TILE_SRCY ] = 0;
            water_tilemap[ i + GFX_TILE_ANIM_COUNT ] = 8;
            water_tilemap[ i + GFX_TILE_ANIM_SPEED ] = 8;
        }
    }
    engine_set_tilemap16( LAYER_GROUP_BG, 0, water_tilemap, overworld->map.width, overworld->map.height );

    // Init player.
    overworld->player.vx = 0.0f;
    overworld->player.vy = 0.0f;
    overworld->player.accx = 0.0f;
    overworld->player.accy = 0.0f;
    overworld->player.animation_timer = 0;
    overworld->player.animation_frame = 0;
    overworld->player.gfx = engine_add_sprite(
        0,
        ( rect_t ){ overworld->player.x, overworld->player.y, 16.0f, 16.0f },
        ( rect_t ){ 0.0f, 16.0f, 16.0f, 16.0f }
    );

    // Init with camera centered on player.
    camera_center_sprite
    (
        camera,
        overworld->player.x,
        overworld->player.y,
        16.0f,
        16.0f,
        overworld->map.width,
        overworld->map.height
    );
}

void ow_update( ow_t * overworld, camera_t * camera )
{
    // Handle player input and movement.
    if ( input_pressed_right() )
    {
        overworld->player.accx = 0.1f;
    }
    else if ( input_pressed_left() )
    {
        overworld->player.accx = -0.1f;
    }
    else
    {
        overworld->player.accx = 0.0f;
        overworld->player.vx /= 1.25f;
    }

    if ( input_pressed_down() )
    {
        overworld->player.accy = 0.1f;
    }
    else if ( input_pressed_up() )
    {
        overworld->player.accy = -0.1f;
    }
    else
    {
        overworld->player.accy = 0.0f;
        overworld->player.vy /= 1.25f;
    }

    overworld->player.vx += overworld->player.accx;

    if ( overworld->player.vx > OW_PLAYER_MAXSPEED )
    {
        overworld->player.vx = OW_PLAYER_MAXSPEED;
    }
    else if ( overworld->player.vx < -OW_PLAYER_MAXSPEED )
    {
        overworld->player.vx = -OW_PLAYER_MAXSPEED;
    }

    overworld->player.x += overworld->player.vx;

    overworld->player.vy += overworld->player.accy;

    if ( overworld->player.vy > OW_PLAYER_MAXSPEED )
    {
        overworld->player.vy = OW_PLAYER_MAXSPEED;
    }
    else if ( overworld->player.vy < -OW_PLAYER_MAXSPEED )
    {
        overworld->player.vy = -OW_PLAYER_MAXSPEED;
    }

    overworld->player.y += overworld->player.vy;

    engine_set_sprite_x( 0, overworld->player.gfx, overworld->player.x );
    engine_set_sprite_y( 0, overworld->player.gfx, overworld->player.y );


    // Update player animation.
    ++overworld->player.animation_timer;
    if ( overworld->player.animation_timer == 0 )
    {
        ++overworld->player.animation_frame;
        const float srcx = overworld->player.animation_frame % 2 == 0
            ? 0.0f
            : overworld->player.animation_frame == 1
                ? 16.0f
                : 32.0f;
        engine_set_sprite_src_x( 0, overworld->player.gfx, srcx );
    }

    // Update camera.
	camera_follow_sprite
	(
		camera,
		overworld->player.x,
		overworld->player.y,
		16.0f,
		16.0f,
		overworld->map.width,
		overworld->map.height
	);

    // Play level on confirm.
    if ( input_pressed_jump() )
    {
        state_change( STATE_LEVEL );
    }
}
