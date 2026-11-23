#include "config.h"
#include <math.h>
#include "player.h"
#include "rand.h"
#include "sprite.h"
#include <string.h>

#include <stdio.h>

sprite_t sprite_create( float x, float y, sprite_type_t type, unsigned int gfx_layer )
{
	// Convert to pixel coordinates.
	x *= 16.0f;
	y *= 16.0f;

	float w = 16.0f;
	float h = 16.0f;

	sprite_t sprite = ( sprite_t ){
		.w = w,
		.h = h,
		.x = x,
		.y = y,
		.accx = 0.0f,
		.vx = 0.0f,
		.accy = 0.0f,
		.vy = 0.0f,
		.startgravity = 0.1f,
		.maxgravity = 3.0f,
		.startspeed = 0.1f,
		.maxspeed = 1.0f,
		.startjump = 2.0f,
		.jumpacc = 0.2f,
		.maxjump = 3.0f,
		.bounce = 0.0f,
		.friction = 0.25f,
		.onground = 0,
		.isjumping = 0,
		.isunderwater = 0,
		.dirx = SPRITE_DIRX_LEFT,
		.isdead = 0,
		.isairborne = 0,
		.interacts_with_map = 1,
		.collided_left_solid = 0,
		.collided_left_slope = 0,
		.collided_right_solid = 0,
		.collided_right_slope = 0,
		.collided_bottom_solid = 0,
		.collided_bottom_slope = 0,
		.collided_bottom_slope_steepness = TILE_FLAT,
        .type = type,
		.gfx_layer = gfx_layer,
		.hitbox = {
			.lpadding = 1.0f,
			.rpadding = 1.0f,
			.tpadding = 1.0f,
			.bpadding = 0.0f
		},
	};

	switch ( type )
	{
		case SPRITE_TYPE_PLAYER:
		{
			sprite.w = 18.0f;
			sprite.h = 30.0f;
			sprite.specific.player.startspeed = sprite.startspeed;
			sprite.specific.player.maxspeed = sprite.maxspeed;
			sprite.specific.player.maxjump = sprite.maxjump;
			sprite.specific.player.startgravity = sprite.startgravity;
			sprite.specific.player.maxgravity = sprite.maxgravity;
			sprite.specific.player.jump_padding = 0.0;
			sprite.specific.player.isducking = 0;
			sprite.specific.player.jumplock = 0;
			sprite.specific.player.state = SPRITE_PLAYER_STATE_NORMAL;
			sprite.specific.player.walktimer = 0;
			sprite.specific.player.walkanimation = 0;
			sprite.hitbox.tpadding = 6.0f;

			sprite.graphics = engine_add_sprite(
				gfx_layer,
				( rect_t ){ sprite.x, sprite.y, sprite.w, sprite.h },
				( rect_t ){ get_tileset_sprite_x( 0.0f ), get_tileset_sprite_y( 0.0f ), sprite.w, sprite.h }
			);
		}
		break;
		case SPRITE_TYPE_APPLE:
		{
			sprite.startspeed = 0.05f;
			sprite.maxspeed = 0.5f;

			sprite.graphics = engine_add_sprite(
				gfx_layer,
				( rect_t ){ sprite.x, sprite.y, sprite.w, sprite.h },
				( rect_t ){ get_tileset_sprite_x( 0.0f ), get_tileset_sprite_y( 60.0f ), sprite.w, sprite.h }
			);
		}
		break;
		case SPRITE_TYPE_POLLO_STILL:
		{
			sprite.w = 16.0f;
			sprite.h = 26.0f;
		}
		break;
		case SPRITE_TYPE_POLLO_SPIN:
		{
			sprite.w = 16.0f;
			sprite.h = 26.0f;
			sprite.hitbox.bpadding = 1.0f;
			sprite.isairborne = 1;
			sprite.interacts_with_map = 0;
			sprite.specific.pollo.origx = sprite.x + sprite.w / 2.0f;
			sprite.specific.pollo.origy = sprite.y + sprite.h / 4.0f;
			sprite.specific.pollo.angle = 0.0f;
			sprite.specific.pollo.diry = 0;
		}
		break;
		case SPRITE_TYPE_POLLO_MOVE_HORIZONTAL:
		case SPRITE_TYPE_POLLO_MOVE_VERTICAL:
		{
			sprite.w = 16.0f;
			sprite.h = 26.0f;
			sprite.hitbox.bpadding = 1.0f;
			sprite.isairborne = 1;
			sprite.interacts_with_map = 0;
			sprite.specific.pollo.origx = sprite.x;
			sprite.specific.pollo.origy = sprite.y;
			sprite.specific.pollo.angle = 0.0f;
			sprite.specific.pollo.diry = 0;
		}
		break;
		case SPRITE_TYPE_CRAB:
		{
		}
		break;
		case SPRITE_TYPE_TRUCK:
		{
			sprite.w = 40;
			sprite.h = 32;
		}
		break;
		case SPRITE_TYPE_BEE_STILL:
		case SPRITE_TYPE_BEE_SPIN:
		case SPRITE_TYPE_BEE_MOVE_HORIZONTAL:
		case SPRITE_TYPE_BEE_MOVE_VERTICAL:
		{
			sprite.w = 24.0f;
			sprite.h = 24.0f;
			sprite.hitbox.bpadding = 1.0f;
			sprite.isairborne = 1;
			sprite.interacts_with_map = 0;
			sprite.specific.bee.origx = sprite.x;
			sprite.specific.bee.origy = sprite.y;
			sprite.specific.bee.angle = 0.0f;
			sprite.specific.bee.dir = 0;
		}
		break;
		case SPRITE_TYPE_HYDRANT:
			sprite.specific.hydrant.awake = 0;
			sprite.specific.hydrant.timer = 0.0f;
			sprite.startjump = 0.5f;
			sprite.jumpacc = 0.1f;
			sprite.maxjump = 1.0f;
			sprite.startspeed = 0.15f;
			sprite.maxspeed = 1.5f;
		break;
		default:
		break;
	}

	#ifdef DEBUG
		sprite.graphics.rect = engine_add_graphic(
			( rect_t ){ sprite.x, sprite.y, sprite.w, sprite.h },
			( color_t ){ 1.0f, 0.0f, 0.0f, 1.0f }
		);
		sprite.graphics.lcollision = engine_add_graphic(
			( rect_t ){ BOUNDLX( &sprite ), BOUNDLRY( &sprite ), 1.0f, BOUNDLRH( &sprite ) },
			( color_t ){ 0.0f, 0.5f, 0.5f, 1.0f }
		);
		sprite.graphics.rcollision = engine_add_graphic(
			( rect_t ){ BOUNDRX( &sprite ) - 1.0f, BOUNDLRY( &sprite ), 1.0f, BOUNDLRH( &sprite ) },
			( color_t ){ 0.0f, 0.5f, 0.5f, 1.0f }
		);
		sprite.graphics.bcollision = engine_add_graphic(
			( rect_t ){ BOUNDTBX( &sprite ), BOUNDBY( &sprite ) - 1.0f, BOUNDTBW( &sprite ), 1.0f },
			( color_t ){ 0.0f, 0.5f, 0.5f, 1.0f }
		);
		sprite.graphics.tcollision = engine_add_graphic(
			( rect_t ){ BOUNDTBX( &sprite ), BOUNDTY( &sprite ), BOUNDTBW( &sprite ), 1.0f },
			( color_t ){ 0.0f, 0.5f, 0.5f, 1.0f }
		);
		sprite.graphics.slopepoint = engine_add_graphic(
			( rect_t ){ SLOPEPOINTX( &sprite ), SLOPEPOINTY( &sprite ), 1.0f, 1.0f },
			( color_t ){ 0.0f, 0.5f, 0.5f, 1.0f }
		);
	#endif

	return sprite;
}

