#include "camera.h"
#include "config.h"
#include "dir.h"
#include "engine.h"
#include <GL/glew.h>
#include "layer.h"
#include "mat3.h"
#include <SDL.h>
#include <SDL_opengl.h>
#include <stdio.h>
#include "util.h"

#define gen_blend_fshader( blend_func ) \
	"#version 330\n" \
	"\n" \
	"in vec2 o_texcoord;\n" \
	"\n" \
	"uniform sampler2D u_texture1;\n" \
	"uniform sampler2D u_texture2;\n" \
		blend_func \
	"void main()\n" \
	"{\n" \
	"	vec4 c1 = texture( u_texture1, o_texcoord );\n" \
	"	vec4 c2 = texture( u_texture2, o_texcoord );\n" \
	"	vec3 c13 = c1.rgb;\n" \
	"	vec3 c23 = c2.rgb;\n" \
	"\n" \
	"	float c1a = ( 1.0 - c2.a );\n" \
	"	vec3 c1a3 = vec3( c1a, c1a, c1a );\n" \
	"	float c2a = c2.a;\n" \
	"	vec3 c2a3 = vec3( c2a, c2a, c2a );\n" \
	"\n" \
	"	vec3 blendout = blend( c1, c2 );\n" \
	"\n" \
	"	vec3 result = blendout * c2a3 + c13 * c1a3;\n" \
	"	gl_FragColor = vec4( result, 1.0 );\n" \
	"}\n"

#define MAX_RECTS 10000
#define MAX_SPRITES 1000
#define MAX_TILES 10000
#define MAX_BLOCKS 10000
#define MAX_GFX_LAYER 4
#define MAX_BLOCK_LAYERS 2
#define MAX_SPRITE_LAYERS 2
#define INVENTORY_TILE_COUNT ( 62 * 4 + 10 )
#define INVENTORY_SIZE sizeof( tile_graphic_t ) * INVENTORY_TILE_COUNT
#define TILE_WIDTH 8.0f / WINDOW_WIDTH_PIXELS_F
#define TILE_HEIGHT 8.0f / WINDOW_HEIGHT_PIXELS_F
#define BLOCK_WIDTH 16.0f / WINDOW_WIDTH_PIXELS_F
#define BLOCK_HEIGHT 16.0f / WINDOW_HEIGHT_PIXELS_F
#define INVENTORY_X 8.0f
#define INVENTORY_Y 248.0f
#define INVENTORY_RIGHT ( WINDOW_WIDTH_PIXELS_F - 8.0f )
#define INVENTORY_BOTTOM ( WINDOW_HEIGHT_PIXELS_F - 8.0f )
#define INVENTORY_PT_COUNT_START ( INVENTORY_X + 56.0f )

#define MAX_GFX_LAYERS 16

#define BLEND_MODE_NORMAL 0
#define BLEND_MODE_LIGHTEN 1
#define BLEND_MODE_SCREEN 2
#define BLEND_MODE_DODGE 3
#define BLEND_MODE_ADDITION 4
#define BLEND_MODE_DARKEN 5
#define BLEND_MODE_MULTIPLY 6
#define BLEND_MODE_BURN 7
#define BLEND_MODE_LINEAR_BURN 8
#define BLEND_MODE_OVERLAY 9
#define BLEND_MODE_SOFT_LIGHT 10
#define BLEND_MODE_HARD_LIGHT 11
#define BLEND_MODE_VIVID_LIGHT 12
#define BLEND_MODE_PIN_LIGHT 13
#define BLEND_MODE_LINEAR_LIGHT 14
#define BLEND_MODE_HARD_MIX 15
#define BLEND_MODE_DIFFERENCE 16
#define BLEND_MODE_EXCLUDE 17
#define BLEND_MODE_SUBTRACT 18
#define BLEND_MODE_GRAIN_EXTRACT 19
#define BLEND_MODE_GRAIN_MERGE 20
#define BLEND_MODE_DIVIDE 21

#define BLEND_MODE_COUNT 22

#define TEXTURE_MAIN 0
#define TEXTURE_PALETTE 1
#define TEXTURE_FB_1 2
#define TEXTURE_FB_2 3
#define TEXTURE_FB_3 4
#define TEXTURE_BG_1 5
#define TEXTURE_BG_2 6
#define TEXTURE_BG_3 7
#define TEXTURE_BG_4 8
#define TEXTURE_FG_1 9
#define TEXTURE_FG_2 10
#define TEXTURE_FG_3 11
#define TEXTURE_FG_4 12

#define TEXTURE_COUNT 13

typedef struct rect_data_t
{
	rect_t abspos;
}
rect_data_t;

typedef struct sprite_data_t
{
	rect_t pos;
	rect_t texcoords;
}
sprite_data_t;

typedef struct tile_data_t
{
	pair_t pos;
	pair_t texpos;
}
tile_data_t;

typedef struct sprite_graphic_t
{
	rect_t rect;
	rect_t texcoords;
	pair_t flip;
}
sprite_graphic_t;

typedef struct rect_graphic_t
{
	rect_t rect;
	float color_index;
	float alpha;
}
rect_graphic_t;

typedef struct tile_graphic_t
{
	pair_t pos;
	pair_t texpos;
	float animation;
	float animation_speed;
	float priority;
}
tile_graphic_t;

typedef struct img_graphic_t
{
	float scroll_x;
	float scroll_y;
	float texture_width;
	float texture_height;
	float scale_x;
	float scale_y;
	float offset_x;
	float offset_y;
	float alpha;
	float texmodel[ 9 ];
	unsigned int texture_id;
	unsigned int repeat_x;
	unsigned int repeat_y;
	unsigned int blend_mode;
}
img_graphic_t;

typedef struct block_layer_t
{
	uint_fast16_t count;
	tile_graphic_t block[ MAX_BLOCKS ];
}
block_layer_t;

typedef struct sprite_layer_t
{
	uint_fast16_t count;
	sprite_graphic_t sprite[ MAX_SPRITES ];
	sprite_data_t data[ MAX_SPRITES ];
}
sprite_layer_t;

typedef struct tilemap16_layer_t
{
	unsigned int texture_id;
	mat3 model;
	float wpixels;
	float hpixels;
	float wscale;
	float hscale;
}
tilemap16_layer_t;

typedef struct gfx_layer_t
{
	unsigned int type;
	union
	{
		struct
		{
			uint_fast16_t count;
			rect_graphic_t rect[ MAX_RECTS ];
			rect_data_t data[ MAX_RECTS ];
		}
		rect;
		struct
		{
			uint_fast16_t count;
			tile_graphic_t tile[ MAX_TILES ];
		}
		tile;
		block_layer_t block;
		sprite_layer_t sprite;
		img_graphic_t img;
		tilemap16_layer_t tilemap16;
	}
	data;
}
gfx_layer_t;

typedef struct blend_program_t
{
    GLuint program;
    GLuint vao;
    GLint texture1_location;
    GLint texture2_location;
}
blend_program_t;

static int compare_blocks( const void * a, const void * b );
static float convert_graphic_h( float h );
static float convert_graphic_x( float w, float x );
static float convert_graphic_y( float h, float y );
static GLuint create_shader_program( const char * vertex_shader_src, const char * fragment_shader_src );
static GLuint get_img_texture_from_id( unsigned int texture_id );
static unsigned int get_bg_texture_num_from_id( unsigned int texture_id );
static float get_block_x( float x );
static float get_block_y( float y );
static float get_block_srcx( float srcx );
static float get_block_srcy( float srcy );
static float get_tile_x( float x );
static float get_tile_y( float y );
static float get_tile_srcx( float srcx );
static float get_tile_srcy( float srcy );
static void init_bg_color_renderer();
static void init_img_layer_renderer();
static void init_blending_programs();
static void init_block_renderer();
static void init_blur();
static void init_framebuffers();
static void init_inventory();
static void init_rect_renderer();
static void init_sprite_renderer();
static void init_tile_renderer();
static void init_tilemap16_renderer();
static void render_bg_color();
static void render_img_layer( const img_graphic_t * bg, const camera_t * camera );
static void render_blocks( const tile_graphic_t * tiles, uint_fast16_t tiles_count, const camera_t * camera );
static void render_inventory();
static void render_rects( const rect_graphic_t * rects, uint_fast16_t rects_count, const camera_t * camera );
static void render_sprites( const sprite_graphic_t * sprites, uint_fast16_t sprites_count, const camera_t * camera );
static void render_tiles( const tile_graphic_t * tiles, uint_fast16_t tiles_count, const camera_t * camera );
static void render_tilemap16( const tilemap16_layer_t * tilemap, const camera_t * camera );
static void update_screen();
static void update_viewport();

static unsigned int magnification = 4;
static unsigned int screen_width;
static unsigned int screen_height;
static rect_gfx_id_t rects_count = 0;
static SDL_Window * window;
static SDL_GLContext context;
static GLuint textures[ TEXTURE_COUNT ];
static GLuint fbo[ 3 ];
static GLuint rbo[ 3 ];
static GLuint fbprogram;
static GLuint fbvao;
static GLuint fb_texture_location;
static GLuint bg_color_program;
static GLuint bg_color_vao;
static GLuint bg_color_vbo;
static GLuint rect_program;
static GLuint rect_vao;
static GLuint rect_instances_vbo;
static GLuint rect_camera_location;
static GLuint rect_palette_index_location;
static GLuint rect_palette_texture_location;
static float palette_index = 0.0f;
static GLuint sprite_program;
static GLuint sprite_vao;
static GLuint sprite_instances_vbo;
static GLuint sprite_palette_index_location;
static GLuint sprite_camera_location;
static GLuint tile_program;
static GLuint tile_vao;
static GLuint tile_instances_vbo;
static GLuint tile_palette_index_location;
static GLuint tile_camera_location;
static GLuint tile_animation_location;
static GLuint tilemap16_program;
static GLuint tilemap16_vao;
static GLuint tilemap16_u_tilemap_index_location;
static GLuint tilemap16_u_camera_location;
static GLuint tilemap16_u_model_location;
static GLuint tilemap16_u_animation_location;
static GLuint tilemap16_u_size_location;
static GLuint block_program;
static GLuint block_vao;
static GLuint block_instances_vbo;
static GLuint block_palette_index_location;
static GLuint block_camera_location;
static GLuint block_animation_location;
static GLuint img_layer_program;
static GLuint img_layer_vao;
static GLuint img_layer_palette_index_location;
static GLuint img_layer_camera_location;
static GLuint img_layer_model_location;
static GLuint img_layer_texmodel_location;
static GLuint img_layer_u_texture_location;
static GLuint img_layer_alpha_location;
static GLuint blur_program;
static GLuint blurvao;
static GLuint blur_texture_location;
static GLuint blur_zoom_location;
static blend_program_t blend_programs[ BLEND_MODE_COUNT ];
static unsigned int current_fbo = 0;
static tile_graphic_t inventory_tiles[ INVENTORY_TILE_COUNT ];
static float palette_count = 0.0f;
static float tile_animation = 0.0f;
static size_t inventory_ptx_index;
static gfx_layer_t bg_layers[ MAX_GFX_LAYER ];
static gfx_layer_t fg_layers[ MAX_GFX_LAYER ];
static block_layer_t block_layers[ MAX_BLOCK_LAYERS ];
static sprite_layer_t sprite_layers[ MAX_SPRITE_LAYERS ];
static unsigned int last_bg_texture = 0;
static struct
{
	unsigned int up : 1;
	unsigned int down : 1;
	unsigned int left : 1;
	unsigned int right : 1;
	unsigned int jump : 1;
	unsigned int run : 1;
} pressed;

static GLuint get_fbo_texture( unsigned int fbo_index )
{
	return current_fbo == 0 ? GL_TEXTURE2 : GL_TEXTURE3;
};

static unsigned int get_fbo_texture_num( unsigned int fbo_index )
{
	return current_fbo == 0 ? 2 : 3;
};

float get_tileset_sprite_x( float x )
{
	return x + 1024.0f;
};

float get_tileset_sprite_y( float y )
{
	return y;
};

float get_tileset_charset_x( float x )
{
	return x + 192.0f;
};

float get_tileset_charset_y( float y )
{
	return y;
};

float get_tileset_block_x( float x )
{
	return x * 16.0f;
};

float get_tileset_block_y( float y )
{
	return y * 16.0f;
};

float get_tileset_universal_x( float x )
{
	return x * 8.0f;
};

float get_tileset_universal_y( float y )
{
	return y * 8.0f;
};

block_id_t engine_add_block( unsigned int layer, tile_gfx_args_t args )
{
	if ( layer >= MAX_BLOCK_LAYERS )
	{
		fprintf( stderr, "Invalid layer index for adding tile: %u\n", layer );
		return 1;
	}

	const unsigned int count = block_layers[ layer ].count;
	if ( count >= MAX_BLOCKS )
	{
		fprintf( stderr, "Maximum number of tiles reached.\n" );
		return 1;
	}

	block_layers[ layer ].block[ count ].pos.x = args.x;
	block_layers[ layer ].block[ count ].pos.y = args.y;
	block_layers[ layer ].block[ count ].pos.x = get_block_x( args.x );
	block_layers[ layer ].block[ count ].pos.y = get_block_y( args.y );
	block_layers[ layer ].block[ count ].texpos.x = get_block_srcx( args.srcx );
	block_layers[ layer ].block[ count ].texpos.y = get_block_srcy( args.srcy );
	block_layers[ layer ].block[ count ].animation = args.animation;
	block_layers[ layer ].block[ count ].animation_speed = args.animation_speed == 0.0f ? 8.0f : args.animation_speed;
	block_layers[ layer ].block[ count ].priority = args.priority;
	
	return block_layers[ layer ].count++;
}

