#ifndef ENGINE_H
#define ENGINE_H

#include <inttypes.h>
#include <stddef.h>

#define GFX_LAYER_TYPE_EMPTY 0
#define GFX_LAYER_TYPE_RECT 1
#define GFX_LAYER_TYPE_SPRITE 2
#define GFX_LAYER_TYPE_TILE 3
#define GFX_LAYER_TYPE_IMG 4
#define GFX_LAYER_TYPE_BLOCK 5
#define GFX_LAYER_TYPE_TILEMAP16 6

#define GFX_TILE_SRCX       0
#define GFX_TILE_SRCY       1
#define GFX_TILE_ANIM_COUNT 2
#define GFX_TILE_ANIM_SPEED 3

struct camera_t;

typedef struct pair_t
{
	float x, y;
}
pair_t;

typedef struct rect_t
{
	float x, y, w, h;
}
rect_t;

typedef struct color_t
{
	float r, g, b, a;
}
color_t;

typedef uint_fast16_t rect_gfx_id_t;
typedef uint_fast16_t sprite_id_t;
typedef uint_fast16_t tile_id_t;
typedef uint_fast16_t block_id_t;

typedef struct tile_gfx_args_t
{
	float x;
	float y;
	float srcx;
	float srcy;
	float animation;
	float animation_speed;
	float priority;
}
tile_gfx_args_t;

float get_tileset_sprite_x( float x );
float get_tileset_sprite_y( float y );
float get_tileset_charset_x( float x );
float get_tileset_charset_y( float y );
float get_tileset_block_x( float x );
float get_tileset_block_y( float y );
float get_tileset_universal_x( float x );
float get_tileset_universal_y( float y );
block_id_t engine_add_block( unsigned int layer, tile_gfx_args_t args );
void engine_init_layer( unsigned int layer_group, unsigned int layer, unsigned int type );
rect_gfx_id_t engine_add_rect( unsigned int layer, rect_t rect, unsigned int color, float alpha );
sprite_id_t engine_add_sprite( unsigned int layer, rect_t pos, rect_t texcoords );
tile_id_t engine_add_tile( unsigned int layer_group, unsigned int layer_id, tile_gfx_args_t args );
void engine_change_img_layer_texture
(
	unsigned int layer_group,
	unsigned int layer_id,
	const unsigned char * pixels,
	size_t width,
	size_t height,
	size_t map_width,
	size_t map_height,
	float scroll_x,
	float scroll_y,
	unsigned int repeat_x,
	unsigned int repeat_y,
	float offset_x,
	float offset_y,
	float alpha,
	unsigned int blend_mode
);
void engine_change_texture( const unsigned char * pixels );
void engine_clear_gfx();
void engine_close();
float engine_get_ticks();
int engine_init( const char * title );
void engine_lv_inventory_update( uint_fast32_t pts );
int engine_loop();
void engine_render( const struct camera_t * camera );
void engine_set_bg_color( float r, float g, float b, float a );
void engine_set_bg_color_gradient( unsigned int direction, color_t start, color_t end );
void engine_set_block_y( unsigned int layer, tile_id_t id, float y );
void engine_set_blur_zoom( float zoom );
void engine_set_rect_h( unsigned int layer_group, unsigned int layer, rect_gfx_id_t rect_id, float h );
void engine_set_rect_x( unsigned int layer_group, unsigned int layer, rect_gfx_id_t rect_id, float x );
void engine_set_rect_y( unsigned int layer_group, unsigned int layer, rect_gfx_id_t rect_id, float y );
void engine_set_palette_index( unsigned int index );
void engine_set_palettes( unsigned char * colors, size_t palette_count );
void engine_set_sprite_flip_x( unsigned int layer, sprite_id_t sprite_id, unsigned int flip_x );
void engine_set_sprite_src_h( unsigned int layer, sprite_id_t sprite_id, float h );
void engine_set_sprite_src_x( unsigned int layer, sprite_id_t sprite_id, float x );
void engine_set_sprite_h( unsigned int layer, sprite_id_t sprite_id, float h );
void engine_set_sprite_x( unsigned int layer, sprite_id_t sprite_id, float x );
void engine_set_sprite_y( unsigned int layer, sprite_id_t sprite_id, float y );
void engine_set_tile_y( unsigned int layer_group, unsigned int layer_id, tile_id_t id, float y );
void engine_set_tilemap16( unsigned int layer_group, unsigned int layer_id, const char * tilemap, uint_fast16_t width, uint_fast16_t height );
void engine_sleep( uint16_t ms );
void engine_update_img_layer_offset( unsigned int layer_group, unsigned int layer, float x, float y );
unsigned int input_pressed_down();
unsigned int input_pressed_jump();
unsigned int input_pressed_left();
unsigned int input_pressed_right();
unsigned int input_pressed_run();
unsigned int input_pressed_up();

#endif // ENGINE_H