void sprite_interact( sprite_t * a, sprite_t * b )
{
	// Dead sprites tell no tales.
	if ( a->isdead || b->isdead )
	{
		return;
	}

	switch ( a->type )
	{
		case ( SPRITE_TYPE_PLAYER ):
		{
			player_interact( a, b );
		}
		break;
		default:
		break;
	}
};

void sprite_update( map_t * map, sprite_t * sprite, camera_t * camera )
{
	// Reset collision flags.
	sprite->collided_bottom_solid = 0;
	sprite->collided_left_solid = 0;
	sprite->collided_right_solid = 0;
	sprite->collided_left_slope = 0;
	sprite->collided_bottom_slope = 0;
	sprite->collided_right_slope = 0;
	sprite->collided_bottom_slope = 0;
	sprite->collided_bottom_slope_dir = TILE_LEFT;
	sprite->collided_bottom_slope_steepness = TILE_FLAT;
	sprite->onground = 0;

	switch ( sprite->type )
	{
		case ( SPRITE_TYPE_PLAYER ):
		{
			player_update( map, sprite, camera );
		}
		break;
		case ( SPRITE_TYPE_APPLE ):
		{
			if ( sprite->isdead )
			{
				sprite_fall( sprite );
			}
			else
			{
				sprite_falling_and_jumping( map, sprite );
				sprite_move_x( sprite );
				sprite_map_interaction( map, sprite );
				sprite_move_in_direction( sprite );
				sprite_turn_on_collision( sprite );

				// Update animation.
				++sprite->specific.apple.walktimer;
				if ( sprite->specific.apple.walktimer == 0 )
				{
					++sprite->specific.apple.walkanimation;
					const float srcx = sprite->specific.apple.walkanimation % 2 == 0
						? 0.0f
						: sprite->specific.apple.walkanimation == 1
							? 16.0f
							: 32.0f;
					engine_set_sprite_src_x( sprite->gfx_layer, sprite->graphics, get_tileset_sprite_x( srcx ) );
				}
			}

			engine_set_sprite_x( sprite->gfx_layer, sprite->graphics, sprite->x );
			engine_set_sprite_y( sprite->gfx_layer, sprite->graphics, sprite->y - sprite->h );
			engine_set_sprite_flip_x( sprite->gfx_layer, sprite->graphics, sprite->dirx );
		}
		break;
		case ( SPRITE_TYPE_POLLO_STILL ):
		{
			if ( sprite->isdead )
			{
				sprite_fall( sprite );
			}
			else
			{
				sprite_falling_and_jumping( map, sprite );
				sprite_move_x( sprite );
				sprite_map_interaction( map, sprite );
				sprite_move_in_direction( sprite );
				sprite_turn_on_collision( sprite );
				sprite_jump_when_on_ground( sprite );
			}
		}
		break;
		case ( SPRITE_TYPE_POLLO_SPIN ):
		{
			if ( sprite->isdead )
			{
				sprite_fall( sprite );
			}
			else
			{
				sprite->x = ( sprite->specific.pollo.origx + cosf( sprite->specific.pollo.angle ) * 64.0f ) - ( sprite->w / 2.0f );
				sprite->y = ( sprite->specific.pollo.origy + sinf( sprite->specific.pollo.angle ) * 64.0f ) - ( sprite->h / 4.0f );
				sprite->specific.pollo.angle += 0.05f;
			}
		}
		break;
		case ( SPRITE_TYPE_POLLO_MOVE_HORIZONTAL ):
		{

			if ( sprite->isdead )
			{
				sprite_fall( sprite );
			}
			else
			{
				switch ( sprite->dirx )
				{
					case ( SPRITE_DIRX_LEFT ):
					{
						sprite->accx = -sprite->startspeed;
						if ( sprite->x < sprite->specific.pollo.origx - 64.0f )
						{
							sprite->dirx = SPRITE_DIRX_RIGHT;
						}
					}
					break;
					case ( SPRITE_DIRX_RIGHT ):
					{
						sprite->accx = sprite->startspeed;
						if ( sprite->x > sprite->specific.pollo.origx + 64.0f )
						{
							sprite->dirx = SPRITE_DIRX_LEFT;
						}
					}
					break;
				}

				// Flutter up & down a bit.
				switch ( sprite->specific.pollo.diry )
				{
					case ( SPRITE_DIRX_LEFT ):
					{
						sprite->accy = -0.01f;
						if ( sprite->y < sprite->specific.pollo.origy - 1.0f )
						{
							sprite->specific.pollo.diry = SPRITE_DIRX_RIGHT;
						}
					}
					break;
					case ( SPRITE_DIRX_RIGHT ):
					{
						sprite->accy = 0.01f;
						if ( sprite->y > sprite->specific.pollo.origy + 1.0f )
						{
							sprite->specific.pollo.diry = SPRITE_DIRX_LEFT;
						}
					}
					break;
				}
				sprite_move_x( sprite );
				sprite->vy += sprite->accy;
				if ( sprite->vy > 0.05f )
				{
					sprite->vy = 0.05f;
				}
				else if ( sprite->vy < -0.05f )
				{
					sprite->vy = -0.05f;
				}
				sprite->y += sprite->vy;
			}
		}
		break;
		case ( SPRITE_TYPE_POLLO_MOVE_VERTICAL ):
		{
			if ( sprite->isdead )
			{
				sprite_fall( sprite );
			}
			else
			{
				switch ( sprite->specific.pollo.diry )
				{
					case ( SPRITE_DIRX_LEFT ):
					{
						sprite->accy = -sprite->startspeed;
						if ( sprite->y < sprite->specific.pollo.origy - 64.0f )
						{
							sprite->specific.pollo.diry = SPRITE_DIRX_RIGHT;
						}
					}
					break;
					case ( SPRITE_DIRX_RIGHT ):
					{
						sprite->accy = sprite->startspeed;
						if ( sprite->y > sprite->specific.pollo.origy + 64.0f )
						{
							sprite->specific.pollo.diry = SPRITE_DIRX_LEFT;
						}
					}
					break;
				}
				sprite_move_x( sprite );
				sprite->vy += sprite->accy;
				if ( sprite->vy > sprite->maxspeed )
				{
					sprite->vy = sprite->maxspeed;
				}
				else if ( sprite->vy < -sprite->maxspeed )
				{
					sprite->vy = -sprite->maxspeed;
				}
				sprite->y += sprite->vy;
			}
		}
		break;
		case ( SPRITE_TYPE_CRAB ):
		{
			sprite_falling_and_jumping( map, sprite );
			sprite_move_x( sprite );
			sprite_map_interaction( map, sprite );
		}
		break;
		case ( SPRITE_TYPE_TRUCK ):
		{
			sprite_falling_and_jumping( map, sprite );
			sprite_move_x( sprite );
			sprite_map_interaction( map, sprite );
			sprite_move_in_direction( sprite );
			sprite_turn_on_collision( sprite );
		}
		break;
		case ( SPRITE_TYPE_BEE_STILL ):
		{
			const float xadjust = rand_range( -1.0f, 1.0f );
			const float yadjust = rand_range( -1.0f, 1.0f );
			sprite->x = sprite->specific.bee.origx + xadjust;
			sprite->y = sprite->specific.bee.origy + yadjust;
		}
		break;
		case ( SPRITE_TYPE_BEE_SPIN ):
		{
			sprite->x = sprite->specific.bee.origx - ( sprite->w / 4.0f ) + cosf( sprite->specific.bee.angle ) * 64.0f;
			sprite->y = sprite->specific.bee.origy + sinf( sprite->specific.bee.angle ) * 64.0f;
			sprite->specific.bee.angle += 0.05f;
		}
		break;
		case ( SPRITE_TYPE_BEE_MOVE_HORIZONTAL ):
		{
			switch ( sprite->specific.bee.dir )
			{
				case ( SPRITE_DIRX_LEFT ):
				{
					sprite->accx = -sprite->startspeed;
					if ( sprite->x < sprite->specific.bee.origx - 64.0f )
					{
						sprite->specific.bee.dir = SPRITE_DIRX_RIGHT;
					}
				}
				break;
				case ( SPRITE_DIRX_RIGHT ):
				{
					sprite->accx = sprite->startspeed;
					if ( sprite->x > sprite->specific.bee.origx + 64.0f )
					{
						sprite->specific.bee.dir = SPRITE_DIRX_LEFT;
					}
				}
				break;
			}
			sprite_move_x( sprite );
		}
		break;
		case ( SPRITE_TYPE_BEE_MOVE_VERTICAL ):
		{
			switch ( sprite->specific.bee.dir )
			{
				case ( SPRITE_DIRX_LEFT ):
				{
					sprite->accy = -sprite->startspeed;
					if ( sprite->y < sprite->specific.bee.origy - 64.0f )
					{
						sprite->specific.bee.dir = SPRITE_DIRX_RIGHT;
					}
				}
				break;
				case ( SPRITE_DIRX_RIGHT ):
				{
					sprite->accy = sprite->startspeed;
					if ( sprite->y > sprite->specific.bee.origy + 64.0f )
					{
						sprite->specific.bee.dir = SPRITE_DIRX_LEFT;
					}
				}
				break;
			}
			sprite->vy += sprite->accy;
			if ( sprite->vy > sprite->maxspeed )
			{
				sprite->vy = sprite->maxspeed;
			}
			else if ( sprite->vy < -sprite->maxspeed )
			{
				sprite->vy = -sprite->maxspeed;
			}
			sprite->y += sprite->vy;
		}
		break;
		case ( SPRITE_TYPE_HYDRANT ):
		{
			if ( sprite->isdead )
			{
				sprite_fall( sprite );
			}
			else
			{
				sprite_falling_and_jumping( map, sprite );
				sprite_move_x( sprite );
				sprite_map_interaction( map, sprite );

				if ( sprite->specific.hydrant.awake )
				{
					sprite->specific.hydrant.timer += 1.0f;
					if ( sprite->specific.hydrant.timer >= 32.0f )
					{
						sprite->specific.hydrant.timer = 32.0f;
						sprite_jump_when_on_ground( sprite );
					}
				}
			}
		}
	}

	#ifdef DEBUG
		// Update sprite graphics.
		engine_set_graphic_x( sprite->graphics.rect, sprite->x );
		engine_set_graphic_y( sprite->graphics.rect, sprite->y - sprite->h );
		engine_set_graphic_h( sprite->graphics.rect, sprite->h );

		engine_set_graphic_x( sprite->graphics.lcollision, BOUNDLX( sprite ) );
		engine_set_graphic_y( sprite->graphics.lcollision, BOUNDLRY( sprite ) );
		engine_set_graphic_h( sprite->graphics.lcollision, BOUNDLRH( sprite ) );
		
		engine_set_graphic_x( sprite->graphics.rcollision, BOUNDRX( sprite ) - 1.0f );
		engine_set_graphic_y( sprite->graphics.rcollision, BOUNDLRY( sprite ) );
		engine_set_graphic_h( sprite->graphics.rcollision, BOUNDLRH( sprite ) );

		engine_set_graphic_x( sprite->graphics.bcollision, BOUNDTBX( sprite ) );
		engine_set_graphic_y( sprite->graphics.bcollision, BOUNDBY( sprite ) - 1.0f );

		engine_set_graphic_x( sprite->graphics.tcollision, BOUNDTBX( sprite ) );
		engine_set_graphic_y( sprite->graphics.tcollision, BOUNDTY( sprite ) );

		engine_set_graphic_x( sprite->graphics.slopepoint, SLOPEPOINTX( sprite ) );
		engine_set_graphic_y( sprite->graphics.slopepoint, SLOPEPOINTY( sprite ) );
	#endif
}