void engine_init_layer( unsigned int layer_group, unsigned int layer, unsigned int type )
{
	if ( layer >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Maximum number of layers reached.\n" );
		return;
	}

	gfx_layer_t * gfx_layer = layer_group == LAYER_GROUP_BG ? &bg_layers[ layer ] : &fg_layers[ layer ];
	gfx_layer->type = type;

	// Init layer.
	switch ( type )
	{
		case GFX_LAYER_TYPE_IMG:
		case GFX_LAYER_TYPE_TILEMAP16:
		{
			// Init texture ID to unique value to prevent interfering with other BGs.
			gfx_layer->data.img.texture_id = last_bg_texture++;
		}
		break;
	}
}

rect_gfx_id_t engine_add_rect( unsigned int layer, rect_t rect, unsigned int color, float alpha )
{
	if ( layer >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for adding rect: %u\n", layer );
		return 1;
	}

	if ( fg_layers[ layer ].type != GFX_LAYER_TYPE_RECT )
	{
		fprintf( stderr, "Invalid layer type for adding rect: %u\n", fg_layers[ layer ].type );
		return 1;
	}

	const unsigned int count = fg_layers[ layer ].data.rect.count;
	if ( count >= MAX_RECTS )
	{
		fprintf( stderr, "Maximum number of rects reached.\n" );
		return 1;
	}

	fg_layers[ layer ].data.rect.data[ count ].abspos = rect;
	rect.w /= WINDOW_WIDTH_PIXELS_F;
	rect.h /= WINDOW_HEIGHT_PIXELS_F;
	rect.x = convert_graphic_x( rect.w, rect.x );
	rect.y = convert_graphic_y( rect.h, rect.y );
	fg_layers[ layer ].data.rect.rect[ count ].rect = rect;
	fg_layers[ layer ].data.rect.rect[ count ].color_index = ( float )( color ) / 8.0f;
	fg_layers[ layer ].data.rect.rect[ count ].alpha = alpha;
	return fg_layers[ layer ].data.rect.count++;
}

sprite_id_t engine_add_sprite( unsigned int layer, rect_t pos, rect_t texcoords )
{
	if ( layer >= MAX_SPRITE_LAYERS )
	{
		fprintf( stderr, "Invalid layer index for adding sprite: %u\n", layer );
		return 1;
	}

	const unsigned int count = sprite_layers[ layer ].count;
	if ( count >= MAX_SPRITES )
	{
		fprintf( stderr, "Maximum number of sprites reached.\n" );
		return 1;
	}

	sprite_data_t * sprite_data = &sprite_layers[ layer ].data[ count ];
	sprite_graphic_t * sprite_graphic = &sprite_layers[ layer ].sprite[ count ];
	sprite_data->pos = pos;
	sprite_data->texcoords = texcoords;
	pos.w /= WINDOW_WIDTH_PIXELS_F;
	pos.h /= WINDOW_HEIGHT_PIXELS_F;
	pos.x = convert_graphic_x( pos.w, pos.x );
	pos.y = convert_graphic_y( pos.h, pos.y );
	sprite_graphic->rect = pos;
	texcoords.w /= 2048.0f;
	texcoords.h /= 2048.0f;
	texcoords.x /= 2048.0f;
	texcoords.y /= 2048.0f;
	sprite_graphic->texcoords = texcoords;
	sprite_graphic->flip = ( pair_t ){ 1.0f, 1.0f };

	return sprite_layers[ layer ].count++;
}

tile_id_t engine_add_tile( unsigned int layer_group, unsigned int layer_id, tile_gfx_args_t args )
{
	if ( layer_id >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for adding tile: %u\n", layer_id );
		return 0;
	}

	gfx_layer_t * list = layer_group == LAYER_GROUP_FG ? fg_layers : bg_layers;
	gfx_layer_t * layer = &list[ layer_id ];

	if ( layer->type != GFX_LAYER_TYPE_TILE )
	{
		fprintf( stderr, "Invalid layer type for adding tile: %u\n", layer->type );
		return 0;
	}
	const unsigned int count = layer->data.tile.count;
	if ( count >= MAX_TILES )
	{
		fprintf( stderr, "Maximum number of tiles reached.\n" );
		return 1;
	}
	layer->data.tile.tile[ count ].pos.x = get_tile_x( args.x );
	layer->data.tile.tile[ count ].pos.y = get_tile_y( args.y );
	layer->data.tile.tile[ count ].texpos.x = get_tile_srcx( args.srcx );
	layer->data.tile.tile[ count ].texpos.y = get_tile_srcy( args.srcy );
	layer->data.tile.tile[ count ].animation = args.animation;
	layer->data.tile.tile[ count ].animation_speed = args.animation_speed == 0.0f ? 8.0f : args.animation_speed;
	return layer->data.tile.count++;
}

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
)
{
	if ( layer_id >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for changing image texture: %u\n", layer_id );
		return;
	}

	gfx_layer_t * list = layer_group == LAYER_GROUP_FG ? fg_layers : bg_layers;
	gfx_layer_t * layer = &list[ layer_id ];

	if ( layer->type != GFX_LAYER_TYPE_IMG )
	{
		fprintf( stderr, "Invalid layer type for changing image texture: %u\n", layer->type );
		return;
	}

	glActiveTexture( get_img_texture_from_id( layer->data.img.texture_id ) );
	const unsigned int texture_id = TEXTURE_BG_1 + layer->data.img.texture_id;

	if ( texture_id >= TEXTURE_COUNT )
	{
		fprintf( stderr, "Invalid texture ID beyond limit: %u\n", texture_id );
		return;
	}

	glBindTexture( GL_TEXTURE_2D, textures[ texture_id ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RED, width, height, 0, GL_RED, GL_UNSIGNED_BYTE, pixels );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );

	glUseProgram( img_layer_program );

	layer->data.img.offset_x = offset_x;
	layer->data.img.offset_y = offset_y;
	layer->data.img.scroll_x = scroll_x;
	layer->data.img.scroll_y = scroll_y;
	layer->data.img.texture_width = ( float )( width );
	layer->data.img.texture_height = ( float )( height );
	layer->data.img.repeat_x = repeat_x;
	layer->data.img.repeat_y = repeat_y;
	layer->data.img.alpha = alpha;

	if ( blend_mode >= BLEND_MODE_COUNT )
	{
		fprintf( stderr, "Invalid blend mode: %u\n", blend_mode );
		return;
	}

	layer->data.img.blend_mode = blend_mode;

	float texscalex = 0.0f;
	float scale_x = 0.0f;
	if ( repeat_x )
	{
		const float map_width_pixels = ( float )( map_width * 16 );
		const float xmulti = MAX( map_width_pixels, WINDOW_WIDTH_PIXELS_F );
		const float xmulti2 = xmulti / WINDOW_WIDTH_PIXELS_F;
		const float xmulti3 = 1.0f + xmulti2 * layer->data.img.scroll_x;
		scale_x = xmulti3 * 2.0f;
		texscalex = WINDOW_WIDTH_PIXELS_F / layer->data.img.texture_width * scale_x;
	}
	else
	{
		scale_x = layer->data.img.texture_width / WINDOW_WIDTH_PIXELS_F;
		texscalex = 1.0f;
	}

	float texscaley = 0.0f;
	float scale_y = 0.0f;
	if ( repeat_y )
	{
		const float map_height_pixels = ( float )( map_height * 16 );
		const float ymulti = MAX( map_height_pixels, WINDOW_HEIGHT_PIXELS_F );
		const float ymulti2 = ymulti / WINDOW_HEIGHT_PIXELS_F;
		const float ymulti3 = 1.0f + ymulti2 * layer->data.img.scroll_y;
		scale_y = ymulti3 * 2.0f;
		texscaley = WINDOW_HEIGHT_PIXELS_F / layer->data.img.texture_height * scale_y;
	}
	else
	{
		scale_y = layer->data.img.texture_height / WINDOW_HEIGHT_PIXELS_F;
		texscaley = 1.0f;
	}

	layer->data.img.scale_x = scale_x;
	layer->data.img.scale_y = scale_y;
	layer->data.img.texmodel[ 0 ] = texscalex;
	layer->data.img.texmodel[ 1 ] = 0.0f;
	layer->data.img.texmodel[ 2 ] = 0.0f;
	layer->data.img.texmodel[ 3 ] = 0.0f;
	layer->data.img.texmodel[ 4 ] = texscaley;
	layer->data.img.texmodel[ 5 ] = 0.0f;
	layer->data.img.texmodel[ 6 ] = 0.0f;
	layer->data.img.texmodel[ 7 ] = 0.0f;
	layer->data.img.texmodel[ 8 ] = 1.0f;
}

void engine_change_texture( const unsigned char * pixels )
{
	glActiveTexture( GL_TEXTURE0 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_MAIN ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RED, 2048, 2048, 0, GL_RED, GL_UNSIGNED_BYTE, pixels );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
}

void engine_clear_gfx()
{
	memset( bg_layers, 0, sizeof( bg_layers ) );
	memset( fg_layers, 0, sizeof( fg_layers ) );
	memset( block_layers, 0, sizeof( block_layers ) );
	memset( sprite_layers, 0, sizeof( sprite_layers ) );
	last_bg_texture = 0;
}

void engine_close()
{
	glDeleteTextures( TEXTURE_COUNT, textures );
	SDL_GL_DeleteContext( context );
	SDL_DestroyWindow( window );
	SDL_Quit();
}

float engine_get_ticks()
{
	return ( float )( SDL_GetTicks() );
}

int engine_init( const char * title )
{
	if ( SDL_Init( SDL_INIT_VIDEO ) < 0 ) {
		fprintf( stderr, "Could not initialize SDL: %s\n", SDL_GetError() );
		return 1;
	}
	window = SDL_CreateWindow( title, 100, 100, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE );
	if ( ! window )
	{
		fprintf( stderr, "Could not create window: %s\n", SDL_GetError() );
		SDL_Quit();
		return 1;
	}
	context = SDL_GL_CreateContext( window );
	glewInit();

	// Set up viewport.
	screen_width = WINDOW_WIDTH_PIXELS * magnification;
	screen_height = WINDOW_HEIGHT_PIXELS * magnification;
	update_viewport();

	// Enable blending.
	glEnable( GL_BLEND );
	glBlendFunc( GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA );

	// Init textures.
	glGenTextures( TEXTURE_COUNT, textures );

	// Init rendering programs.
	init_bg_color_renderer();
	init_rect_renderer();
	init_img_layer_renderer();
	init_sprite_renderer();
	init_tile_renderer();
	init_block_renderer();
	init_tilemap16_renderer();
	init_framebuffers();
	init_inventory();
	init_blending_programs();
	init_blur();

	// Don't draw back faces.
	glCullFace( GL_BACK );

	// Make sure vsync is off.
	SDL_GL_SetSwapInterval( 0 );
	return 0;
}

void engine_lv_inventory_update( uint_fast32_t pts )
{
	// Split ₧ into list o’ digits.
	const uint_fast8_t ones = pts % 10;
	const uint_fast8_t tens = ( pts / 10 ) % 10;
	const uint_fast8_t hundreds = ( pts / 100 ) % 10;
	const uint_fast8_t thousands = ( pts / 1000 ) % 10;
	const uint_fast8_t ten_thousands = ( pts / 10000 ) % 10;
	const float values[ 5 ] =
	{
		ten_thousands,
		thousands,
		hundreds,
		tens,
		ones
	};

	// Update ₧ digit tiles.
	for ( size_t i = 0; i < 5; i++ )
	{
		const size_t n = inventory_ptx_index + i;
		const size_t x = INVENTORY_PT_COUNT_START + ( i * 8.0f );

		inventory_tiles[ n ].pos.x = get_tile_x( x );
		inventory_tiles[ n ].pos.y = get_tile_y( INVENTORY_Y + 8.0f );
		inventory_tiles[ n ].texpos.x = get_tile_srcx( get_tileset_charset_x( values[ i ] ) );
		inventory_tiles[ n ].texpos.y = get_tile_srcy( get_tileset_charset_y( 0.0f ) );
	}
}

int engine_loop()
{
	SDL_Event event;
	while ( SDL_PollEvent( &event ) )
	{
		switch ( event.type )
		{
			case ( SDL_QUIT ):
				return 0;
			break;
			case SDL_WINDOWEVENT:
				// On window resize.
				if ( event.window.event == SDL_WINDOWEVENT_RESIZED )
				{
					screen_width = event.window.data1;
					screen_height = event.window.data2;
					update_screen();
				}
			break;
			case SDL_KEYDOWN:
				switch ( event.key.keysym.sym )
				{
					case SDLK_LEFT:
						pressed.left = 1;
					break;
					case SDLK_RIGHT:
						pressed.right = 1;
					break;
					case SDLK_UP:
						pressed.up = 1;
					break;
					case SDLK_DOWN:
						pressed.down = 1;
					break;
					case SDLK_z:
						pressed.jump = 1;
					break;
					case SDLK_x:
						pressed.run = 1;
					break;
					case SDLK_ESCAPE:
						return 0;
					break;
				}
			break;
			case SDL_KEYUP:
				switch ( event.key.keysym.sym )
				{
					case SDLK_LEFT:
						pressed.left = 0;
					break;
					case SDLK_RIGHT:
						pressed.right = 0;
					break;
					case SDLK_UP:
						pressed.up = 0;
					break;
					case SDLK_DOWN:
						pressed.down = 0;
					break;
					case SDLK_z:
						pressed.jump = 0;
					break;
					case SDLK_x:
						pressed.run = 0;
					break;
				}
			break;
		}
	}
	return 1;
}

void engine_render( const struct camera_t * camera )
{
	// Clear the screen.
	glClearColor( 0.0f, 0.0f, 0.0f, 1.0f );
	glClear( GL_COLOR_BUFFER_BIT );

	// Start rendering to framebuffer.
	current_fbo = 0;
	glBindFramebuffer( GL_FRAMEBUFFER, fbo[ current_fbo ] );
	glViewport( 0, 0, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );

	// Clear the screen.
	glClearColor( 1.0f, 1.0f, 1.0f, 1.0f );
	glClear( GL_COLOR_BUFFER_BIT );

	// Render elements to framebuffer.
	render_bg_color();

	// Render BG layers.
	for ( size_t i = 0; i < MAX_GFX_LAYER; ++i )
	{
		switch ( bg_layers[ i ].type )
		{
			case GFX_LAYER_TYPE_RECT:
				render_rects( bg_layers[ i ].data.rect.rect, bg_layers[ i ].data.rect.count, camera );
			break;
			case GFX_LAYER_TYPE_IMG:
				render_img_layer( &bg_layers[ i ].data.img, camera );
			break;
			case GFX_LAYER_TYPE_TILEMAP16:
				render_tilemap16( &bg_layers[ i ].data.tilemap16, camera );
			break;
		}
	}

	render_blocks( block_layers[ 0 ].block, block_layers[ 0 ].count, camera );
	render_sprites( sprite_layers[ 0 ].sprite, sprite_layers[ 0 ].count, camera );
	render_blocks( block_layers[ 1 ].block, block_layers[ 1 ].count, camera );
	render_sprites( sprite_layers[ 1 ].sprite, sprite_layers[ 1 ].count, camera );

	// Render FG layers.
	for ( size_t i = 0; i < MAX_GFX_LAYER; ++i )
	{
		switch ( fg_layers[ i ].type )
		{
			case GFX_LAYER_TYPE_RECT:
				render_rects( fg_layers[ i ].data.rect.rect, fg_layers[ i ].data.rect.count, camera );
			break;
			case GFX_LAYER_TYPE_IMG:
				render_img_layer( &fg_layers[ i ].data.img, camera );
			break;
			case GFX_LAYER_TYPE_TILE:
				render_tiles( fg_layers[ i ].data.tile.tile, fg_layers[ i ].data.tile.count, camera );
			break;
		}
	}

	render_inventory();

	glBindFramebuffer( GL_FRAMEBUFFER, 0 );
	update_viewport();

	glUseProgram( blur_program );
	glUniform1i( blur_texture_location, get_fbo_texture_num( current_fbo ) );
	glBindVertexArray( blurvao );
	glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );

	SDL_GL_SwapWindow( window );

	tile_animation += 1.0f;
}

void engine_set_bg_color( float r, float g, float b, float a )
{
	// Update vertices buffer.
	float vertices[] = {
		-1.0f, -1.0f, r, g, b, a, // Lower left
		 1.0f, -1.0f, r, g, b, a, // Lower right
		 1.0f,  1.0f, r, g, b, a, // Upper right
		-1.0f,  1.0f, r, g, b, a  // Upper left
	};
	glBindBuffer( GL_ARRAY_BUFFER, bg_color_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );

	// Unbind VBO.
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
}

void engine_set_bg_color_gradient( unsigned int direction, color_t start, color_t end )
{
	color_t tl = start;
	color_t tr = start;
	color_t bl = start;
	color_t br = start;

	switch ( direction )
	{
		case DIR_UP:
			tl = end;
			tr = end;
			bl = start;
			br = start;
		break;
		case DIR_UP_RIGHT:
			tl = start;
			tr = end;
			bl = start;
			br = start;
		break;
		case DIR_RIGHT:
			tl = start;
			tr = end;
			bl = start;
			br = end;
		break;
		case DIR_DOWN_RIGHT:
			tl = start;
			tr = start;
			bl = start;
			br = end;
		break;
		case DIR_DOWN:
			tl = start;
			tr = start;
			bl = end;
			br = end;
		break;
		case DIR_DOWN_LEFT:
			tl = start;
			tr = start;
			bl = end;
			br = start;
		break;
		case DIR_LEFT:
			tl = end;
			tr = start;
			bl = end;
			br = start;
		break;
		case DIR_UP_LEFT:
			tl = end;
			tr = start;
			bl = start;
			br = start;
		break;
	}

	// Update vertices buffer.
	float vertices[] = {
		-1.0f, -1.0f, bl.r, bl.g, bl.b, bl.a, // Lower left
		 1.0f, -1.0f, br.r, br.g, br.b, br.a, // Lower right
		 1.0f,  1.0f, tr.r, tr.g, tr.b, tr.a, // Upper right
		-1.0f,  1.0f, tl.r, tl.g, tl.b, tl.a  // Upper left
	};
	glBindBuffer( GL_ARRAY_BUFFER, bg_color_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );

	// Unbind VBO.
	glBindBuffer( GL_ARRAY_BUFFER, 0 );
}

void engine_set_block_y( unsigned int layer, tile_id_t id, float y )
{
	if ( layer >= MAX_BLOCK_LAYERS )
	{
		fprintf( stderr, "Invalid block layer ID: %u\n", layer );
		return;
	}

	const tile_id_t count = block_layers[ layer ].count;
	if ( id >= count )
	{
		fprintf( stderr, "Invalid tile ID: %lu\n", id );
		return;
	}

	block_layers[ layer ].block[ id ].pos.y = convert_graphic_y( 16.0f, y );
}

void engine_set_blur_zoom( float zoom )
{
	glUniform1f( blur_zoom_location, zoom );
}

void engine_set_palette_index( unsigned int index )
{
	palette_index = ( float )( index ) / palette_count;
}

void engine_set_palettes( unsigned char * colors, size_t count )
{
	glActiveTexture( GL_TEXTURE1 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_PALETTE ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGB5_A1, 8, count, 0, GL_RGBA, GL_UNSIGNED_SHORT_5_5_5_1, colors );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );

	palette_count = ( float )( count );
}

void engine_set_rect_h( unsigned int layer_group, unsigned int layer, rect_gfx_id_t rect_id, float h )
{
	if ( layer >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for adding rect: %u\n", layer );
		exit( 1 );
	}

	gfx_layer_t * list = ( layer_group == LAYER_GROUP_BG ) ? bg_layers : fg_layers;
	if ( list[ layer ].type != GFX_LAYER_TYPE_RECT )
	{
		fprintf( stderr, "Invalid layer type for adding rect: %u\n", list[ layer ].type );
		exit( 1 );
	}

	const unsigned int count = list[ layer ].data.rect.count;
	if ( rect_id >= count )
	{
		fprintf( stderr, "Invalid rect ID: %lu\n", rect_id );
		return;
	}

	list[ layer ].data.rect.data[ rect_id ].abspos.h = h;
	list[ layer ].data.rect.rect[ rect_id ].rect.h = convert_graphic_h( h );
	list[ layer ].data.rect.rect[ rect_id ].rect.y = convert_graphic_y
	(
		list[ layer ].data.rect.rect[ rect_id ].rect.h,
		list[ layer ].data.rect.data[ rect_id ].abspos.y
	);
}

void engine_set_rect_x( unsigned int layer_group, unsigned int layer, rect_gfx_id_t rect_id, float x )
{
	if ( layer >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for adding rect: %u\n", layer );
		exit( 1 );
	}

	gfx_layer_t * list = ( layer_group == LAYER_GROUP_BG ) ? bg_layers : fg_layers;
	if ( list[ layer ].type != GFX_LAYER_TYPE_RECT )
	{
		fprintf( stderr, "Invalid layer type for adding rect: %u\n", list[ layer ].type );
		exit( 1 );
	}

	const unsigned int count = list[ layer ].data.rect.count;
	if ( rect_id >= count )
	{
		fprintf( stderr, "Invalid rect ID: %lu\n", rect_id );
		return;
	}

	list[ layer ].data.rect.data[ rect_id ].abspos.x = x;
	list[ layer ].data.rect.rect[ rect_id ].rect.x = convert_graphic_x( list[ layer ].data.rect.rect[ rect_id ].rect.w, x );
}

void engine_set_rect_y( unsigned int layer_group, unsigned int layer, rect_gfx_id_t rect_id, float y )
{
	if ( layer >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for adding rect: %u\n", layer );
		exit( 1 );
	}

	gfx_layer_t * list = ( layer_group == LAYER_GROUP_BG ) ? bg_layers : fg_layers;
	if ( list[ layer ].type != GFX_LAYER_TYPE_RECT )
	{
		fprintf( stderr, "Invalid layer type for adding rect: %u\n", list[ layer ].type );
		exit( 1 );
	}

	const unsigned int count = list[ layer ].data.rect.count;
	if ( rect_id >= count )
	{
		fprintf( stderr, "Invalid rect ID: %lu\n", rect_id );
		return;
	}

	list[ layer ].data.rect.data[ rect_id ].abspos.y = y;
	list[ layer ].data.rect.rect[ rect_id ].rect.y = convert_graphic_y( list[ layer ].data.rect.rect[ rect_id ].rect.h, y );
}

void engine_set_sprite_flip_x( unsigned int layer, sprite_id_t sprite_id, unsigned int flip_x )
{
	if ( layer >= MAX_SPRITE_LAYERS )
	{
		fprintf( stderr, "Invalid sprite layer ID: %u\n", layer );
		return;
	}

	const unsigned int count = sprite_layers[ layer ].count;
	if ( sprite_id >= count )
	{
		fprintf( stderr, "Invalid sprite ID: %lu\n", sprite_id );
		return;
	}

	sprite_layers[ layer ].sprite[ sprite_id ].flip.x = flip_x ? -1.0f : 1.0f;
}

void engine_set_sprite_src_h( unsigned int layer, sprite_id_t sprite_id, float h )
{
	if ( layer >= MAX_SPRITE_LAYERS )
	{
		fprintf( stderr, "Invalid sprite layer ID: %u\n", layer );
		return;
	}

	const unsigned int count = sprite_layers[ layer ].count;
	if ( sprite_id >= count )
	{
		fprintf( stderr, "Invalid sprite ID: %lu\n", sprite_id );
		return;
	}

	sprite_layers[ layer ].data[ sprite_id ].texcoords.h = h;
	sprite_layers[ layer ].sprite[ sprite_id ].texcoords.h = h / 2048.0f;
}

void engine_set_sprite_src_x( unsigned int layer, sprite_id_t sprite_id, float x )
{
	if ( layer >= MAX_SPRITE_LAYERS )
	{
		fprintf( stderr, "Invalid sprite layer ID: %u\n", layer );
		return;
	}

	const unsigned int count = sprite_layers[ layer ].count;
	if ( sprite_id >= count )
	{
		fprintf( stderr, "Invalid sprite ID: %lu\n", sprite_id );
		return;
	}

	sprite_layers[ layer ].data[ sprite_id ].texcoords.x = x;
	sprite_layers[ layer ].sprite[ sprite_id ].texcoords.x = x / 2048.0f;
}

void engine_set_sprite_h( unsigned int layer, sprite_id_t sprite_id, float h )
{
	if ( layer >= MAX_SPRITE_LAYERS )
	{
		fprintf( stderr, "Invalid sprite layer ID: %u\n", layer );
		return;
	}

	const unsigned int count = sprite_layers[ layer ].count;
	if ( sprite_id >= count )
	{
		fprintf( stderr, "Invalid sprite ID: %lu\n", sprite_id );
		return;
	}

	sprite_layers[ layer ].data[ sprite_id ].pos.h = h;
	sprite_layers[ layer ].sprite[ sprite_id ].rect.h = convert_graphic_h( h );
	sprite_layers[ layer ].sprite[ sprite_id ].rect.y = convert_graphic_y
	(
		sprite_layers[ layer ].sprite[ sprite_id ].rect.h, sprite_layers[ layer ].data[ sprite_id ].pos.y
	);
}

void engine_set_sprite_x( unsigned int layer, sprite_id_t sprite_id, float x )
{
	if ( layer >= MAX_SPRITE_LAYERS )
	{
		fprintf( stderr, "Invalid sprite layer ID: %u\n", layer );
		return;
	}

	const unsigned int count = sprite_layers[ layer ].count;
	if ( sprite_id >= count )
	{
		fprintf( stderr, "Invalid sprite ID: %lu\n", sprite_id );
		return;
	}

	sprite_layers[ layer ].data[ sprite_id ].pos.x = x;
	sprite_layers[ layer ].sprite[ sprite_id ].rect.x = convert_graphic_x( sprite_layers[ layer ].sprite[ sprite_id ].rect.w, x );
}