void sprite_interact_move_toward( sprite_t * a, sprite_t * b )
{
	if ( a->x + a->w / 2.0f < b->x + b->w / 2.0f )
	{
		b->accx = -b->startspeed;
		b->dirx = SPRITE_DIRX_LEFT;
	}
	else
	{
		b->accx = b->startspeed;
		b->dirx = SPRITE_DIRX_RIGHT;
	}
}

unsigned int sprite_interact_test_bop( sprite_t * a, sprite_t * b, float padding )
{
	// Test for bopping the sprite on the head,
	// & if so, bounce off the enemy & kill it.
	if ( sprite_interact_test_top_collision( a, b, padding ) )
	{
		a->isjumping = 1;
		a->bounce = 0.5f;
		a->vy = -( a->startjump + a->bounce );
		a->accy = -( a->jumpacc + a->bounce );
		b->isdead = 1;
		return 1;
	}
	return 0;
}

void sprite_interact_test_harm( sprite_t * a, sprite_t * b )
{
	// Test for sprite harming the player.
	if
	(
		a->y - b->h < b->y &&
		a->y > b->y - b->h &&
		a->x + a->w > b->x &&
		a->x < b->x + b->w
	)
	{
		printf( "¡OUCH!\n" );
	}
}

unsigned int sprite_interact_test_top_collision( sprite_t * a, sprite_t * b, float padding )
{
	return
	(
		a->y < b->y - b->h + padding &&
		a->y > b->y - b->h &&
		a->x + a->w > b->x &&
		a->x < b->x + b->w
	);
}