void engine_set_sprite_y( unsigned int layer, sprite_id_t sprite_id, float y )
{
	if ( layer >= MAX_SPRITE_LAYERS )
	{
		fprintf( stderr, "Invalid sprite layer ID: %u\n", layer );
		return;
	}

	const unsigned int count = sprite_layers[ layer ].count;
	if ( sprite_id >= count )
	{
		fprintf( stderr, "Invalid sprite ID: %lu\n", sprite_id );
		return;
	}

	sprite_layers[ layer ].data[ sprite_id ].pos.y = y;
	sprite_layers[ layer ].sprite[ sprite_id ].rect.y = convert_graphic_y( sprite_layers[ layer ].sprite[ sprite_id ].rect.h, y );
}

void engine_set_tile_y( unsigned int layer_group, unsigned int layer_id, tile_id_t id, float y )
{
	if ( layer_id >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for adding tile: %u\n", layer_id );
		return;
	}

	gfx_layer_t * list = layer_group == LAYER_GROUP_FG ? fg_layers : bg_layers;
	gfx_layer_t * layer = &list[ layer_id ];

	if ( layer->type != GFX_LAYER_TYPE_TILE )
	{
		fprintf( stderr, "Invalid layer type for adding tile: %u\n", layer->type );
		return;
	}
	const unsigned int count = layer->data.tile.count;
	if ( id >= count )
	{
		fprintf( stderr, "Invalid tile ID: %lu\n", id );
		return;
	}

	layer->data.tile.tile[ id ].pos.y = get_tile_y( y );
}

void engine_set_tilemap16( unsigned int layer_group, unsigned int layer_id, const char * tilemap, uint_fast16_t width, uint_fast16_t height )
{
	if ( layer_id >= MAX_GFX_LAYER )
	{
		fprintf( stderr, "Invalid layer index for setting tilemap: %u\n", layer_id );
		return;
	}

	gfx_layer_t * list = layer_group == LAYER_GROUP_FG ? fg_layers : bg_layers;
	gfx_layer_t * layer = &list[ layer_id ];

	if ( layer->type != GFX_LAYER_TYPE_TILEMAP16 )
	{
		fprintf( stderr, "Invalid layer type for setting tilemap: %u\n", layer->type );
		return;
	}

	glActiveTexture( get_img_texture_from_id( layer->data.tilemap16.texture_id ) );
	const unsigned int texture_id = TEXTURE_BG_1 + layer->data.tilemap16.texture_id;

	if ( texture_id >= TEXTURE_COUNT )
	{
		fprintf( stderr, "Invalid texture ID beyond limit: %u\n", texture_id );
		return;
	}

	// Update texture pixels.
	glBindTexture( GL_TEXTURE_2D, textures[ texture_id ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, tilemap );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );

	// Update size data & related uniforms.
	glUseProgram( tilemap16_program );
	layer->data.tilemap16.wpixels = ( float )( width * 16 );
	layer->data.tilemap16.hpixels = ( float )( height * 16 );
	layer->data.tilemap16.wscale = layer->data.tilemap16.wpixels / WINDOW_WIDTH_PIXELS_F;
	layer->data.tilemap16.hscale = layer->data.tilemap16.hpixels / WINDOW_HEIGHT_PIXELS_F;
	layer->data.tilemap16.model = mat3_scale
	(
		mat3_identity(),
		layer->data.tilemap16.wscale,
		layer->data.tilemap16.hscale
	);
	glUniformMatrix3fv( tilemap16_u_model_location, 1, GL_FALSE, layer->data.tilemap16.model.m );
	glUniform2f( tilemap16_u_size_location, layer->data.tilemap16.wpixels, layer->data.tilemap16.hpixels );
}

void engine_sleep( uint16_t ms )
{
	SDL_Delay( ms );
}

void engine_update_img_layer_offset( unsigned int layer_group, unsigned int layer, float x, float y )
{
	if ( layer >= LAYERS_PER_TYPE )
	{
		fprintf( stderr, "Invalid layer ID: %u\n", layer );
		return;
	}

	gfx_layer_t * gfx_layer = layer_group == LAYER_GROUP_FG ? fg_layers : bg_layers;
	gfx_layer[ layer ].data.img.offset_x = x;
	gfx_layer[ layer ].data.img.offset_y = y;
}

unsigned int input_pressed_down()
{
	return pressed.down;
}

unsigned int input_pressed_jump()
{
	return pressed.jump;
}

unsigned int input_pressed_left()
{
	return pressed.left;
}

unsigned int input_pressed_right()
{
	return pressed.right;
}

unsigned int input_pressed_run()
{
	return pressed.run;
}

unsigned int input_pressed_up()
{
	return pressed.up;
}

static int compare_blocks( const void * a, const void * b )
{
	const tile_graphic_t * ba = a;
	const tile_graphic_t * bb = b;
	if ( ba->priority > bb->priority )
		return -1;
	else if ( ba->priority < bb->priority )
		return 1;
	else
		return 0;
}

static float convert_graphic_h( float h )
{
	return h /= WINDOW_HEIGHT_PIXELS_F;
}

static float convert_graphic_x( float w, float x )
{
	return ( ( x / WINDOW_WIDTH_PIXELS_F - 0.5f ) * 2.0f + w );
}

static float convert_graphic_y( float h, float y )
{
	return ( ( ( y / WINDOW_HEIGHT_PIXELS_F - 0.5f ) * 2.0f + h ) * -1.0f );
}

static GLuint create_shader_program( const char * vertex_shader_src, const char * fragment_shader_src )
{
	GLuint vertex_shader = glCreateShader( GL_VERTEX_SHADER );
	glShaderSource( vertex_shader, 1, &vertex_shader_src, NULL );
	glCompileShader( vertex_shader );
	GLuint fragment_shader = glCreateShader( GL_FRAGMENT_SHADER );
	glShaderSource( fragment_shader, 1, &fragment_shader_src, NULL );
	glCompileShader( fragment_shader );
	GLuint program = glCreateProgram();
	glAttachShader( program, vertex_shader );
	glAttachShader( program, fragment_shader );
	glLinkProgram( program );

    // Test shader program linking was successful.
    int success;
    char log[ 512 ];
    glGetProgramiv( program, GL_LINK_STATUS, &success );
    if ( !success )
    {
        glGetProgramInfoLog( program, 512, NULL, log );
        printf( "Shader program linking failed! %s\n", log );
    }
	return program;
}

static GLuint get_img_texture_from_id( unsigned int texture_id )
{
	switch ( texture_id )
	{
		case 0: return GL_TEXTURE5;
		case 1: return GL_TEXTURE6;
		case 2: return GL_TEXTURE7;
		case 3: return GL_TEXTURE8;
		case 4: return GL_TEXTURE9;
		case 5: return GL_TEXTURE10;
		case 6: return GL_TEXTURE11;
		case 7: return GL_TEXTURE12;
		default: {
			printf( "Invalid texture ID: %u\n", texture_id );
			return 0;
		}
	}
}

static unsigned int get_bg_texture_num_from_id( unsigned int texture_id )
{
	switch ( texture_id )
	{
		case 0: return 5;
		case 1: return 6;
		case 2: return 7;
		case 3: return 8;
		case 4: return 9;
		case 5: return 10;
		case 6: return 11;
		case 7: return 12;
		default: {
			printf( "Invalid texture ID: %u\n", texture_id );
			return 0;
		}
	}
}

static float get_block_x( float x )
{
	return convert_graphic_x( BLOCK_WIDTH, x );
}

static float get_block_y( float y )
{
	return convert_graphic_y( BLOCK_HEIGHT, y );
}

static float get_block_srcx( float srcx )
{
	return ( srcx * 16.0f ) / 2048.0f;
}

static float get_block_srcy( float srcy )
{
	return ( srcy * 16.0f ) / 2048.0f;
}

static float get_tile_x( float x )
{
	return convert_graphic_x( TILE_WIDTH, x );
}

static float get_tile_y( float y )
{
	return convert_graphic_y( TILE_HEIGHT, y );
}

static float get_tile_srcx( float srcx )
{
	return ( srcx * 8.0f ) / 2048.0f;
}

static float get_tile_srcy( float srcy )
{
	return ( srcy * 8.0f ) / 2048.0f;
}

static void init_bg_color_renderer()
{
	const char * vertex_shader_src = "#version 330\n"
		"layout(location = 0) in vec2 i_position;\n"
		"layout(location = 1) in vec4 i_color;\n"
		"\n"
		"uniform mat3 u_model;\n"
		"\n"
		"out vec4 o_color;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	vec3 pos = vec3( i_position, 1.0 ) * u_model;\n"
		"	gl_Position = vec4( pos.xy, 0.0, 1.0 );\n"
		"	o_color = i_color;\n"
		"}\n";

	const char * fragment_shader_src = "#version 330\n"
		"in vec4 o_color;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	gl_FragColor = o_color;\n"
		"}\n";
	
	bg_color_program = create_shader_program( vertex_shader_src, fragment_shader_src );

	glUseProgram( bg_color_program );

	float vertices[] = {
		-1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, // Lower left
		 1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f, // Lower right
		 1.0f,  1.0f, 1.0f, 1.0f, 1.0f, 1.0f, // Upper right
		-1.0f,  1.0f, 1.0f, 1.0f, 1.0f, 1.0f  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &bg_color_vao );
	glBindVertexArray( bg_color_vao );
	glGenBuffers( 1, &bg_color_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, bg_color_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 6 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 4, GL_FLOAT, GL_FALSE, 6 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	// Set up model uniform.
	const GLuint bg_color_model_location = glGetUniformLocation( bg_color_program, "u_model" );
	glUniformMatrix3fv( bg_color_model_location, 1, GL_FALSE, ( const GLfloat[] ){
		1.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 1.0f
	} );
}

static void init_img_layer_renderer()
{
	const char * vertex_shader_src = "#version 330\n"
		"layout(location = 0) in vec2 i_position;\n"
		"layout(location = 1) in vec2 i_texture_coords;\n"
		"\n"
		"uniform mat3 u_camera;\n"
		"uniform mat3 u_model;\n"
		"uniform mat3 u_texmodel;\n"
		"\n"
		"out vec2 o_texture_coords;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	vec3 pos = vec3( i_position, 1.0 ) * u_model * u_camera;\n"
		"	gl_Position = vec4( pos.xy, 0.0, 1.0 );\n"
		"	vec3 tex = vec3( i_texture_coords, 1.0 ) * u_texmodel;\n"
		"	o_texture_coords = tex.xy;\n"
		"}\n";

	const char * fragment_shader_src = "#version 330\n"
		"\n"
		"in vec2 o_texture_coords;\n"
		"\n"
		"uniform sampler2D u_texture;\n"
		"uniform sampler2D u_palette_texture;\n"
		"uniform float u_palette_index;\n"
		"uniform float u_alpha;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	float color_index = texture( u_texture, o_texture_coords ).r;\n"
		"	if ( color_index == 0.0f )\n"
		"	{\n"
		"		discard;\n"
		"		return;\n"
		"	}\n"
		"	gl_FragColor = texture(\n"
		"		u_palette_texture,\n"
		"		vec2( color_index, u_palette_index )\n"
		"	);\n"
		"	gl_FragColor.a *= u_alpha;\n"
		"}\n";
	
	img_layer_program = create_shader_program( vertex_shader_src, fragment_shader_src );

	glUseProgram( img_layer_program );

	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 1.0f, // Lower left
		1.0f, -1.0f, 1.0f, 1.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 0.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 0.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &img_layer_vao );
	glBindVertexArray( img_layer_vao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	img_layer_u_texture_location = glGetUniformLocation( img_layer_program, "u_texture" );
	//glUniform1i( img_layer_u_texture_location, 5 );
	GLuint bg_layer_u_palette_texture_location = glGetUniformLocation( img_layer_program, "u_palette_texture" );
	glUniform1i( bg_layer_u_palette_texture_location, 1 );
	img_layer_palette_index_location = glGetUniformLocation( img_layer_program, "u_palette_index" );
	glUniform1f( img_layer_palette_index_location, 0.0f );
	img_layer_alpha_location = glGetUniformLocation( img_layer_program, "u_alpha" );
	glUniform1f( img_layer_alpha_location, 1.0f );

	// Set up camera uniform.
	img_layer_camera_location = glGetUniformLocation( img_layer_program, "u_camera" );
	glUniformMatrix3fv( img_layer_camera_location, 1, GL_FALSE, ( const GLfloat[] ){
		1.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 1.0f
	} );

	// Set up model uniform.
	img_layer_model_location = glGetUniformLocation( img_layer_program, "u_model" );
	glUniformMatrix3fv( img_layer_model_location, 1, GL_FALSE, ( const GLfloat[] ){
		1.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 1.0f
	} );

	// Set up texture model uniform.
	img_layer_texmodel_location = glGetUniformLocation( img_layer_program, "u_texmodel" );
	glUniformMatrix3fv( img_layer_texmodel_location, 1, GL_FALSE, ( const GLfloat[] ){
		1.0f, 0.0f, 0.0f,
		0.0f, 1.0f, 0.0f,
		0.0f, 0.0f, 1.0f
	} );
}

static void init_blending_programs()
{
	// Init shaders.
	const char * vertex_shader =
		"#version 330\n"
		"layout(location = 0) in vec2 a_position;\n"
		"layout(location = 1) in vec2 a_texcoord;\n"
		"\n"
		"out vec2 o_texcoord;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	gl_Position = vec4( a_position, 0.0, 1.0 );\n"
		"	o_texcoord = a_texcoord;\n"
		"}\n";
    const char * normal_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	return c2.rgb;\n"
        "}\n"
    );
    const char * lighten_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	return max( c1.rgb, c2.rgb );\n"
        "}\n"
    );
    const char * screen_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	vec3 one3 = vec3( 1.0, 1.0, 1.0 );\n"
        "	return one3 - ( one3 - c1.rgb ) * ( one3 - c2.rgb );\n"
        "}\n"
    );
    const char * dodge_fragment_shader = gen_blend_fshader
    (
        "float dodge( float c1, float c2 )\n"
        "{\n"
        "	// Check that channel = 1.0 to avoid division by zero.\n"
        "	return c2 == 1.0 ? 1.0 : c1 / ( 1.0 - c2 );\n"
        "}\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = dodge( c1.r, c2.r );\n"
        "	float blendg = dodge( c1.g, c2.g );\n"
        "	float blendb = dodge( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );
    const char * addition_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	return c1.rgb + c2.rgb;\n"
        "}\n"
    );
    const char * darken_fragment_shader =gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	return min( c1.rgb, c2.rgb );\n"
        "}\n"
    );
    const char * multiply_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	return c1.rgb * c2.rgb;\n"
        "}\n"
    );
    const char * burn_fragment_shader = gen_blend_fshader
    (
        "float burn( float c1, float c2 )\n"
        "{\n"
        "	return c2 == 1.0 ? 0.0 : 1.0 - ( 1.0 - c1 ) / c2;\n"
        "}\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	// Check that channel = 1.0 to avoid division by zero.\n"
        "	float blendr = burn( c1.r, c2.r );\n"
        "	float blendg = burn( c1.g, c2.g );\n"
        "	float blendb = burn( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );
    const char * linear_burn_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	vec3 one3 = vec3( 1.0, 1.0, 1.0 );\n"
        "	return c1.rgb + c2.rgb - one3;\n"
        "}\n"
    );
    const char * overlay_fragment_shader = gen_blend_fshader
    (
        "float multiply( float c1, float c2 )\n"
        "{\n"
        "	return 2.0 * c1 * c2;\n"
        "}\n"
        "\n"
        "float screen( float c1, float c2 )\n"
        "{\n"
        "	return 1.0 - ( 1.0 - 2.0 * ( c1 - 0.5 ) ) * ( 1.0 - c2 );\n"
        "}\n"
        "\n"
        "float overlay( float c1, float c2 )\n"
        "{\n"
        "	return c1 < 0.5\n"
        "		? multiply( c1, c2 )\n"
        "		: screen( c1, c2 );\n"
        "}\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = overlay( c1.r, c2.r );\n"
        "	float blendg = overlay( c1.g, c2.g );\n"
        "	float blendb = overlay( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );
    const char * soft_light_fragment_shader = gen_blend_fshader
    (
        "float multiply( float c1, float c2 )\n"
        "{\n"
        "	return c1 * ( c2 + 0.5 );\n"
        "}\n"
        "\n"
        "float screen( float c1, float c2 )\n"
        "{\n"
        "	return 1.0 - ( 1.0 - c1 ) * ( 1.0 - ( c2 - 0.5 ) );\n"
        "}\n"
        "\n"
        "float soft_light( float c1, float c2 )\n"
        "{\n"
        "	return c2 < 0.5\n"
        "		? multiply( c1, c2 )\n"
        "		: screen( c1, c2 );\n"
        "}\n"
        "\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = soft_light( c1.r, c2.r );\n"
        "	float blendg = soft_light( c1.g, c2.g );\n"
        "	float blendb = soft_light( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );

    const char * hard_light_fragment_shader = gen_blend_fshader
    (
        "float multiply( float c1, float c2 )\n"
        "{\n"
        "	return 2.0 * c1 * c2;\n"
        "}\n"
        "\n"
        "float screen( float c1, float c2 )\n"
        "{\n"
        "	return 1.0 - ( 1.0 - c1 ) * ( 1.0 - 2.0 * ( c2 - 0.5 ) );\n"
        "}\n"
        "\n"
        "float hard_light( float c1, float c2 )\n"
        "{\n"
        "	return c2 < 0.5\n"
        "		? multiply( c1, c2 )\n"
        "		: screen( c1, c2 );\n"
        "}\n"
        "\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = hard_light( c1.r, c2.r );\n"
        "	float blendg = hard_light( c1.g, c2.g );\n"
        "	float blendb = hard_light( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );
    const char * vivid_light_fragment_shader = gen_blend_fshader
    (
        "float color_burn( float c1, float c2 )\n"
        "{\n"
        "	return c2 == 0.0 ? 0.0 : 1.0 - ( 1.0 - c1 ) / c2;\n"
        "}\n"
        "\n"
        "float color_dodge( float c1, float c2 )\n"
        "{\n"
        "	return c2 == 1.0 ? 0.0 : c1 / ( 1.0 - c2 );\n"
        "}\n"
        "\n"
        "float vivid_light( float c1, float c2 )\n"
        "{\n"
        "	return c2 < 0.5\n"
        "		? color_burn( c1, c2)\n"
        "		: color_dodge( c1, c2 );\n"
        "}\n"
        "\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = vivid_light( c1.r, c2.r );\n"
        "	float blendg = vivid_light( c1.g, c2.g );\n"
        "	float blendb = vivid_light( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );
    const char * pin_light_fragment_shader = gen_blend_fshader
    (
        "float darken( float c1, float c2 )\n"
        "{\n"
        "	return min( c1, 2.0 * c2 );\n"
        "}\n"
        "\n"
        "float lighten( float c1, float c2 )\n"
        "{\n"
        "	return max( c1, 2.0 * ( c2 - 0.5 ) );\n"
        "}\n"
        "\n"
        "float pin_light( float c1, float c2 )\n"
        "{\n"
        "	return c2 < 0.5\n"
        "		? darken( c1, c2)\n"
        "		: lighten( c1, c2 );\n"
        "}\n"
        "\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = pin_light( c1.r, c2.r );\n"
        "	float blendg = pin_light( c1.g, c2.g );\n"
        "	float blendb = pin_light( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );

    const char * linear_light_fragment_shader = gen_blend_fshader
    (
        "float linear_burn( float c1, float c2 )\n"
        "{\n"
        "	return c1 + 2.0 * c2 - 1.0;\n"
        "}\n"
        "\n"
        "float linear_dodge( float c1, float c2 )\n"
        "{\n"
        "	return c1 + 2.0 * ( c2 - 0.5 );\n"
        "}\n"
        "\n"
        "float linear_light( float c1, float c2 )\n"
        "{\n"
        "	return c2 < 0.5\n"
        "		? linear_burn( c1, c2)\n"
        "		: linear_dodge( c1, c2 );\n"
        "}\n"
        "\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = linear_light( c1.r, c2.r );\n"
        "	float blendg = linear_light( c1.g, c2.g );\n"
        "	float blendb = linear_light( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );
    const char * hard_mix_fragment_shader = gen_blend_fshader
    (
        "float hard_mix( float c1, float c2 )\n"
        "{\n"
        "	return c1 + c2 >= 1.0 ? 1.0 : 0.0;\n"
        "}\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	float blendr = hard_mix( c1.r, c2.r );\n"
        "	float blendg = hard_mix( c1.g, c2.g );\n"
        "	float blendb = hard_mix( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );
    const char * diff_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	vec3 blend = abs( c1.rgb - c2.rgb );\n"
        "	return blend;\n"
        "}\n"
    );
    const char * exclude_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	vec3 half3 = vec3( 0.5, 0.5, 0.5 );\n"
        "	vec3 two3 = vec3( 2.0, 2.0, 2.0 );\n"
        "	return half3 - two3 * ( c1.rgb - half3 ) * ( c2.rgb - half3 );\n"
        "}\n"
    );
    const char * subtract_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	return c1.rgb - c2.rgb;\n"
        "}\n"
    );
    const char * grain_extract_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	vec3 half3 = vec3( 0.5, 0.5, 0.5 );\n"
        "	return c1.rgb - c2.rgb + half3;\n"
        "}\n"
    );
    const char * grain_merge_fragment_shader = gen_blend_fshader
    (
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	vec3 half3 = vec3( 0.5, 0.5, 0.5 );\n"
        "	return c1.rgb + c2.rgb - half3;\n"
        "}\n"
    );
    const char * divide_fragment_shader = gen_blend_fshader
    (
        "float divide( float c1, float c2 )\n"
        "{\n"
        "	return c2 == 1.0 ? 0.0 : c1 / c2;\n"
        "}\n"
        "\n"
        "vec3 blend( vec4 c1, vec4 c2 )\n"
        "{\n"
        "	// Check that channel = 1.0 to avoid division by zero.\n"
        "	float blendr = divide( c1.r, c2.r );\n"
        "	float blendg = divide( c1.g, c2.g );\n"
        "	float blendb = divide( c1.b, c2.b );\n"
        "	return vec3( blendr, blendg, blendb );\n"
        "}\n"
    );

    const char * blend_fragment_shaders[ BLEND_MODE_COUNT ] = {
        normal_fragment_shader,
        lighten_fragment_shader,
        screen_fragment_shader,
        dodge_fragment_shader,
        addition_fragment_shader,
        darken_fragment_shader,
        multiply_fragment_shader,
        burn_fragment_shader,
        linear_burn_fragment_shader,
        overlay_fragment_shader,
        soft_light_fragment_shader,
        hard_light_fragment_shader,
        vivid_light_fragment_shader,
        pin_light_fragment_shader,
        linear_light_fragment_shader,
        hard_mix_fragment_shader,
        diff_fragment_shader,
        exclude_fragment_shader,
        subtract_fragment_shader,
        grain_extract_fragment_shader,
        grain_merge_fragment_shader,
        divide_fragment_shader
    };

	// Init vertex data.
	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 0.0f, // Lower left
		1.0f, -1.0f, 1.0f, 0.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 1.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 1.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

    for ( int i = 0; i < BLEND_MODE_COUNT; i++ )
    {
        blend_programs[i].program = create_shader_program( vertex_shader, blend_fragment_shaders[i] );
        glUseProgram( blend_programs[ i ].program );

        glGenVertexArrays( 1, &blend_programs[ i ].vao );
        glBindVertexArray( blend_programs[ i ].vao );
        GLuint vbo;
        glGenBuffers( 1, &vbo );
        glBindBuffer( GL_ARRAY_BUFFER, vbo );
        glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
        glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
        glEnableVertexAttribArray( 0 );
        glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
        glEnableVertexAttribArray( 1 );
        GLuint ebo;
        glGenBuffers( 1, &ebo );
        glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
        glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

        blend_programs[ i ].texture1_location = glGetUniformLocation( blend_programs[ i ].program, "u_texture1" );
        blend_programs[ i ].texture2_location = glGetUniformLocation( blend_programs[ i ].program, "u_texture2" );
    }
}

static void init_block_renderer()
{
	const char * vertex_shader_src = "#version 330\n"
		"layout(location = 0) in vec2 i_position;\n"
		"layout(location = 1) in vec2 i_texture_coords;\n"
		"layout(location = 2) in vec2 i_pos;\n"
		"layout(location = 3) in vec2 i_texcoords;\n"
		"layout(location = 4) in float i_animation;\n"
		"layout(location = 5) in float i_animation_speed;\n"
		"layout(location = 6) in float i_priority;\n"
		"\n"
		"uniform float u_animation;\n"
		"uniform vec2 u_camera;\n"
		"\n"
		"out vec2 o_texture_coords;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	mat3 model = mat3(\n"
		"		16.0 / 512.0f, 0.0, i_pos.x,\n"
		"		0.0, 16.0 / 288.0f, i_pos.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 cam = mat3(\n"
		"		1.0, 0.0, -u_camera.x,\n"
		"		0.0, 1.0, u_camera.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 texmodel = mat3(\n"
		"		16.0 / 2048, 0.0, i_texcoords.x,\n"
		"		0.0, 16.0 / 2048, i_texcoords.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	vec3 pos = vec3( i_position, 1.0 ) * model * cam;\n"
		"	gl_Position = vec4( pos.xy, i_priority, 1.0 );\n"
		"	float animation = 0.0;\n"
		"	if ( i_animation > 0.0 ) {\n"
		"		animation = mod( floor( u_animation / i_animation_speed ), i_animation ) / 128.0;\n"
		"	}\n"
		"	mat3 animation_model = mat3(\n"
		"		vec3( 1.0, 0.0, animation ),\n"
		"		vec3( 0.0, 1.0, 0.0 ),\n"
		"		vec3( 0.0, 0.0, 1.0 )\n"
		"	);\n"
		"	vec3 tex = vec3( i_texture_coords, 1.0 ) * texmodel * animation_model;\n"
		"	o_texture_coords = tex.xy;\n"
		"}\n";
	
	const char * fragment_shader_src = "#version 330\n"
		"\n"
		"in vec2 o_texture_coords;\n"
		"\n"
		"uniform sampler2D u_texture;\n"
		"uniform sampler2D u_palette_texture;\n"
		"uniform float u_palette_index;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	float color_index = texture( u_texture, o_texture_coords ).r;\n"
		"	if ( color_index == 0.0f )\n"
		"	{\n"
		"		discard;\n"
		"		return;\n"
		"	}\n"
		"	gl_FragColor = texture(\n"
		"		u_palette_texture,\n"
		"		vec2( color_index, u_palette_index )\n"
		"	);\n"
		"}\n";
	
	block_program = create_shader_program( vertex_shader_src, fragment_shader_src );

	glUseProgram( block_program );

	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 1.0f, // Lower left
		1.0f, -1.0f, 1.0f, 1.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 0.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 0.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &block_vao );
	glBindVertexArray( block_vao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	glGenBuffers( 1, &block_instances_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, block_instances_vbo );
	glVertexAttribPointer( 2, 2, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), 0 );
	glEnableVertexAttribArray( 2 );
	glVertexAttribDivisor( 2, 1 );
	glVertexAttribPointer( 3, 2, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), ( void * )( sizeof( pair_t ) ) );
	glEnableVertexAttribArray( 3 );
	glVertexAttribDivisor( 3, 1 );
	glVertexAttribPointer( 4, 1, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), ( void * )( 2 * sizeof( pair_t ) ) );
	glEnableVertexAttribArray( 4 );
	glVertexAttribDivisor( 4, 1 );
	glVertexAttribPointer( 5, 1, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), ( void * )( 2 * sizeof( pair_t ) + sizeof( float ) ) );
	glEnableVertexAttribArray( 5 );
	glVertexAttribDivisor( 5, 1 );
	glVertexAttribPointer( 6, 1, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), ( void * )( 2 * sizeof( pair_t ) + 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 6 );
	glVertexAttribDivisor( 6, 1 );
    glBindBuffer( GL_ARRAY_BUFFER, 0 );

	GLuint block_u_texture_location = glGetUniformLocation( block_program, "u_texture" );
	glUniform1i( block_u_texture_location, 0 );
	GLuint block_u_palette_texture_location = glGetUniformLocation( block_program, "u_palette_texture" );
	glUniform1i( block_u_palette_texture_location, 1 );
	block_palette_index_location = glGetUniformLocation( block_program, "u_palette_index" );
	block_animation_location = glGetUniformLocation( block_program, "u_animation" );
	glUniform1f( block_animation_location, 0.0f );

	// Set up camera uniform.
	block_camera_location = glGetUniformLocation( block_program, "u_camera" );
	glUniform2f( block_camera_location, 0.0f, 0.0f );
}