void sprite_fall( sprite_t * sprite )
{
	sprite->accy = sprite->startgravity;
	sprite->vy += sprite->accy;
	if ( sprite->vy > sprite->maxgravity )
	{
		sprite->vy = sprite->maxgravity;
	}
	sprite->y += sprite->vy;
}

void sprite_falling_and_jumping( const map_t * map, sprite_t * sprite )
{
	const float startgravity = sprite->isunderwater ? sprite->startgravity * 0.5f : sprite->startgravity;
	const float maxgravity = sprite->isunderwater ? sprite->maxgravity * 0.5f : sprite->maxgravity;
	const float maxjump = sprite->maxjump + sprite->bounce * 12.0f;
	if ( sprite->isjumping )
	{
		sprite->accy = -( sprite->jumpacc + sprite->bounce );
	}
	else
	{
		sprite->accy = startgravity;
	}
	sprite->vy += sprite->accy;
	if ( sprite->vy > maxgravity )
	{
		sprite->vy = maxgravity;
	}
	else if ( sprite->vy < -maxjump )
	{
		sprite->vy = -maxjump;
		sprite->isjumping = 0;
		sprite->accy = 0.0f;
		sprite->bounce = 0.0f;
	}
	sprite->y += sprite->vy;
}

void sprite_jump( sprite_t * sprite )
{
	sprite->isjumping = 1;
	sprite->vy = -sprite->startjump;
	sprite->accy = -sprite->jumpacc;
}