static void init_blur()
{
	// Init framebuffer.
	const char * vertex_shader =
		"#version 330\n"
		"layout(location = 0) in vec2 a_position;\n"
		"layout(location = 1) in vec2 a_texcoord;\n"
		"\n"
		"out vec2 o_texcoord;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	gl_Position = vec4( a_position, 0.0, 1.0 );\n"
		"	o_texcoord = a_texcoord;\n"
		"}\n";
	const char * fragment_shader =
		"#version 330\n"
		"\n"
		"in vec2 o_texcoord;\n"
		"\n"
		"uniform sampler2D u_texture;\n"
		"uniform float u_zoom;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	float cx = u_zoom == 1.0 ? o_texcoord.x : floor( o_texcoord.x * 512.0 / u_zoom ) / 512.0 * u_zoom;\n"
		"	float cy = u_zoom == 1.0 ? o_texcoord.y : floor( o_texcoord.y * 288.0 / u_zoom ) / 288.0 * u_zoom;\n"
		"	gl_FragColor = texture( u_texture, vec2( cx, cy ) ) + 0.1 * ( u_zoom - 1.0 );\n"
		"}\n";
	blur_program = create_shader_program( vertex_shader, fragment_shader );
	glUseProgram( blur_program );

	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 0.0f, // Lower left
		1.0f, -1.0f, 1.0f, 0.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 1.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 1.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &blurvao );
	glBindVertexArray( blurvao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	blur_texture_location = glGetUniformLocation( blur_program, "u_texture" );
	glUniform1i( blur_texture_location, 3 );
	blur_zoom_location = glGetUniformLocation( blur_program, "u_zoom" );
	glUniform1f( blur_zoom_location, 1.0f );

	glUseProgram( 0 );
}

static void init_framebuffers()
{
	// Init shaders.
	const char * fb_vertex_shader =
		"#version 330\n"
		"layout(location = 0) in vec2 a_position;\n"
		"layout(location = 1) in vec2 a_texcoord;\n"
		"\n"
		"out vec2 o_texcoord;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	gl_Position = vec4( a_position, 0.0, 1.0 );\n"
		"	o_texcoord = a_texcoord;\n"
		"}\n";
	const char * fb_fragment_shader =
		"#version 330\n"
		"\n"
		"in vec2 o_texcoord;\n"
		"\n"
		"uniform sampler2D u_texture;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	gl_FragColor = texture( u_texture, o_texcoord );\n"
		"}\n";
	fbprogram = create_shader_program( fb_vertex_shader, fb_fragment_shader );
	glUseProgram( fbprogram );

	// Init vertex data.
	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 0.0f, // Lower left
		1.0f, -1.0f, 1.0f, 0.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 1.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 1.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &fbvao );
	glBindVertexArray( fbvao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	fb_texture_location = glGetUniformLocation( fbprogram, "u_texture" );

	// Init framebuffers, renderbuffers ( for depth testing ) & textures.
	glGenFramebuffers( 3, fbo );
	glGenRenderbuffers( 3, rbo );
	glBindFramebuffer( GL_FRAMEBUFFER, fbo[ 0 ] );
	glActiveTexture( GL_TEXTURE2 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_FB_1 ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[ TEXTURE_FB_1 ], 0 );
	/*
	glBindRenderbuffer( GL_RENDERBUFFER, rbo[ 0 ] );
	glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );
	glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo[ 0 ] );
	*/
	if( glCheckFramebufferStatus( GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
	{
		printf( "Error generating framebuffer.\n" );
	}
	glBindFramebuffer( GL_FRAMEBUFFER, fbo[ 1 ] );
	glActiveTexture( GL_TEXTURE3 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_FB_2 ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[ TEXTURE_FB_2 ], 0 );
	/*
	glBindRenderbuffer( GL_RENDERBUFFER, rbo[ 1 ] );
	glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );
	glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo[ 1 ] );
	*/
	if( glCheckFramebufferStatus( GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
	{
		printf( "Error generating framebuffer.\n" );
	}
	glBindFramebuffer( GL_FRAMEBUFFER, fbo[ 2 ] );
	glActiveTexture( GL_TEXTURE4 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_FB_3 ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
	glTexParameteri( GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
	glFramebufferTexture2D( GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[ TEXTURE_FB_3 ], 0 );
	/*
	glBindRenderbuffer( GL_RENDERBUFFER, rbo[ 1 ] );
	glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );
	glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo[ 1 ] );
	*/
	if( glCheckFramebufferStatus( GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
	{
		printf( "Error generating framebuffer.\n" );
	}
	glBindFramebuffer( GL_FRAMEBUFFER, 0 );
	glUseProgram( 0 );
}

static void init_inventory()
{
	size_t i = 0;

	// Inside box.
	for ( size_t y = INVENTORY_Y + 8.0f; y < INVENTORY_BOTTOM - 8.0f; y += 8.0f )
	{
		for ( size_t x = INVENTORY_X + 8.0f; x < INVENTORY_RIGHT - 8.0f; x += 8.0f )
		{
			inventory_tiles[ i ].pos.x = get_tile_x( x );
			inventory_tiles[ i ].pos.y = get_tile_y( y );
			inventory_tiles[ i ].texpos.x = get_tile_srcx( 59.0f );
			inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
			++i;
		}
	}

	// Top left corner.
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( 55.0f );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
	++i;

	// Top right corner.
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_RIGHT - 8.0f );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( 57.0f );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
	++i;

	// Bottom left corner.
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_BOTTOM - 8.0f );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( 61.0f );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
	++i;

	// Bottom right corner.
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_RIGHT - 8.0f );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_BOTTOM - 8.0f );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( 63.0f );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
	++i;

	// Top edge tiles.
	for ( size_t x = INVENTORY_X + 8.0f; x < INVENTORY_RIGHT - 8.0f; x += 8.0f )
	{
		inventory_tiles[ i ].pos.x = get_tile_x( x );
		inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y );
		inventory_tiles[ i ].texpos.x = get_tile_srcx( 56.0f );
		inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
		++i;
	}

	// Bottom edge tiles.
	for ( size_t x = INVENTORY_X + 8.0f; x < INVENTORY_RIGHT - 8.0f; x += 8.0f )
	{
		inventory_tiles[ i ].pos.x = get_tile_x( x );
		inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_BOTTOM - 8.0f );
		inventory_tiles[ i ].texpos.x = get_tile_srcx( 62.0f );
		inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
		++i;
	}

	// Left edge tiles.
	for ( size_t y = INVENTORY_Y + 8.0f; y < INVENTORY_BOTTOM - 8.0f; y += 8.0f )
	{
		inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X );
		inventory_tiles[ i ].pos.y = get_tile_y( y );
		inventory_tiles[ i ].texpos.x = get_tile_srcx( 58.0f );
		inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
		++i;
	}

	// Right edge tiles.
	for ( size_t y = INVENTORY_Y + 8.0f; y < INVENTORY_BOTTOM - 8.0f; y += 8.0f )
	{
		inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_RIGHT - 8.0f );
		inventory_tiles[ i ].pos.y = get_tile_y( y );
		inventory_tiles[ i ].texpos.x = get_tile_srcx( 60.0f );
		inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
		++i;
	}

	// HP icon.
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X + 8.0f );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y + 8.0f );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( 54.0f );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( 7.0f );
	++i;

	// HP %
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X + 16.0f );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y + 8.0f );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( get_tileset_charset_x( 17.0f ) );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( get_tileset_charset_y( 0.0f ) );
	++i;
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X + 24.0f );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y + 8.0f );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( get_tileset_charset_x( 25.0f ) );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( get_tileset_charset_y( 0.0f ) );
	++i;
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X + 32.0f );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y + 8.0f );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( get_tileset_charset_x( 55.0f ) );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( get_tileset_charset_y( 0.0f ) );
	++i;

	// ₧ char.
	inventory_tiles[ i ].pos.x = get_tile_x( INVENTORY_X + 48.0f );
	inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y + 8.0f );
	inventory_tiles[ i ].texpos.x = get_tile_srcx( get_tileset_charset_x( 4.0f ) );
	inventory_tiles[ i ].texpos.y = get_tile_srcy( get_tileset_charset_y( 1.0f ) );
	++i;

	// ₧ count.
	inventory_ptx_index = i;
	for ( size_t x = INVENTORY_PT_COUNT_START; x < INVENTORY_PT_COUNT_START + ( 5 * 8.0f ); x += 8.0f )
	{
		inventory_tiles[ i ].pos.x = get_tile_x( x );
		inventory_tiles[ i ].pos.y = get_tile_y( INVENTORY_Y + 8.0f );
		inventory_tiles[ i ].texpos.x = get_tile_srcx( get_tileset_charset_x( 0.0f ) );
		inventory_tiles[ i ].texpos.y = get_tile_srcy( get_tileset_charset_y( 0.0f ) );
		++i;
	}
}

static void init_rect_renderer()
{
	const char * vertex_shader_src = "#version 330\n"
		"layout(location = 0) in vec2 position;\n"
		"layout(location = 1) in vec4 rect;\n"
		"layout(location = 2) in float i_color_index;\n"
		"layout(location = 3) in float i_alpha;\n"
		"\n"
		"uniform vec2 u_camera;\n"
		"\n"
		"out float o_color_index;\n"
		"out float o_alpha;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	mat3 model = mat3(\n"
		"		rect.z, 0.0, rect.x,\n"
		"		0.0, rect.w, rect.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 cam = mat3(\n"
		"		1.0, 0.0, -u_camera.x,\n"
		"		0.0, 1.0, u_camera.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	vec3 pos = vec3( position, 1.0 ) * model * cam;\n"
		"	gl_Position = vec4( pos, 1.0 );\n"
		"	o_color_index = i_color_index;\n"
		"	o_alpha = i_alpha;\n"
		"}\n";
	
	const char * fragment_shader_src = "#version 330\n"
		"\n"
		"in float o_color_index;\n"
		"in float o_alpha;\n"
		"\n"
		"uniform sampler2D u_palette_texture;\n"
		"uniform float u_palette_index;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	if ( o_color_index == 0.0f )\n"
		"	{\n"
		"		discard;\n"
		"		return;\n"
		"	}\n"
		"	vec3 color = texture(\n"
		"		u_palette_texture,\n"
		"		vec2( o_color_index, u_palette_index )\n"
		"	).rgb;\n"
		"	gl_FragColor = vec4( color, o_alpha );\n"
		"}\n";
	
	rect_program = create_shader_program( vertex_shader_src, fragment_shader_src );

	glUseProgram( rect_program );

	float vertices[] = {
		-1.0f, -1.0f, // Lower left
		1.0f, -1.0f,  // Lower right
		1.0f, 1.0f,   // Upper right
		-1.0f, 1.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &rect_vao );
	glBindVertexArray( rect_vao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 0, 0 );
	glEnableVertexAttribArray( 0 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	glGenBuffers( 1, &rect_instances_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, rect_instances_vbo );
	glVertexAttribPointer( 1, 4, GL_FLOAT, GL_FALSE, sizeof( rect_graphic_t ), 0 );
	glEnableVertexAttribArray( 1 );
	glVertexAttribDivisor( 1, 1 );
	glVertexAttribPointer( 2, 1, GL_FLOAT, GL_FALSE, sizeof( rect_graphic_t ), ( void * )( sizeof( rect_t ) ) );
	glEnableVertexAttribArray( 2 );
	glVertexAttribDivisor( 2, 1 );
	glVertexAttribPointer( 3, 1, GL_FLOAT, GL_FALSE, sizeof( rect_graphic_t ), ( void * )( sizeof( rect_t ) + sizeof( float ) ) );
	glEnableVertexAttribArray( 3 );
	glVertexAttribDivisor( 3, 1 );
    glBindBuffer( GL_ARRAY_BUFFER, 0 );

	// Set up rect uniforms.
	rect_camera_location = glGetUniformLocation( rect_program, "u_camera" );
	glUniform2f( rect_camera_location, 0.0f, 0.0f );
	GLuint rect_palette_texture_location = glGetUniformLocation( rect_program, "u_palette_texture" );
	glUniform1i( rect_palette_texture_location, 1 );
	rect_palette_index_location = glGetUniformLocation( rect_program, "u_palette_index" );
}

static void init_sprite_renderer()
{
	const char * vertex_shader_src = "#version 330\n"
		"layout(location = 0) in vec2 i_position;\n"
		"layout(location = 1) in vec2 i_texture_coords;\n"
		"layout(location = 2) in vec4 i_pos;\n"
		"layout(location = 3) in vec4 i_texcoords;\n"
		"layout(location = 4) in vec2 i_flip;\n"
		"\n"
		"uniform vec2 u_camera;\n"
		"\n"
		"out vec2 o_texture_coords;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	mat3 model = mat3(\n"
		"		i_pos.z, 0.0, i_pos.x,\n"
		"		0.0, i_pos.w, i_pos.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 cam = mat3(\n"
		"		1.0, 0.0, -u_camera.x,\n"
		"		0.0, 1.0, u_camera.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 texmodel = mat3(\n"
		"		i_texcoords.z, 0.0, i_texcoords.x,\n"
		"		0.0, i_texcoords.w, i_texcoords.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	vec3 pos = vec3( i_position * i_flip, 1.0 ) * model * cam;\n"
		"	gl_Position = vec4( pos.xy, 0.0, 1.0 );\n"
		"	vec3 tex = vec3( i_texture_coords, 1.0 ) * texmodel;\n"
		"	o_texture_coords = tex.xy;\n"
		"}\n";

	const char * fragment_shader_src = "#version 330\n"
		"\n"
		"in vec2 o_texture_coords;\n"
		"\n"
		"uniform sampler2D u_texture;\n"
		"uniform sampler2D u_palette_texture;\n"
		"uniform float u_palette_index;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	float color_index = texture( u_texture, o_texture_coords ).r;\n"
		"	if ( color_index == 0.0f )\n"
		"	{\n"
		"		discard;\n"
		"		return;\n"
		"	}\n"
		"	gl_FragColor = texture(\n"
		"		u_palette_texture,\n"
		"		vec2( color_index, u_palette_index )\n"
		"	);\n"
		"}\n";
	
	sprite_program = create_shader_program( vertex_shader_src, fragment_shader_src );

	glUseProgram( sprite_program );

	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 1.0f, // Lower left
		1.0f, -1.0f, 1.0f, 1.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 0.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 0.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &sprite_vao );
	glBindVertexArray( sprite_vao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	glGenBuffers( 1, &sprite_instances_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, sprite_instances_vbo );
	glVertexAttribPointer( 2, 4, GL_FLOAT, GL_FALSE, sizeof( sprite_graphic_t ), 0 );
	glEnableVertexAttribArray( 2 );
	glVertexAttribDivisor( 2, 1 );
	glVertexAttribPointer( 3, 4, GL_FLOAT, GL_FALSE, sizeof( sprite_graphic_t ), ( void * )( sizeof( rect_t ) ) );
	glEnableVertexAttribArray( 3 );
	glVertexAttribDivisor( 3, 1 );
	glVertexAttribPointer( 4, 2, GL_FLOAT, GL_FALSE, sizeof( sprite_graphic_t ), ( void * )( sizeof( rect_t ) * 2 ) );
	glEnableVertexAttribArray( 4 );
	glVertexAttribDivisor( 4, 1 );
    glBindBuffer( GL_ARRAY_BUFFER, 0 );

	GLuint sprite_u_texture_location = glGetUniformLocation( sprite_program, "u_texture" );
	glUniform1i( sprite_u_texture_location, 0 );
	GLuint sprite_u_palette_texture_location = glGetUniformLocation( sprite_program, "u_palette_texture" );
	glUniform1i( sprite_u_palette_texture_location, 1 );

	sprite_palette_index_location = glGetUniformLocation( sprite_program, "u_palette_index" );

	// Set up camera uniform.
	sprite_camera_location = glGetUniformLocation( sprite_program, "u_camera" );
	glUniform2f( sprite_camera_location, 0.0f, 0.0f );
}

static void init_tile_renderer()
{
	const char * vertex_shader_src = "#version 330\n"
		"layout(location = 0) in vec2 i_position;\n"
		"layout(location = 1) in vec2 i_texture_coords;\n"
		"layout(location = 2) in vec2 i_pos;\n"
		"layout(location = 3) in vec2 i_texcoords;\n"
		"layout(location = 4) in float i_animation;\n"
		"layout(location = 5) in float i_animation_speed;\n"
		"\n"
		"uniform float u_animation;\n"
		"uniform vec2 u_camera;\n"
		"\n"
		"out vec2 o_texture_coords;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	mat3 model = mat3(\n"
		"		8.0 / 512.0f, 0.0, i_pos.x,\n"
		"		0.0, 8.0 / 288.0f, i_pos.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 cam = mat3(\n"
		"		1.0, 0.0, -u_camera.x,\n"
		"		0.0, 1.0, u_camera.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	mat3 texmodel = mat3(\n"
		"		8.0 / 2048, 0.0, i_texcoords.x,\n"
		"		0.0, 8.0 / 2048, i_texcoords.y,\n"
		"		0.0, 0.0, 1.0\n"
		"	);\n"
		"	vec3 pos = vec3( i_position, 1.0 ) * model * cam;\n"
		"	gl_Position = vec4( pos.xy, 0.0, 1.0 );\n"
		"	float animation = 0.0;\n"
		"	if ( i_animation > 0.0 ) {\n"
		"		animation = mod( floor( u_animation / i_animation_speed ), i_animation ) / 256.0;\n"
		"	}\n"
		"	mat3 animation_model = mat3(\n"
		"		vec3( 1.0, 0.0, animation ),\n"
		"		vec3( 0.0, 1.0, 0.0 ),\n"
		"		vec3( 0.0, 0.0, 1.0 )\n"
		"	);\n"
		"	vec3 tex = vec3( i_texture_coords, 1.0 ) * texmodel * animation_model;\n"
		"	o_texture_coords = tex.xy;\n"
		"}\n";
	
	const char * fragment_shader_src = "#version 330\n"
		"\n"
		"in vec2 o_texture_coords;\n"
		"\n"
		"uniform sampler2D u_texture;\n"
		"uniform sampler2D u_palette_texture;\n"
		"uniform float u_palette_index;\n"
		"\n"
		"void main()\n"
		"{\n"
		"	float color_index = texture( u_texture, o_texture_coords ).r;\n"
		"	if ( color_index == 0.0f )\n"
		"	{\n"
		"		discard;\n"
		"		return;\n"
		"	}\n"
		"	gl_FragColor = texture(\n"
		"		u_palette_texture,\n"
		"		vec2( color_index, u_palette_index )\n"
		"	);\n"
		"}\n";
	
	tile_program = create_shader_program( vertex_shader_src, fragment_shader_src );

	glUseProgram( tile_program );

	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 1.0f, // Lower left
		1.0f, -1.0f, 1.0f, 1.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 0.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 0.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &tile_vao );
	glBindVertexArray( tile_vao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );

	glGenBuffers( 1, &tile_instances_vbo );
	glBindBuffer( GL_ARRAY_BUFFER, tile_instances_vbo );
	glVertexAttribPointer( 2, 2, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), 0 );
	glEnableVertexAttribArray( 2 );
	glVertexAttribDivisor( 2, 1 );
	glVertexAttribPointer( 3, 2, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), ( void * )( sizeof( pair_t ) ) );
	glEnableVertexAttribArray( 3 );
	glVertexAttribDivisor( 3, 1 );
	glVertexAttribPointer( 4, 1, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), ( void * )( 2 * sizeof( pair_t ) ) );
	glEnableVertexAttribArray( 4 );
	glVertexAttribDivisor( 4, 1 );
	glVertexAttribPointer( 5, 1, GL_FLOAT, GL_FALSE, sizeof( tile_graphic_t ), ( void * )( 2 * sizeof( pair_t ) + sizeof( float ) ) );
	glEnableVertexAttribArray( 5 );
	glVertexAttribDivisor( 5, 1 );
    glBindBuffer( GL_ARRAY_BUFFER, 0 );

	GLuint tile_u_texture_location = glGetUniformLocation( tile_program, "u_texture" );
	glUniform1i( tile_u_texture_location, 0 );
	GLuint tile_u_palette_texture_location = glGetUniformLocation( tile_program, "u_palette_texture" );
	glUniform1i( tile_u_palette_texture_location, 1 );
	tile_palette_index_location = glGetUniformLocation( tile_program, "u_palette_index" );
	tile_animation_location = glGetUniformLocation( tile_program, "u_animation" );
	glUniform1f( tile_animation_location, 0.0f );

	// Set up camera uniform.
	tile_camera_location = glGetUniformLocation( tile_program, "u_camera" );
	glUniform2f( tile_camera_location, 0.0f, 0.0f );
}

static void init_tilemap16_renderer()
{
	const char * vertex_shader_src = "#version 330\n"
	"layout(location = 0) in vec2 i_position;\n"
	"layout(location = 1) in vec2 i_texture_coords;\n"
	"\n"
	"out vec2 o_texture_coords;\n"
	"\n"
	"uniform mat3 u_camera;\n"
	"uniform mat3 u_model;\n"
	"\n"
	"void main() {\n"
	"	vec3 pos = vec3( i_position, 1.0 ) * u_model * u_camera;\n"
	"	gl_Position = vec4( pos, 1.0 );\n"
	"	o_texture_coords = i_texture_coords;\n"
	"}\n";

	const char * fragment_shader_src = "#version 330\n"
	"out vec4 FragColor;\n"
	"\n"
	"in vec2 o_texture_coords;\n"
	"\n"
	"uniform sampler2D u_gfx_texture;\n"
	"uniform sampler2D u_pal_texture;\n"
	"uniform sampler2D u_tilemap_texture;\n"
	"uniform float u_pal_index;\n"
	"uniform float u_animation;\n"
	"uniform vec2 u_size;\n"
	"\n"
	"void main() {\n"
	"	// Get tile information from the tilemap texture.\n"
	"	vec4 tile = texture( u_tilemap_texture, o_texture_coords );\n"
	"	\n"
	"	// Get relative coordinates within the 16x16 tile.\n"
	"	vec2 relcoords = mod( floor( o_texture_coords * u_size ), vec2( 16.0, 16.0 ) ) / vec2( 16.0, 16.0 );\n"
	"	\n"
	"	// If animation set, calculate # o’ tiles to shift xward based on animation frame & animation count.\n"
	"	float animation_count = tile.z;\n"
	"	float animation_speed = tile.w;\n"
	"	vec2 animation_adjust = vec2( 0.0, 0.0 );\n"
	"	if ( animation_count != 0.0 && animation_speed != 0.0 )\n"
	"	{\n"
	"		animation_adjust = vec2( mod( floor( u_animation / floor( animation_speed * 256.0 ) ), floor( animation_count * 256.0 ) ), 0.0 );\n"
	"	}\n"
	"	\n"
	"	// Calculate tile to render in whole #s, adjusted by animation.\n"
	"	vec2 tile_coords = floor( vec2( tile.x * 256.0, tile.y * 256.0 ) ) + animation_adjust;\n"
	"	\n"
	"	// Calculate pixel to render relative to tile & texture.\n"
	"	vec2 rel_pixel = ( relcoords + tile_coords ) / vec2( 128.0, 128.0 );\n"
	"	\n"
	"	// Pull color index from gfx texture.\n"
	"	float color_index = texture( u_gfx_texture, rel_pixel ).r;\n"
	"	\n"
	"	// Pull color from palette based on color index.\n"
	"	vec4 color = texture(\n"
	"		u_pal_texture,\n"
	"		vec2( color_index, u_pal_index )\n"
	"	);\n"
	"	\n"
	"	// Don’t render transparent pixels.\n"
	"	if ( color.a == 0.0 ) discard;\n"
	"	\n"
	"	// Finally, render color.\n"
	"	gl_FragColor = color;\n"
	"}\n";

	tilemap16_program = create_shader_program( vertex_shader_src, fragment_shader_src );

	glUseProgram( tilemap16_program );

	float vertices[] = {
		-1.0f, -1.0f, 0.0f, 1.0f, // Lower left
		1.0f, -1.0f, 1.0f, 1.0f,  // Lower right
		1.0f, 1.0f, 1.0f, 0.0f,   // Upper right
		-1.0f, 1.0f, 0.0f, 0.0f,  // Upper left
	};

	int indices[] = {
		0, 1, 3,
		1, 2, 3
	};

	glGenVertexArrays( 1, &tilemap16_vao );
	glBindVertexArray( tilemap16_vao );
	GLuint vbo;
	glGenBuffers( 1, &vbo );
	glBindBuffer( GL_ARRAY_BUFFER, vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( vertices ), vertices, GL_STATIC_DRAW );
	glVertexAttribPointer( 0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), 0 );
	glEnableVertexAttribArray( 0 );
	glVertexAttribPointer( 1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof( float ), ( void * )( 2 * sizeof( float ) ) );
	glEnableVertexAttribArray( 1 );
	GLuint ebo;
	glGenBuffers( 1, &ebo );
	glBindBuffer( GL_ELEMENT_ARRAY_BUFFER, ebo );
	glBufferData( GL_ELEMENT_ARRAY_BUFFER, sizeof( indices ), indices, GL_STATIC_DRAW );
    glBindBuffer( GL_ARRAY_BUFFER, 0 );

	tilemap16_u_model_location = glGetUniformLocation( tilemap16_program, "u_model" );
	tilemap16_u_camera_location = glGetUniformLocation( tilemap16_program, "u_camera" );
	tilemap16_u_animation_location = glGetUniformLocation( tilemap16_program, "u_animation" );
	tilemap16_u_size_location = glGetUniformLocation( tilemap16_program, "u_size" );
	glUniform1f( tilemap16_u_animation_location, 0.0f );
	GLuint tilemap16_u_gfx_texture_location = glGetUniformLocation( tilemap16_program, "u_gfx_texture" );
	glUniform1i( tilemap16_u_gfx_texture_location, 0 );
	GLuint tilemap16_u_pal_texture_location = glGetUniformLocation( tilemap16_program, "u_pal_texture" );
	glUniform1i( tilemap16_u_pal_texture_location, 1 );
	GLuint tilemap16_u_pal_index_location = glGetUniformLocation( tilemap16_program, "u_pal_index" );
	glUniform1f( tilemap16_u_pal_index_location, palette_index );
	tilemap16_u_tilemap_index_location = glGetUniformLocation( tilemap16_program, "u_tilemap_texture" );
}