void sprite_jump_when_on_ground( sprite_t * sprite )
{
	if ( sprite->onground )
	{
		sprite_jump( sprite );
	}
}

void sprite_map_interaction( const map_t * map, sprite_t * sprite )
{
	// Handle X collision.
	collision_t left_solid_collision = sprite_test_left_collision( map, sprite, is_tile_solid );
	if ( left_solid_collision.valid )
	{
		sprite->x = ( float )( ( left_solid_collision.x + 1 ) * 16 ) - 1.0f;
		if ( sprite->vx < 0.0f )
		{
			sprite->vx *= -0.25f;
		}
		sprite->collided_left_solid = 1;
	}
	else
	{
		collision_t right_solid_collision = sprite_test_right_collision( map, sprite, is_tile_solid );
		if ( right_solid_collision.valid )
		{
			sprite->x = ( float )( right_solid_collision.x * 16 ) - sprite->w + 1.0f;
			if ( sprite->vx > 0.0f )
			{
				sprite->vx *= -0.25f;
			}
			sprite->collided_right_solid = 1;
		}
	}

	// Handle slope collision.
	//
	// We need to check slope collision for both the bottommost sprite pixel ( so the sprite lands directly on the slope normally )
	// & slightly higher so the sprite moves up slopes when walking up to it.
	const unsigned int onslope = sprite_slope_physics( map, sprite, SLOPEPOINTY( sprite ) ) ||
		sprite_slope_physics( map, sprite, BOUNDBY( sprite ) );

	// Handle bottom collision.
	collision_t bottom_bouncy_collision = sprite_test_bottom_collision( map, sprite, is_tile_bouncy );
	if ( bottom_bouncy_collision.valid )
	{
		sprite->isjumping = 1;
		sprite->bounce = 0.5f;
		sprite->vy = -( sprite->startjump + sprite->bounce );
		sprite->accy = -( sprite->jumpacc + sprite->bounce );
	}
	else if ( ! onslope )
	{
		collision_t bottom_solid_collision = sprite_test_bottom_collision( map, sprite, is_tile_solid );
		if ( bottom_solid_collision.valid )
		{
			sprite->y = ( float )( bottom_solid_collision.y * 16 );
			sprite->vy = 0.0f;
			sprite->accy = 0.0f;
			sprite->onground = 1;
		}
		else if ( sprite->vy > 0.0f && ( int )( sprite->y ) % 16 < 4 )
		{
			collision_t bottom_top_solid_collision = sprite_test_bottom_collision( map, sprite, is_tile_solid_top );
			if ( bottom_top_solid_collision.valid )
			{
				sprite->y = ( float )( bottom_top_solid_collision.y * 16 );
				sprite->vy = 0.0f;
				sprite->accy = 0.0f;
				sprite->onground = 1;
			}
		}
	}

	// Handle top collision.
	const collision_t top_solid_collision = sprite_test_top_collision( map, sprite, is_tile_solid );
	if ( top_solid_collision.valid )
	{
		sprite->y = ( float )( (top_solid_collision.y + 1 ) * 16 ) + sprite->h - 1.0f;
		if ( sprite->vy < 0.0f )
		{
			sprite->vy *= -0.25f;
		}
		sprite->accy = 0.0f;
		sprite->isjumping = 0;
	}
	else
	{
		// Handle sloped ceiling collision.
		const collision_t ceiling_top_collision = sprite_test_top_collision( map, sprite, is_tile_ceiling_slope );
		if ( ceiling_top_collision.valid )
		{
			const unsigned int relativey = ( unsigned int )( SLOPEPOINTX( sprite ) ) - ceiling_top_collision.y * 16;
			const unsigned int relativex = ( unsigned int )( BOUNDTY( sprite ) ) % 16;
			const tile_t tile = ceiling_top_collision.tile;
			const unsigned int slopey = 16 - ( unsigned int )( get_tile_slope_colision( tile, relativex ) );
			if ( relativey <= slopey )
			{
				sprite->y = ( float )( ceiling_top_collision.y * 16 ) + ( float )( slopey ) + sprite->h;
				if ( sprite->vy < 0.0f )
				{
					sprite->vy *= -0.25f;
				}
				sprite->accy = 0.0f;
				sprite->isjumping = 0;
			}
		}
	}

	// Test if underwater.
	sprite->isunderwater = sprite_test_bottom_collision( map, sprite, is_tile_underwater ).valid ||
		sprite_test_left_collision( map, sprite, is_tile_underwater ).valid ||
		sprite_test_right_collision( map, sprite, is_tile_underwater ).valid;
}

void sprite_move_in_direction( sprite_t * sprite )
{
	sprite->accx = sprite->dirx == SPRITE_DIRX_RIGHT ? sprite->startspeed : -sprite->startspeed;
}

void sprite_move_x( sprite_t * sprite )
{
	if ( sprite->isunderwater )
	{
		sprite->accx *= 0.5f;
	}
	const float maxspeed = sprite->isunderwater ? sprite->maxspeed * 0.5f : sprite->maxspeed;
	sprite->vx += sprite->accx;
	if ( sprite->vx > maxspeed )
	{
		sprite->vx = maxspeed;
	}
	else if ( sprite->vx < -maxspeed )
	{
		sprite->vx = -maxspeed;
	}
	if ( sprite->accx == 0.0f )
	{
		sprite->vx /= 1.0f + sprite->friction;
	}
	sprite->x += sprite->vx;
}

unsigned int sprite_slope_physics( const map_t * map, sprite_t * sprite, float ypoint )
{
	// Get tile coordinates for sprite’s position.
	const int tiley = ( int )( ypoint / 16.0f );
	const int tilex = ( int )( SLOPEPOINTX( sprite ) / 16.0f );

	// Avoid out-o’-bounds array access.
	if
	(
		tiley >= map->height ||
		tiley < 0 ||
		tilex >= map->width ||
		tilex < 0
	)
	{
		return 0;
	}

	const tile_t tile = map_get_tile( map, tilex, tiley );

	// Skip non-slope tiles.
	if ( !is_tile_slope( tile ) )
	{
		return 0;
	}

	// Get the slope column under for sprite’s position’s y top.
	const unsigned int relativex = ( unsigned int )( SLOPEPOINTX( sprite ) ) % 16; // sprite’s x position relative to tile.
	const unsigned int slopey = ( unsigned int )( get_tile_slope_colision( tile, relativex ) );

	// Skip empty slope columns.
	if ( slopey >= 16 )
	{
		return 0;
	}

	// sprite’s y position relative to tile.
	const unsigned int relativey = ( unsigned int )( ypoint ) - tiley * 16;

	// Give jump leeway on slopes.
	if ( relativey >= slopey - 2.0f ) 
	{
		sprite->onground = 1;
	}

	// Skip if sprite is ’bove the slope column.
	if ( relativey < slopey )
	{
		return 0;
	}

	// Force sprite onto slope column to prevent clipping into it & stop downward movement.
	sprite->y = ( float )( tiley * 16 ) + ( float )( slopey );
	sprite->vy = 0.0f;
	sprite->accy = 0.0f;

	// If slope is not slideable, we are done now.
	if ( get_tile_slope_steepness( tile ) == TILE_FLAT )
	{
		return 1;
	}

	sprite->collided_bottom_slope = 1;
	sprite->collided_bottom_slope_dir = get_tile_slope_dirx( tile );
	sprite->collided_bottom_slope_steepness = get_tile_slope_steepness( tile );

	// Calculate resistance & fall based on slope steepness ( defaults apply to low slopes ).
	float resistance = 0.1f;
	float fall = 0.0f;
	float fally = 0.0f;
	switch ( get_tile_slope_steepness( tile ) )
	{
		case ( TILE_MEDIUM ):
		{
			fall = 0.1f;
			fally = 0.1f;
			resistance = 0.2f;
		}
		break;
		case ( TILE_HIGH ):
		{
			fall = 1.25f;
			fally = 1.25f;
			resistance = 0.3f;
		}
		break;
	}

	// Slow sprite when swimming.
	if ( sprite->isunderwater )
	{
		resistance *= 2.0f;
		fall *= 0.5f;
		fally *= 0.5f;
	}

	// Apply movement resistance to slow down sprite when moving gainst slopes
	// & make sprite slide down slopes a li’l automatically.
	if ( get_tile_slope_dirx( tile ) == TILE_LEFT )
	{
		if ( sprite->vx > 0.0f )
		{
			sprite->vx /= ( 1.0 + resistance );
		}
		else if ( sprite->vx < 0.0f )
		{
			sprite->vx *= ( 1.0 + resistance );
		}
		sprite->x -= fall;
		sprite->y += fally;
	}
	else
	{
		if ( sprite->vx > 0.0f )
		{
			sprite->vx *= ( 1.0 + resistance );
		}
		else if ( sprite->vx < 0.0f )
		{
			sprite->vx /= ( 1.0 + resistance );
		}
		sprite->x += fall;
		sprite->y += fally;
	}

	return 1;
}