static void render_bg_color()
{
	glUseProgram( bg_color_program );

	// Draw graphics.
	glBindVertexArray( bg_color_vao );
	glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
}

static void render_img_layer( const img_graphic_t * img, const camera_t * camera )
{
	// Start rendering to scratch framebuffer.
	glBindFramebuffer( GL_FRAMEBUFFER, fbo[ 2 ] );
	glViewport( 0, 0, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );

	// Clear the screen.
	glClearColor( 1.0f, 1.0f, 1.0f, 0.0f );
	glClear( GL_COLOR_BUFFER_BIT );


	// Start rendering image layer.
	glUseProgram( img_layer_program );

	// Update camera.
	const float camera_mat[ 9 ] =
	{
		1.0f, 0.0f, -( camera->x * 2.0f / WINDOW_WIDTH_PIXELS_F ) * img->scroll_x,
		0.0f, 1.0f, ( camera->y * 2.0f / WINDOW_HEIGHT_PIXELS_F ) * img->scroll_y,
		0.0f, 0.0f, 1.0f,
	};
	glUniformMatrix3fv( img_layer_camera_location, 1, GL_FALSE, camera_mat );

	// Update palette.
	glUniform1f( img_layer_palette_index_location, palette_index );

	const float bgw = img->scale_x * WINDOW_WIDTH_PIXELS_F;
	const float bgh = img->scale_y * WINDOW_HEIGHT_PIXELS_F;
	const float xoffset = img->repeat_x
		? (
			img->offset_x > 0.0f
				? -img->texture_width + img->offset_x
				: img->offset_x
		)
		: img->offset_x;
	const float yoffset = img->repeat_y
		? (
			img->offset_y > 0.0f
				? -img->texture_height + img->offset_y
				: img->offset_y
		)
		: img->offset_y;
	const float bgcenterx = bgw / 2.0f + xoffset;
	const float bgcentery = bgh / 2.0f + yoffset;
	const float screencenterx = WINDOW_WIDTH_PIXELS_F / 2.0f;
	const float screencentery = WINDOW_HEIGHT_PIXELS_F / 2.0f;
	const float bgoffsetx = bgcenterx - screencenterx;
	const float bgoffsety = bgcentery - screencentery;
	const float xpos = bgoffsetx / WINDOW_WIDTH_PIXELS_F * 2.0f;
	const float ypos = bgoffsety / WINDOW_HEIGHT_PIXELS_F * 2.0f;

	const float model[ 9 ] =
	{
		img->scale_x, 0.0f, xpos,
		0.0f, img->scale_y, -ypos,
		0.0f, 0.0f, 1.0f,
	};
	glUniformMatrix3fv( img_layer_model_location, 1, GL_FALSE, model );
	glUniformMatrix3fv( img_layer_texmodel_location, 1, GL_FALSE, img->texmodel );
	glUniform1i( img_layer_u_texture_location, get_bg_texture_num_from_id( img->texture_id ) );
	glUniform1f( img_layer_alpha_location, img->alpha );

	// Draw graphics.
	glBindVertexArray( img_layer_vao );
	glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );

	
	// Blend the current framebuffer with the next one.

	// Calculate next fbo based on current.
	const unsigned int next_fbo = current_fbo == 0 ? 1 : 0;

	// Render blend to next fbo.
	glBindFramebuffer( GL_FRAMEBUFFER, fbo[ next_fbo ] );
	glViewport( 0, 0, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );

	// Clear the screen.
	glClearColor( 1.0f, 1.0f, 1.0f, 0.0f );
	glClear( GL_COLOR_BUFFER_BIT );

	const unsigned int blend_mode = img->blend_mode;
	glUseProgram( blend_programs[ blend_mode ].program );

	// Blend textures are the current fbo ( background ) & the scratch to which we just rendered the image layer ( foreground ).
	glUniform1i( blend_programs[ blend_mode ].texture1_location, get_fbo_texture_num( current_fbo ) );
	glUniform1i( blend_programs[ blend_mode ].texture2_location, 4 );

	glBindVertexArray( blend_programs[ blend_mode ].vao );
	glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );

	// Set the next fbo with the blended results as the current fbo for rendering.
	current_fbo = next_fbo;
}

static void render_blocks( const tile_graphic_t * tiles, uint_fast16_t tiles_count, const camera_t * camera )
{
	glUseProgram( block_program );

	// Update camera.
	glUniform2f( block_camera_location, camera->x * 2.0f / WINDOW_WIDTH_PIXELS_F, camera->y * 2.0f / WINDOW_HEIGHT_PIXELS_F );

	glUniform1f( block_palette_index_location, palette_index );
	glUniform1f( block_animation_location, tile_animation );

	// Update graphics data.
	glActiveTexture( GL_TEXTURE0 );
	glBindBuffer( GL_ARRAY_BUFFER, block_instances_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( tile_graphic_t ) * tiles_count, tiles, GL_STATIC_DRAW );

	// Draw graphics.
	glBindVertexArray( block_vao );
	glDrawElementsInstanced( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, tiles_count );
}

static void render_inventory()
{
	glUseProgram( tile_program );

	// Update uniforms.
	glUniform2f( tile_camera_location, 0.0f, 0.0f );
	glUniform1f( tile_palette_index_location, palette_index );

	// Update graphics data.
	glBindBuffer( GL_ARRAY_BUFFER, tile_instances_vbo );
	glBufferData( GL_ARRAY_BUFFER, INVENTORY_SIZE, inventory_tiles, GL_STATIC_DRAW );

	// Draw graphics.
	glBindVertexArray( tile_vao );
	glDrawElementsInstanced( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, INVENTORY_TILE_COUNT );
}

static void render_rects( const rect_graphic_t * rects, uint_fast16_t rects_count, const camera_t * camera )
{
	glUseProgram( rect_program );

	// Update camera.
	//glUniform2f( u_camera_location, camera->x * 2.0f / WINDOW_WIDTH_PIXELS_F, camera->y * 2.0f / WINDOW_HEIGHT_PIXELS_F );
	glUniform2f( rect_camera_location, 0.0f, 0.0f );

	glUniform1f( rect_palette_index_location, palette_index );

	// Update graphics data.
	glBindBuffer( GL_ARRAY_BUFFER, rect_instances_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( rect_graphic_t ) * rects_count, rects, GL_STATIC_DRAW );

	// Draw graphics.
	glBindVertexArray( rect_vao );
	glDrawElementsInstanced( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, rects_count );
}

static void render_sprites( const sprite_graphic_t * sprites, uint_fast16_t sprites_count, const camera_t * camera )
{
	glUseProgram( sprite_program );

	// Update camera.
	glUniform2f( sprite_camera_location, camera->x * 2.0f / WINDOW_WIDTH_PIXELS_F, camera->y * 2.0f / WINDOW_HEIGHT_PIXELS_F );

	glUniform1f( sprite_palette_index_location, palette_index );

	// Update graphics data.
	glActiveTexture( GL_TEXTURE0 );
	glBindBuffer( GL_ARRAY_BUFFER, sprite_instances_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( sprite_graphic_t ) * sprites_count, sprites, GL_STATIC_DRAW );

	// Draw graphics.
	glBindVertexArray( sprite_vao );
	glDrawElementsInstanced( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, sprites_count );
}

static void render_tiles( const tile_graphic_t * tiles, uint_fast16_t tiles_count, const camera_t * camera )
{
	glUseProgram( tile_program );

	// Update camera.
	glUniform2f( tile_camera_location, camera->x * 2.0f / WINDOW_WIDTH_PIXELS_F, camera->y * 2.0f / WINDOW_HEIGHT_PIXELS_F );

	glUniform1f( tile_palette_index_location, palette_index );
	glUniform1f( tile_animation_location, tile_animation );

	// Update graphics data.
	glActiveTexture( GL_TEXTURE0 );
	glBindBuffer( GL_ARRAY_BUFFER, tile_instances_vbo );
	glBufferData( GL_ARRAY_BUFFER, sizeof( tile_graphic_t ) * tiles_count, tiles, GL_STATIC_DRAW );

	// Draw graphics.
	glBindVertexArray( tile_vao );
	glDrawElementsInstanced( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, tiles_count );
}

static void render_tilemap16( const tilemap16_layer_t * tilemap, const camera_t * camera )
{
	glUseProgram( tilemap16_program );

	// Set general uniforrms.
	glUniform1f( tilemap16_u_animation_location, tile_animation );
	glUniform1i( tilemap16_u_tilemap_index_location, get_bg_texture_num_from_id( tilemap->texture_id ) );

	// Shift tilemap position based on camera position.
	const float xstart = tilemap->wscale - 1.0f;
	const float xdiff = ( -tilemap->wscale + 1.0f ) - xstart;
	const float ystart = -tilemap->hscale + 1.0f;
	const float ydiff = ( tilemap->hscale - 1.0f ) - ystart;
	const float max_camera_x = tilemap->wpixels - WINDOW_WIDTH_PIXELS_F;
	const float max_camera_y = tilemap->hpixels - WINDOW_HEIGHT_PIXELS_F;
	const float camera_x_percent = camera->x / max_camera_x;
	const float camera_y_percent = camera->y / max_camera_y;
	mat3 m = mat3_trans(
		mat3_identity(),
		xstart + xdiff * camera_x_percent,
		ystart + ydiff * camera_y_percent
	);
	glUniformMatrix3fv( tilemap16_u_camera_location, 1, GL_FALSE, m.m );

	// Draw graphics.
	glBindVertexArray( tilemap16_vao );
	glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
}

static void update_screen()
{
	const double screen_aspect_ratio = ( double )( WINDOW_WIDTH_PIXELS ) / ( double )( WINDOW_HEIGHT_PIXELS );
	const double monitor_aspect_ratio = ( double )( screen_width ) / ( double )( screen_height );

	// Base magnification on max that fits in window.
	magnification = 
		( unsigned int )( floor(
			( monitor_aspect_ratio > screen_aspect_ratio )
				? ( double )( screen_height ) / ( double )( WINDOW_HEIGHT_PIXELS )
				: ( double )( screen_width ) / ( double )( WINDOW_WIDTH_PIXELS )
		));

	// Clamp minimum magnification to 1.
	if ( magnification < 1 )
	{
		magnification = 1;
	}

	update_viewport();

	// Update framebuffer texture sizes & depth buffer sizes.
	glActiveTexture( GL_TEXTURE2 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_FB_1 ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
	/*
	glBindRenderbuffer( GL_RENDERBUFFER, rbo[ 0 ] );
	glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );
	glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo[ 0 ] );
	*/
	glActiveTexture( GL_TEXTURE3 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_FB_2 ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
	/*
	glBindRenderbuffer( GL_RENDERBUFFER, rbo[ 1 ] );
	glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );
	glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo[ 1 ] );
	*/
	glActiveTexture( GL_TEXTURE4 );
	glBindTexture( GL_TEXTURE_2D, textures[ TEXTURE_FB_3 ] );
	glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL );
	/*
	glBindRenderbuffer( GL_RENDERBUFFER, rbo[ 1 ] );
	glRenderbufferStorage( GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, WINDOW_WIDTH_PIXELS * magnification, WINDOW_HEIGHT_PIXELS * magnification );
	glFramebufferRenderbuffer( GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo[ 1 ] );
	*/
}

static void update_viewport()
{
	float viewportw = WINDOW_WIDTH_PIXELS * magnification;
	float viewporth = WINDOW_HEIGHT_PIXELS * magnification;
	float viewportx = ( ( float )( screen_width ) - viewportw ) / 2.0;
	float viewporty = ( ( float )( screen_height ) - viewporth ) / 2.0;
	glViewport( viewportx, viewporty, viewportw, viewporth );
}