collision_t sprite_test_bottom_collision( const map_t * map, sprite_t * sprite, unsigned int ( * test )( tile_t ) )
{
	return sprite_test_vertical_collision( map, sprite, test, BOUNDBY( sprite ) );
}

collision_t sprite_test_horizontal_collision( const map_t * map, sprite_t * sprite, unsigned int ( * test )( tile_t ), int x )
{
	collision_t collision = { 0 };

	// Avoid out-o’-bounds array access.
	if ( x < 0 || x >= map->width * 16 )
	{
		return collision;
	}

	int y = BOUNDLRY( sprite );
	int endy = ( int )( BOUNDLRY( sprite ) + BOUNDLRH( sprite ) );

	// Avoid out-o’-bounds array access.
	if ( endy < 0 )
	{
		return collision;
	}
	else if ( endy >= map->height * 16 )
	{
		endy = map->height * 16 - 1;
	}

	unsigned int tilex = 0;
	unsigned int tiley = 0;
	tile_t tile = create_empty_tile();

	while ( y < endy )
	{
		// Avoid out-o’-bounds array access.
		if ( y < 0 )
		{
			y += 16;
			continue;
		}

		// Since we just tested that x isn’t negative, we can safely cast to unsigned int here.
		tilex = ( unsigned int )( x / 16.0f );
		tiley = ( unsigned int )( y / 16.0f );

		// Grab corresponding tile & test for collision.
		// If colliding, we can just return now.
		tile = map_get_tile( map, tilex, tiley );
		if ( test( tile ) )
		{
			collision.tile = tile;
			collision.valid = 1;
			collision.x = tilex;
			collision.y = tiley;
			return collision;
		}
		y += 16;
	}

	// To ensure we get endx, we need to test 1 mo’ time on endx.
	// Note that in some cases this may end up making a redundant extra failed check
	// ( if the last check in the loop ’bove hit the same tile as endx )
	// but the extra check required to avoid that would probably be e’en slower & less consistent.
	tilex = ( unsigned int )( x / 16.0f );
	tiley = ( unsigned int )( endy / 16.0f );
	tile = map_get_tile( map, tilex, tiley );
	if ( test( tile ) )
	{
		collision.tile = tile;
		collision.valid = 1;
		collision.x = tilex;
		collision.y = tiley;
		return collision;
	}

	return collision;
}

collision_t sprite_test_left_collision( const map_t * map, sprite_t * sprite, unsigned int ( * test )( tile_t ) )
{
	return sprite_test_horizontal_collision( map, sprite, test, BOUNDLX( sprite ) );
}

collision_t sprite_test_right_collision( const map_t * map, sprite_t * sprite, unsigned int ( * test )( tile_t ) )
{
	return sprite_test_horizontal_collision( map, sprite, test, BOUNDRX( sprite ) );
}

collision_t sprite_test_top_collision( const map_t * map, sprite_t * sprite, unsigned int ( * test )( tile_t ) )
{
	return sprite_test_vertical_collision( map, sprite, test, BOUNDTY( sprite ) );
}

collision_t sprite_test_vertical_collision( const map_t * map, sprite_t * sprite, unsigned int ( * test )( tile_t ), int y )
{
	collision_t collision = { 0 };

	// Avoid out-o’-bounds array access.
	if ( y < 0 || y >= map->height * 16 )
	{
		return collision;
	}

	int x = BOUNDTBX( sprite );
	int endx = ( int )( BOUNDTBX( sprite ) + BOUNDTBW( sprite ) );

	// Avoid out-o’-bounds array access.
	if ( endx < 0 )
	{
		return collision;
	}
	else if ( endx >= map->width * 16 )
	{
		endx = map->width * 16 - 1;
	}

	unsigned int tilex = 0;
	unsigned int tiley = 0;
	tile_t tile = create_empty_tile();

	// Generate hitpoints 16 pixels apart from x to endx & test each corresponding tile for collision.
	while ( x < endx )
	{
		// Avoid out-o’-bounds array access.
		if ( x < 0 )
		{
			x += 16;
			continue;
		}

		// Since we just tested that x isn’t negative, we can safely cast to unsigned int here.
		tilex = ( unsigned int )( x / 16.0f );
		tiley = ( unsigned int )( y / 16.0f );

		// Grab corresponding tile & test for collision.
		// If colliding, we can just return now.
		tile = map_get_tile( map, tilex, tiley );
		if ( test( tile ) )
		{
			collision.tile = tile;
			collision.valid = 1;
			collision.x = tilex;
			collision.y = tiley;
			return collision;
		}

		// Go to next hitpoint 16 pixels onward.
		x += 16;
	}

	// To ensure we get endx, we need to test 1 mo’ time on endx.
	// Note that in some cases this may end up making a redundant extra failed check
	// ( if the last check in the loop ’bove hit the same tile as endx )
	// but the extra check required to avoid that would probably be e’en slower & less consistent.
	tilex = ( unsigned int )( endx / 16.0f );
	tiley = ( unsigned int )( y / 16.0f );
	tile = map_get_tile( map, tilex, tiley );
	if ( test( tile ) )
	{
		collision.tile = tile;
		collision.valid = 1;
		collision.x = tilex;
		collision.y = tiley;
		return collision;
	}

	return collision;
}

void sprite_turn_on_collision( sprite_t * sprite )
{
	if
	(
		sprite->collided_left_solid ||
		sprite->collided_right_solid ||
		sprite->collided_left_slope ||
		sprite->collided_right_slope
	)
	{
		sprite->dirx = !sprite->dirx;
	}
}
