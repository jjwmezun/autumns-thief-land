#include <brotli/decode.h>
#include "data.h"
#include "engine.h"
#include "layer.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CIRCLE_COUNT 5
#define LEVELS_PER_CIRCLE 16
#define LEVELS_PER_GAME ( CIRCLE_COUNT * LEVELS_PER_CIRCLE )
#define LEVEL_COUNT ( LEVELS_PER_GAME * 2 )

#define GOAL_TYPE_KEYCANE     0
#define GOAL_TYPE_COLLECT_PTS 1

static void get_bits_from_byte( unsigned char byte, uint8_t * bits );
static unsigned char * data_get_gfx_data( uint32_t pointer, size_t width, size_t height );
static float get_float_from_bytes( const unsigned char * data, size_t i );
static int16_t get_int16_from_bytes( const unsigned char * data, size_t i );
static uint16_t get_uint16_from_bytes( const unsigned char * data, size_t i );
static uint32_t get_uint32_from_bytes( const unsigned char * data, size_t i );
static data_t open_file( const char * filename );

static data_t data;

unsigned int data_load()
{
	data = open_file( "data.had" );

	if ( data.size < 4 )
	{
		fprintf( stderr, "Data file is too small.\n" );
		return 1;
	}

	uint32_t checksum = 0;
	uint32_t expected_checksum = get_uint32_from_bytes( data.data, data.size - 4 );
	for ( size_t i = 0; i < data.size - 4; ++i )
	{
		checksum += data.data[ i ];
	}
	if ( checksum != expected_checksum )
	{
		fprintf( stderr, "Data file checksum mismatch: expected %u, got %u.\n", expected_checksum, checksum );
		return 1;
	}

	return 0;
}

gfx_data_t data_get_background_gfx_data( unsigned int n )
{
	const size_t toc_entry = 2
		+ ( data_get_main_palette_count() * 4 )
		+ ( data_get_overworld_palette_count() * 4 )
		+ 24;
	const uint32_t bg_start_pointer = get_uint32_from_bytes( data.data, toc_entry );
	const uint32_t bg_pointer = get_uint32_from_bytes( data.data, bg_start_pointer + 1 + n * 4 );
	size_t width = data.data[ bg_pointer ] * 8;
	size_t height = data.data[ bg_pointer + 1 ] * 8;
	return ( gfx_data_t ){ data_get_gfx_data( bg_pointer + 2, width, height ), width, height };
}

level_data_t data_get_level_data( unsigned int n )
{
	const size_t toc_entry = 2
		+ ( data_get_main_palette_count() * 4 )
		+ ( data_get_overworld_palette_count() * 4 )
		+ 28
		+ ( LEVEL_COUNT * 4 );
	uint32_t level_pointer = get_uint32_from_bytes( data.data, toc_entry + n * 4 );
	const uint32_t level_pointer_before_map_pointers = level_pointer;

	level_data_t level_data;

	level_data.goal.goal_type = data.data[ level_pointer++ ];

	switch ( level_data.goal.goal_type )
	{
		case GOAL_TYPE_KEYCANE:
		{
		}
		break;
		case GOAL_TYPE_COLLECT_PTS:
		{
			level_data.goal.data.collect_pts.amount = get_uint32_from_bytes( data.data, level_pointer );
			level_pointer += 4;
		}
		break;
		default:
		{
			fprintf( stderr, "Unknown goal ID: %u\n", level_data.goal.goal_type );
		}
		break;
	}

	level_data.map_count = data.data[ level_pointer++ ];
	printf( "Map count: %u\n", level_data.map_count );

	level_data.map_pointers = calloc( level_data.map_count, sizeof( uint32_t ) );
	for ( size_t i = 0; i < level_data.map_count; ++i )
	{
		level_data.map_pointers[ i ] = get_uint32_from_bytes( data.data, level_pointer ) + level_pointer_before_map_pointers;
		level_pointer += 4;
	}

	return level_data;
}

#define LAYER_PARSING_LAYER_OPTIONS 0
#define LAYER_PARSING_OBJECT_TYPE   1
#define LAYER_PARSING_OBJECT_DATA   2

#define OBJECT_TYPE_GENERAL_GEM_100    0
#define OBJECT_TYPE_GENERAL_GEM_250    1
#define OBJECT_TYPE_GENERAL_GEM_500    2
#define OBJECT_TYPE_GENERAL_HEART      3
#define OBJECT_TYPE_GENERAL_KEYCANE    4
#define OBJECT_TYPE_GENERAL_TILE_BLOCK 5
#define OBJECT_TYPE_GENERAL_CONCRETE_BLOCK 6
#define OBJECT_TYPE_GENERAL_LADDER 7
#define OBJECT_TYPE_GENERAL_LADDER_TOP 8
#define OBJECT_TYPE_GENERAL_SWITCH_BLOCK_ON 9
#define OBJECT_TYPE_GENERAL_SWITCH_BLOCK_OFF 10
#define OBJECT_TYPE_GENERAL_TREASURE_CHEST 11
#define OBJECT_TYPE_GENERAL_CRATE 12
#define OBJECT_TYPE_GENERAL_BARREL 13
#define OBJECT_TYPE_GENERAL_CLUB_CARD 14
#define OBJECT_TYPE_GENERAL_SPADE_CARD 15
#define OBJECT_TYPE_GENERAL_DIAMOND_CARD 16
#define OBJECT_TYPE_GENERAL_HEART_CARD 17
#define OBJECT_TYPE_GENERAL_SPIKE_TOP 18
#define OBJECT_TYPE_GENERAL_SPIKE_BOTTOM 19
#define OBJECT_TYPE_GENERAL_SPIKE_RIGHT 20
#define OBJECT_TYPE_GENERAL_SPIKE_LEFT 21
#define OBJECT_TYPE_URBAN_GROUND   22
#define OBJECT_TYPE_URBAN_FIRE_HYDRANT 23
#define OBJECT_TYPE_URBAN_BUILDING 24
#define OBJECT_TYPE_URBAN_FENCE 25
#define OBJECT_TYPE_ATTIC_GROUND_HORIZONTAL 26
#define OBJECT_TYPE_ATTIC_GROUND_VERTICAL 27
#define OBJECT_TYPE_ATTIC_GROUND_CORNER_TOP_RIGHT 28
#define OBJECT_TYPE_ATTIC_GROUND_CORNER_TOP_LEFT 29
#define OBJECT_TYPE_ATTIC_GROUND_CORNER_BOTTOM_LEFT 30
#define OBJECT_TYPE_ATTIC_GROUND_CORNER_BOTTOM_RIGHT 31
#define OBJECT_TYPE_ATTIC_GROUND_JOIN_HORIZONTAL_TOP 32
#define OBJECT_TYPE_ATTIC_GROUND_JOIN_HORIZONTAL_BOTTOM 33
#define OBJECT_TYPE_ATTIC_GROUND_JOIN_VERTICAL_LEFT 34
#define OBJECT_TYPE_ATTIC_GROUND_JOIN_VERTICAL_RIGHT 35
#define OBJECT_TYPE_ATTIC_GROUND_END_LEFT 36
#define OBJECT_TYPE_ATTIC_GROUND_END_RIGHT 37
#define OBJECT_TYPE_ATTIC_GROUND_END_TOP 38
#define OBJECT_TYPE_ATTIC_GROUND_END_BOTTOM 39
#define OBJECT_TYPE_ATTIC_GROUND_JOIN_CROSS 40
#define OBJECT_TYPE_ATTIC_WIRE 41
#define OBJECT_TYPE_ATTIC_PIPE_HORIZONTAL 42
#define OBJECT_TYPE_ATTIC_PIPE_VERTICAL 43
#define OBJECT_TYPE_ATTIC_PIPE_CORNER_TOP_LEFT 44
#define OBJECT_TYPE_ATTIC_PIPE_CORNER_TOP_RIGHT 45
#define OBJECT_TYPE_ATTIC_PIPE_CORNER_BOTTOM_LEFT 46
#define OBJECT_TYPE_ATTIC_PIPE_CORNER_BOTTOM_RIGHT 47
#define OBJECT_TYPE_ATTIC_PIPE_CORNER_RING_HORIZONTAL 48
#define OBJECT_TYPE_ATTIC_PIPE_CORNER_RING_VERTICAL 49
#define OBJECT_TYPE_FOREST_GROUND 50
#define OBJECT_TYPE_TREE_STUMP 51
#define OBJECT_TYPE_PUMPKIN 52
#define OBJECT_TYPE_TREE_TRUNK 53
#define OBJECT_TYPE_TREE_BOUGH_LEFT 54
#define OBJECT_TYPE_TREE_BOUGH_RIGHT 55

#define OBJECT_TYPE_SPRITE_PLAYER 0
#define OBJECT_TYPE_SPRITE_APPLE  1

map_t data_get_map_data( uint32_t pointer, sprite_system_t * sprite_system )
{
	map_t map;
	map.layer_count = 0;
	memset( map.layers, 0, sizeof( map.layers ) );

	// Read main map options ( width, height, palette, tileset, layer count ).
	map.width = get_uint16_from_bytes( data.data, pointer );
	pointer += 2;
	map.height = get_uint16_from_bytes( data.data, pointer );
	pointer += 2;
	map.palette = data.data[ pointer++ ];
	printf( "Palette: %u\n", map.palette );
	const unsigned int layer_count = data.data[ pointer++ ];

	map.tiles = ( tile_t * )( calloc( map.width * map.height, sizeof( tile_t ) ));

	// Read layer data from buffer.
	uint8_t current_layer_index = 0;
	unsigned int state = LAYER_PARSING_LAYER_OPTIONS;
	uint8_t layer_type = 0;
	uint16_t object_type = 0;
	unsigned int current_bg_layer = 0;
	unsigned int current_fg_layer = 0;
	while ( current_layer_index < layer_count )
	{
		switch ( state )
		{
			case LAYER_PARSING_LAYER_OPTIONS:
			{
				layer_type = data.data[ pointer++ ];
				switch ( layer_type )
				{
					case LAYER_TYPE_BLOCK:
					{
						const uint32_t scrollx = get_uint32_from_bytes( data.data, pointer );
						pointer += 4;
					}
					break;
					case LAYER_TYPE_SPRITE:
					{
						const uint32_t scrollx = get_uint32_from_bytes( data.data, pointer );
						pointer += 4;
					}
					break;
					case LAYER_TYPE_BACKGROUND:
					{
						const uint8_t graphics = data.data[ pointer++ ];
						const float scrollx = get_float_from_bytes( data.data, pointer );
						pointer += 4;
						const uint32_t scrolly = get_uint32_from_bytes( data.data, pointer );
						pointer += 4;
						current_bg_layer = engine_add_bg_layer( GFX_LAYER_TYPE_BG );

						gfx_data_t bg_gfx_data = data_get_background_gfx_data( graphics );
						unsigned char bgpixels[ bg_gfx_data.width * bg_gfx_data.height ];
						memset( bgpixels, 0, bg_gfx_data.width * bg_gfx_data.height );
						for ( size_t y = 0; y < bg_gfx_data.height; ++y )
						{
							for ( size_t x = 0; x < bg_gfx_data.width; ++x )
							{
								bgpixels[ y * bg_gfx_data.width + x ] = bg_gfx_data.pixels[ y * bg_gfx_data.width + x ] * 32;
							}
						}
						engine_change_bg_layer_texture( current_bg_layer, bgpixels, bg_gfx_data.width, bg_gfx_data.height, map.width, map.height, scrollx, 1.0f );
					}
					break;
					case LAYER_TYPE_RAIN:
					{
						current_fg_layer = engine_add_fg_layer( GFX_LAYER_TYPE_RECT );
						if ( map.layer_count >= MAX_LAYERS )
						{
							printf( "Maximum layer count reached.\n" );
							exit( 1 );
						}
						map.layers[ map.layer_count++ ] = layer_add_rain( current_fg_layer );
					}
					break;
					default:
					{
						fprintf( stderr, "Unknown layer type: %u\n", layer_type );
						exit( 1 );
					}
					break;
				}
				state = LAYER_PARSING_OBJECT_TYPE;
			}
			break;
			case LAYER_PARSING_OBJECT_TYPE:
			{
				object_type = get_uint16_from_bytes( data.data, pointer );
				pointer += 2;

				// If objectType is terminator, move to next layer.
				if ( object_type == 0xFFFF )
				{
					++current_layer_index;
					state = LAYER_PARSING_LAYER_OPTIONS;
				}
				else // Otherwise, interpret bytes as objectType for next object.
				{
					state = LAYER_PARSING_OBJECT_DATA;
				}
			}
			break;
			case LAYER_PARSING_OBJECT_DATA:
			{
				switch ( layer_type )
				{
					case LAYER_TYPE_BLOCK:
					{
						switch ( object_type )
						{
							case ( OBJECT_TYPE_GENERAL_GEM_100 ):
							{
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t width = data.data[ pointer++ ];
								const uint8_t height = data.data[ pointer++ ];
								printf( "Universal Gem 100 - X: %u, Y: %u, Width: %u, Height: %u\n", x, y, width, height );

								for ( uint8_t yi = y; yi < height + y; ++yi )
								{
									for ( uint8_t xi = x; xi < width + x; ++xi )
									{
										map.tiles[ ( yi * map.width ) + xi ] = create_100_gem_tile();
										tile_t * tileref = &map.tiles[ ( yi * map.width ) + xi ];
										( ( money_data_t * )( tileref->data ) )->gfx_layer = 0;
										( ( money_data_t * )( tileref->data ) )->gfx = engine_add_block
										(
											0,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( yi ),
												.srcx = get_tileset_block_x( 1.0f ),
												.srcy = get_tileset_block_y( 0.0f ),
												.animation = 5.0f,
												.priority = 0.5f
											}
										);
									}
								}
							}
							break;
							case OBJECT_TYPE_GENERAL_GEM_250:
							{
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t width = data.data[ pointer++ ];
								const uint8_t height = data.data[ pointer++ ];
								printf( "Gem 250 - X: %u, Y: %u, Width: %u, Height: %u\n", x, y, width, height );
							}
							break;
							case OBJECT_TYPE_GENERAL_GEM_500:
							{
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t width = data.data[ pointer++ ];
								const uint8_t height = data.data[ pointer++ ];
								printf( "Gem 500 - X: %u, Y: %u, Width: %u, Height: %u\n", x, y, width, height );
							}
							break;
							case OBJECT_TYPE_GENERAL_CLUB_CARD:
							{
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Club Card - X: %u, Y: %u\n", x, y );
							}
							break;
							case OBJECT_TYPE_GENERAL_SPADE_CARD:
							{
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Spade Card - X: %u, Y: %u\n", x, y );
							}
							break;
							case OBJECT_TYPE_GENERAL_DIAMOND_CARD:
							{
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Diamond Card - X: %u, Y: %u\n", x, y );
							}
							break;
							case OBJECT_TYPE_GENERAL_HEART_CARD:
							{
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Heart Card - X: %u, Y: %u\n", x, y );
							}
							break;
							case OBJECT_TYPE_GENERAL_CONCRETE_BLOCK:
							{
								const uint16_t id = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t width = data.data[ pointer++ ];
								const uint8_t height = data.data[ pointer++ ];
								printf( "Concrete Block - ID: %u, X: %u, Y: %u, Width: %u, Height: %u\n", id, x, y, width, height );

								for ( uint8_t yi = y; yi < height + y; ++yi )
								{
									for ( uint16_t xi = x; xi < width + x; ++xi )
									{
										map.tiles[ ( yi * map.width ) + xi ] = create_solid_tile();
									}
								}

								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 0.0f ),
										.srcy = get_tileset_block_y( 3.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + width - 1 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 2.0f ),
										.srcy = get_tileset_block_y( 3.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + height - 1 ),
										.srcx = get_tileset_block_x( 6.0f ),
										.srcy = get_tileset_block_y( 3.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + width - 1 ),
										.y = 16.0f * ( float )( y + height - 1 ),
										.srcx = get_tileset_block_x( 8.0f ),
										.srcy = get_tileset_block_y( 3.0f )
									}
								);

								for ( uint16_t xi = x + 1; xi < width + x - 1; ++xi )
								{
									engine_add_block
									(
										0,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( xi ),
											.y = 16.0f * ( float )( y ),
											.srcx = get_tileset_block_x( 1.0f ),
											.srcy = get_tileset_block_y( 3.0f )
										}
									);
									engine_add_block
									(
										0,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( xi ),
											.y = 16.0f * ( float )( y + height - 1 ),
											.srcx = get_tileset_block_x( 7.0f ),
											.srcy = get_tileset_block_y( 3.0f )
										}
									);
								}
							}
							break;
							case ( OBJECT_TYPE_URBAN_GROUND ):
							{
								const uint16_t id = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t width = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t height = data.data[ pointer++ ];
								printf( "Urban Ground - ID: %u, X: %u, Y: %u, Width: %u, Height: %u\n", id, x, y, width, height );

								for ( uint8_t yi = y; yi < height + y; ++yi )
								{
									for ( uint16_t xi = x; xi < width + x; ++xi )
									{
										map.tiles[ ( yi * map.width ) + xi ] = create_solid_tile();

										if ( yi == y )
										{
											engine_add_block
											(
												0,
												( tile_gfx_args_t ) {
													.x = 16.0f * ( float )( xi ),
													.y = 16.0f * ( float )( yi ),
													.srcx = get_tileset_block_x( 32.0f ),
													.srcy = get_tileset_block_y( 0.0f )
												}
											);
										}
										else
										{
											engine_add_block
											(
												0,
												( tile_gfx_args_t ) {
													.x = 16.0f * ( float )( xi ),
													.y = 16.0f * ( float )( yi ),
													.srcx = get_tileset_block_x( 32.0f ),
													.srcy = get_tileset_block_y( 1.0f )
												}
											);
										}
									}
								}
							}
							break;
							case ( OBJECT_TYPE_URBAN_BUILDING ):
							{
								const uint16_t id = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t w = data.data[ pointer++ ];
								const uint8_t h = data.data[ pointer++ ];
								const uint8_t door = data.data[ pointer++ ];
								printf( "Urban building: id=%u, x=%u, y=%u, w=%u, h=%u, door=%u\n", id, x, y, w, h, door );

								for ( uint8_t xi = x; xi < w + x; ++xi )
								{
									map.tiles[ ( y * map.width ) + xi ] = create_solid_top_tile();
								}

								const float ystart = 16.0f * ( float )( y );
								const float xstart = 16.0f * ( float )( x );
								const float yend = ystart + 16.0f * ( float )( h );
								const float xend = xstart + 16.0f * ( float )( w );
								const float doorx = xstart + 16.0f * ( float )( door );
								for ( float ypx = ystart; ypx < yend; ypx += 8.0f )
								{
									for ( float xpx = xstart; xpx < xend; xpx += 8.0f )
									{
										if
										(
											(
												ypx == yend - 8.0f
												|| ypx == yend - 16.0f
												|| ypx == yend - 24.0f
												|| ypx == yend - 32.0f
											)
											&&
											(
												xpx == doorx
												|| xpx == doorx + 8.0f
											)
										)
										{
											continue;
										}

/*
										if ( ypx == ystart )
										{
											if ( xpx == xstart )
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 22.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
											else if ( xpx == xend - 8.0f )
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 23.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
											else
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 18.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
										}
										else if ( ypx == yend - 8.0f )
										{
											if ( xpx == xstart )
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 24.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
											else if ( xpx == xend - 8.0f )
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 25.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
											else
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 19.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
										}
										else
										{
											if ( xpx == xstart )
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 20.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
											else if ( xpx == xend - 8.0f )
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 21.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
											else
											{
												engine_add_tile
												(
													current_gfx_layer,
													( tile_gfx_args_t ) {
														.x = xpx,
														.y = ypx,
														.srcx = get_tileset_block_x( 17.0f ),
														.srcy = get_tileset_block_y( 0.0f )
													}
												);
											}
										}
										*/
									}
								}

								/*
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx,
										.y = yend - 32.0f,
										.srcx = get_tileset_block_x( 41.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx + 8.0f,
										.y = yend - 32.0f,
										.srcx = get_tileset_block_x( 42.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx,
										.y = yend - 24.0f,
										.srcx = get_tileset_block_x( 43.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx + 8.0f,
										.y = yend - 24.0f,
										.srcx = get_tileset_block_x( 44.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx,
										.y = yend - 16.0f,
										.srcx = get_tileset_block_x( 45.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx + 8.0f,
										.y = yend - 16.0f,
										.srcx = get_tileset_block_x( 46.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx,
										.y = yend - 8.0f,
										.srcx = get_tileset_block_x( 47.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								engine_add_tile
								(
									current_gfx_layer,
									( tile_gfx_args_t ) {
										.x = doorx + 8.0f,
										.y = yend - 8.0f,
										.srcx = get_tileset_block_x( 48.0f ),
										.srcy = get_tileset_block_y( 0.0f )
									}
								);
								*/
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_HORIZONTAL:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t w = data.data[ pointer++ ];
								printf( "Attic ground horizontal at x: %d, y: %d, w: %u\n", x, y, w );

								for ( int16_t xi = x; xi < x + w; ++xi )
								{
									if ( xi < 0 )
									{
										continue;
									}

									map_make_tile_solid( &map, xi, y + 1 );
									map_make_tile_solid( &map, xi, y + 2 );

									if ( y > 0 )
									{
										engine_add_block
										(
											0,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y ),
												.srcx = get_tileset_block_x( xi % 2 == 0 ? 3.0f : 4.0f ),
												.srcy = get_tileset_block_y( 4.0f ),
												.priority = 0.5f
											}
										);
									}
									if ( y > -1 )
									{
										engine_add_block
										(
											0,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y + 1 ),
												.srcx = get_tileset_block_x( xi % 2 == 0 ? 3.0f : 4.0f ),
												.srcy = get_tileset_block_y( 5.0f ),
												.priority = 0.5f
											}
										);
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y + 1 ),
												.srcx = get_tileset_block_x( xi % 2 == 0 ? 5.0f : 6.0f ),
												.srcy = get_tileset_block_y( 8.0f ),
												.priority = 0.25f
											}
										);
									}
									if ( y > -2 )
									{
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y + 2 ),
												.srcx = get_tileset_block_x( xi % 2 == 0 ? 3.0f : 4.0f ),
												.srcy = get_tileset_block_y( 6.0f ),
												.priority = 0.25f
											}
										);
									}
									if ( y > -3 )
									{
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y + 3 ),
												.srcx = get_tileset_block_x( xi % 2 == 0 ? 3.0f : 4.0f ),
												.srcy = get_tileset_block_y( 7.0f ),
												.priority = 0.25f
											}
										);
									}
								}
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_VERTICAL:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t height = data.data[ pointer++ ];
								printf( "Attic ground vertical at x: %d, y: %d, height: %u\n", x, y, height );

								for ( int16_t yi = y; yi < y + height; ++yi )
								{
									if ( yi < 0 )
									{
										continue;
									}

									if ( x > -2 && x + 1 < map.width )
									{
										map.tiles[ ( yi * map.width ) + x + 1 ] = create_solid_tile();
									}
									if ( x > -3 && x + 2 < map.width )
									{
										map.tiles[ ( yi * map.width ) + x + 2 ] = create_solid_tile();
									}

									engine_add_block
									(
										0,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x ),
											.y = 16.0f * ( float )( yi ),
											.srcx = get_tileset_block_x( 0.0f ),
											.srcy = get_tileset_block_y( yi % 2 == 0 ? 6.0f : 7.0f )
										}
									);
									engine_add_block
									(
										0,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x + 1 ),
											.y = 16.0f * ( float )( yi ),
											.srcx = get_tileset_block_x( 1.0f ),
											.srcy = get_tileset_block_y( yi % 2 == 0 ? 6.0f : 7.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x + 2 ),
											.y = 16.0f * ( float )( yi ),
											.srcx = get_tileset_block_x( yi % 2 == 0 ? 4.0f : 3.0f ),
											.srcy = get_tileset_block_y( 6.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x + 3 ),
											.y = 16.0f * ( float )( yi ),
											.srcx = get_tileset_block_x( 2.0f ),
											.srcy = get_tileset_block_y( yi % 2 == 0 ? 14.0f : 13.0f )
										}
									);
								}
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_CORNER_TOP_RIGHT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground corner top right at x: %d, y: %d\n", x, y );

								for ( int16_t yi = y + 1; yi < y + 4; ++yi )
								{
									for ( int16_t xi = x + 1; xi < x + 3; ++xi )
									{
										map_make_tile_solid( &map, xi, yi );
									}
								}

								for ( int16_t yi = y + 1; yi < y + 3; ++yi )
								{
									map_make_tile_solid( &map, x, yi );
								}

								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 0.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 1.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);

								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 7.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 1.0f ),
										.srcy = get_tileset_block_y( 10.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 8.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 9.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 3 ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 9.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 3 ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 2.0f ),
										.srcy = get_tileset_block_y( 13.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 3 ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 2.0f ),
										.srcy = get_tileset_block_y( 14.0f )
									}
								);
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_CORNER_TOP_LEFT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground corner top left at x: %d, y: %d\n", x, y );

								for ( int16_t yi = y + 1; yi < y + 4; ++yi )
								{
									for ( int16_t xi = x + 1; xi < x + 3; ++xi )
									{
										map_make_tile_solid( &map, xi, yi );
									}
								}

								for ( int16_t yi = y + 1; yi < y + 3; ++yi )
								{
									map_make_tile_solid( &map, x + 3, yi );
								}

								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 0.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 1.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 3 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 0.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 1.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 3 ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 0.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 1.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 3 ),
										.y = 16.0f * ( float )( y + 2 ),
										.srcx = get_tileset_block_x( 3.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 0.0f ),
										.srcy = get_tileset_block_y( 7.0f )
									}
								);
								engine_add_block
								(
									0,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 1.0f ),
										.srcy = get_tileset_block_y( 7.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 2 ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 4.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 3 ),
										.y = 16.0f * ( float )( y + 3 ),
										.srcx = get_tileset_block_x( 2.0f ),
										.srcy = get_tileset_block_y( 7.0f )
									}
								);
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_CORNER_BOTTOM_LEFT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground corner bottom left at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_CORNER_BOTTOM_RIGHT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground corner bottom right at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_JOIN_HORIZONTAL_TOP:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground join horizontal top at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_JOIN_HORIZONTAL_BOTTOM:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground join horizontal bottom at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_JOIN_VERTICAL_LEFT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground join vertical left at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_JOIN_VERTICAL_RIGHT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground join vertical right at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_END_LEFT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground end left at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_END_RIGHT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground end right at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_END_TOP:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground end top at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_END_BOTTOM:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground end bottom at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_GROUND_JOIN_CROSS:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic ground join cross at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_WIRE:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t height = data.data[ pointer++ ];
								printf( "Attic wire at x: %d, y: %d, height: %u\n", x, y, height );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_HORIZONTAL:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t width = data.data[ pointer++ ];
								printf( "Attic pipe horizontal at x: %d, y: %d, width: %u\n", x, y, width );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_VERTICAL:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t height = data.data[ pointer++ ];
								printf( "Attic pipe vertical at x: %d, y: %d, height: %u\n", x, y, height );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_CORNER_TOP_LEFT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic pipe corner top left at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_CORNER_TOP_RIGHT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic pipe corner top right at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_CORNER_BOTTOM_LEFT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic pipe corner bottom left at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_CORNER_BOTTOM_RIGHT:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic pipe corner bottom right at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_CORNER_RING_HORIZONTAL:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic pipe corner ring horizontal at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_ATTIC_PIPE_CORNER_RING_VERTICAL:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Attic pipe corner ring vertical at x: %d, y: %d\n", x, y );
							}
							break;
							case OBJECT_TYPE_FOREST_GROUND:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t w = data.data[ pointer++ ];
								const uint8_t h = data.data[ pointer++ ];
								printf( "Forest ground at x: %d, y: %d, w: %u, h: %u\n", x, y, w, h );

								for ( int16_t yi = y + 1; yi < y + h; ++yi )
								{
									for ( int16_t xi = x; xi < x + w; ++xi )
									{
										map_make_tile_solid( &map, xi, yi );
									}
								}

								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 16.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 16.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + w - 1 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 18.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + w - 1 ),
										.y = 16.0f * ( float )( y + 1 ),
										.srcx = get_tileset_block_x( 18.0f ),
										.srcy = get_tileset_block_y( 5.0f )
									}
								);

								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y + h - 1 ),
										.srcx = get_tileset_block_x( 16.0f ),
										.srcy = get_tileset_block_y( 7.0f )
									}
								);

								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + w - 1 ),
										.y = 16.0f * ( float )( y + h - 1 ),
										.srcx = get_tileset_block_x( 18.0f ),
										.srcy = get_tileset_block_y( 7.0f )
									}
								);

								for ( int16_t xi = x + 1; xi < x + w - 1; ++xi )
								{
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( xi ),
											.y = 16.0f * ( float )( y ),
											.srcx = get_tileset_block_x( 17.0f ),
											.srcy = get_tileset_block_y( 4.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( xi ),
											.y = 16.0f * ( float )( y + 1 ),
											.srcx = get_tileset_block_x( 17.0f ),
											.srcy = get_tileset_block_y( 5.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( xi ),
											.y = 16.0f * ( float )( y + h - 1 ),
											.srcx = get_tileset_block_x( 17.0f ),
											.srcy = get_tileset_block_y( 7.0f )
										}
									);
								}

								for ( int16_t yi = y + 2; yi < y + h - 1; ++yi )
								{
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x ),
											.y = 16.0f * ( float )( yi ),
											.srcx = get_tileset_block_x( 16.0f ),
											.srcy = get_tileset_block_y( 6.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x + w - 1 ),
											.y = 16.0f * ( float )( yi ),
											.srcx = get_tileset_block_x( 18.0f ),
											.srcy = get_tileset_block_y( 6.0f )
										}
									);

									for ( int16_t xi = x + 1; xi < x + w - 1; ++xi )
									{
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( yi ),
												.srcx = get_tileset_block_x( 17.0f ),
												.srcy = get_tileset_block_y( 6.0f )
											}
										);
									}
								}
							}
							break;
							case OBJECT_TYPE_TREE_STUMP:
							{
								const int16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const int16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t w = data.data[ pointer++ ];
								const uint8_t h = data.data[ pointer++ ];
								printf( "Tree stump at x: %d, y: %d, w: %u, h: %u\n", x, y, w, h );

								for ( int16_t yi = y; yi < y + h; ++yi )
								{
									for ( int16_t xi = x; xi < x + w; ++xi )
									{
										map_make_tile_solid( &map, xi, yi );
									}
								}

								if ( h == 1 )
								{
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x ),
											.y = 16.0f * ( float )( y ),
											.srcx = get_tileset_block_x( 16.0f ),
											.srcy = get_tileset_block_y( 8.0f )
										}
									);
									for ( int16_t xi = x + 1; xi < x + w - 1; ++xi )
									{
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y ),
												.srcx = get_tileset_block_x( 17.0f ),
												.srcy = get_tileset_block_y( 8.0f )
											}
										);
									}
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x + w - 1 ),
											.y = 16.0f * ( float )( y ),
											.srcx = get_tileset_block_x( 18.0f ),
											.srcy = get_tileset_block_y( 8.0f )
										}
									);
								}
								else
								{
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x ),
											.y = 16.0f * ( float )( y ),
											.srcx = get_tileset_block_x( 16.0f ),
											.srcy = get_tileset_block_y( 11.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x + w - 1 ),
											.y = 16.0f * ( float )( y ),
											.srcx = get_tileset_block_x( 18.0f ),
											.srcy = get_tileset_block_y( 11.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x ),
											.y = 16.0f * ( float )( y + h - 1 ),
											.srcx = get_tileset_block_x( 16.0f ),
											.srcy = get_tileset_block_y( 13.0f )
										}
									);
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x + w - 1 ),
											.y = 16.0f * ( float )( y + h - 1 ),
											.srcx = get_tileset_block_x( 18.0f ),
											.srcy = get_tileset_block_y( 13.0f )
										}
									);

									for ( int16_t xi = x + 1; xi < x + w - 1; xi++ )
									{
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y ),
												.srcx = get_tileset_block_x( 17.0f ),
												.srcy = get_tileset_block_y( 11.0f )
											}
										);
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( xi ),
												.y = 16.0f * ( float )( y + h - 1 ),
												.srcx = get_tileset_block_x( 17.0f ),
												.srcy = get_tileset_block_y( 13.0f )
											}
										);
									}

									for ( int16_t yi = y + 1; yi < y + h - 1; yi++ )
									{
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( x ),
												.y = 16.0f * ( float )( yi ),
												.srcx = get_tileset_block_x( 16.0f ),
												.srcy = get_tileset_block_y( 12.0f )
											}
										);
										engine_add_block
										(
											1,
											( tile_gfx_args_t ) {
												.x = 16.0f * ( float )( x + w - 1 ),
												.y = 16.0f * ( float )( yi ),
												.srcx = get_tileset_block_x( 18.0f ),
												.srcy = get_tileset_block_y( 12.0f )
											}
										);

										for ( int16_t xi = x + 1; xi < x + w - 1; xi++ )
										{
											engine_add_block
											(
												1,
												( tile_gfx_args_t ) {
													.x = 16.0f * ( float )( xi ),
													.y = 16.0f * ( float )( yi ),
													.srcx = get_tileset_block_x( 17.0f ),
													.srcy = get_tileset_block_y( 12.0f )
												}
											);
										}
									}
								}
							}
							break;
							case OBJECT_TYPE_PUMPKIN:
							{
								const uint16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Pumpkin at x: %d, y: %d\n", x, y );

								map_make_tile_solid( &map, x, y );

								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 23.0f ),
										.srcy = get_tileset_block_y( 4.0f )
									}
								);
							}
							break;
							case OBJECT_TYPE_TREE_TRUNK:
							{
								const uint16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t h = data.data[ pointer++ ];
								printf( "Tree trunk at x: %d, y: %d, h: %u\n", x, y, h );

								for ( int16_t yi = y; yi < y + h; yi++ )
								{
									engine_add_block
									(
										1,
										( tile_gfx_args_t ) {
											.x = 16.0f * ( float )( x ),
											.y = 16.0f * ( float )( yi ),
											.srcx = get_tileset_block_x( 22.0f ),
											.srcy = get_tileset_block_y( 5.0f )
										}
									);
								}
							}
							break;
							case OBJECT_TYPE_TREE_BOUGH_LEFT:
							{
								const uint16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Tree bough left at x: %d, y: %d\n", x, y );

								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 22.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);

								engine_add_block
								(
									1,
									( tile_gfx_args_t ) {
										.x = 16.0f * ( float )( x + 1 ),
										.y = 16.0f * ( float )( y ),
										.srcx = get_tileset_block_x( 23.0f ),
										.srcy = get_tileset_block_y( 6.0f )
									}
								);
							}
							break;
							case OBJECT_TYPE_TREE_BOUGH_RIGHT:
							{
								const uint16_t x = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_int16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Tree bough right at x: %d, y: %d\n", x, y );
							}
							break;
							default:
							{
								fprintf( stderr, "Unknown object type: %u for block layer type\n", object_type );
								exit( 1 );
							}
							break;
						}
					}
					break;
					case LAYER_TYPE_SPRITE:
					{
						switch ( object_type )
						{
							case OBJECT_TYPE_SPRITE_PLAYER:
							{
								const uint16_t id = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								printf( "Player sprite with id %u at x: %u, y: %u\n", id, x, y );
								sprite_system_add_sprite( sprite_system, SPRITE_TYPE_PLAYER, 0, x, y );
							}
							break;
							case OBJECT_TYPE_SPRITE_APPLE:
							{
								const uint16_t id = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t x = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint16_t y = get_uint16_from_bytes( data.data, pointer );
								pointer += 2;
								const uint8_t dir = data.data[ pointer++ ];
								printf( "Apple sprite with id %u at x: %u, y: %u, dir: %u\n", id, x, y, dir );
								sprite_system_add_sprite( sprite_system, SPRITE_TYPE_APPLE, 0, x, y );
							}
							break;
							default:
							{
								fprintf( stderr, "Unknown object type: %u for sprite layer type\n", object_type );
								exit( 1 );
							}
							break;
						}
					}
					break;
					default:
					{
						fprintf( stderr, "Invalid layer type for gathering object data: %u\n", layer_type );
						exit( 1 );
					}
				}
				state = LAYER_PARSING_OBJECT_TYPE;
			}
			break;
		}
	}

	return map;
}

unsigned char * data_get_charset_gfx_data()
{
	const size_t after_palette_pointers = 2
		+ ( data_get_main_palette_count() * 4 )
		+ ( data_get_overworld_palette_count() * 4 )
		+ 8;
	const uint32_t pointer = get_uint32_from_bytes( data.data, after_palette_pointers );
	return data_get_gfx_data( pointer, 512, 1024 );
}

unsigned char * data_get_tileset_block_gfx_data( unsigned int n )
{
	const size_t after_palette_pointers = 2
		+ ( data_get_main_palette_count() * 4 )
		+ ( data_get_overworld_palette_count() * 4 )
		+ 24;
	const uint32_t pointer = get_uint32_from_bytes( data.data, after_palette_pointers );
	return data_get_gfx_data( pointer, 512, 256 );
};

unsigned char * data_get_universal_block_gfx_data()
{
	const size_t after_palette_pointers = 2
		+ ( data_get_main_palette_count() * 4 )
		+ ( data_get_overworld_palette_count() * 4 )
		+ 16;
	const uint32_t pointer = get_uint32_from_bytes( data.data, after_palette_pointers );
	return data_get_gfx_data( pointer, 1024, 1024 );
}

unsigned char * data_get_sprite_gfx_data()
{
	const size_t after_palette_pointers = 2
		+ ( data_get_main_palette_count() * 4 )
		+ ( data_get_overworld_palette_count() * 4 )
		+ 20;
	const uint32_t pointer = get_uint32_from_bytes( data.data, after_palette_pointers );
	return data_get_gfx_data( pointer, 512, 1024 );
}

size_t data_get_main_palette_count()
{
	return data.data[ 0 ];
}

unsigned char * data_get_main_palette_data()
{
	const size_t palette_count = data_get_main_palette_count();
	const size_t after_palette_name_pointers = 2 + palette_count * 4 + data_get_overworld_palette_count() * 4;
	const size_t palette_data_size = palette_count * 8;
	const size_t palette_length = 14;
	uint16_t * palette_data = calloc( palette_data_size, sizeof( uint16_t ) );
	uint32_t pointer = get_uint32_from_bytes( data.data, after_palette_name_pointers );
	for ( size_t i = 0; i < palette_count; ++i )
	{
		for ( size_t j = 0; j < 7; ++j )
		{
			uint16_t color = get_uint16_from_bytes( data.data, pointer + palette_length * i + j * 2 );
			palette_data[ 8 * i + j + 1 ] = color;
		}
	}
	return ( unsigned char * )( palette_data );
}

size_t data_get_overworld_palette_count()
{
	return data.data[ 1 ];
}

static void get_bits_from_byte( unsigned char byte, uint8_t * bits )
{
	for ( int i = 0; i < 8; i++ ) {
		bits[ i ] = ( byte >> ( 7-i ) ) & 1;
	}
}

static unsigned char * data_get_gfx_data( uint32_t pointer, size_t width, size_t height )
{
	const uint32_t block_gfx_compressed_len = get_uint32_from_bytes( data.data, pointer );
	size_t block_gfx_decompressed_len = ( size_t )( ceil( width * height * ( 3.0 / 8.0 ) ) );

	BrotliDecoderState * state = BrotliDecoderCreateInstance( NULL, NULL, NULL );
	unsigned char * decoded = ( unsigned char * )( malloc( block_gfx_decompressed_len) );
	BrotliDecoderResult result = BrotliDecoderDecompress( block_gfx_compressed_len, &data.data[ pointer + 4 ], &block_gfx_decompressed_len, decoded );
	if ( result != BROTLI_DECODER_RESULT_SUCCESS ) {
		printf( "Brotli decompression failed\n" );
		free( decoded );
		return NULL;
	}
	BrotliDecoderDestroyInstance( state );

	uint8_t total_bits[ width * height * 3 ];
	memset( total_bits, 0, block_gfx_decompressed_len );
	size_t total_bits_used = 0;
	unsigned char * pixels = ( unsigned char * )( malloc( width * height ) );
	memset( pixels, 0, width * height );
	uint8_t bits[ 10 ];
	memset( bits, 0, 10 );
	size_t pixels_used = 0;
	size_t bits_used = 0;
	size_t bits_index = 0;

	for ( size_t i = 0; i < block_gfx_decompressed_len; i++ ) {
		get_bits_from_byte( decoded[ i ], &bits[ bits_used ] );
		bits_used += 8;
		while ( bits_used >= 3 ) {
			total_bits[ total_bits_used++ ] = bits[ bits_index ];
			total_bits[ total_bits_used++ ] = bits[ bits_index+1 ];
			total_bits[ total_bits_used++ ] = bits[ bits_index+2 ];
			pixels[ pixels_used++ ] = ( bits[ bits_index++ ] << 2 ) | ( bits[ bits_index++ ] << 1 ) | bits[ bits_index++ ];
			bits_used -= 3;
		}
		for ( size_t j = 0; j < bits_used; j++ ) {
			bits[ j ] = bits[ bits_index++ ];
		}
		bits_index = 0;
	}

	if ( bits_used > 0 ) {
		printf( "Warning: %zu unused bits remaining after decoding\n", bits_used );
	}

	free( decoded );

	return pixels;
}

static float get_float_from_bytes( const unsigned char * data, size_t i )
{
	float value;
	const uint32_t as_uint = get_uint32_from_bytes( data, i );
	memcpy( &value, &as_uint, sizeof( float ) );
	return value;
}

static int16_t get_int16_from_bytes( const unsigned char * data, size_t i )
{
	return ( int16_t )( data[ i + 1 ] | ( data[ i ] << 8 ) );
}

static uint16_t get_uint16_from_bytes( const unsigned char * data, size_t i )
{
	return data[ i + 1 ] | ( data[ i ] << 8 );
}

static uint32_t get_uint32_from_bytes( const unsigned char * data, size_t i )
{
	return data[ i + 3 ] | ( data[ i + 2 ] << 8 ) | ( data[ i + 1 ] << 16 ) | ( data[ i ] << 24 );
}

static data_t open_file( const char * filename )
{
	data_t had = { 0, 0 };
	FILE * file = fopen( filename, "rb" );
	if ( ! file ) {
		perror( "Failed to open file" );
		return had;
	}
	fseek( file, 0, SEEK_END );
	long size = ftell( file );
	if ( size < 0 ) {
		perror( "Failed to determine file size" );
		fclose( file );
		return had;
	}
	char * buffer = malloc( size );
	if ( ! buffer ) {
		perror( "Failed to allocate memory" );
		fclose( file );
		return had;
	}
	fseek( file, 0, SEEK_SET );
	size_t bytesread = fread( buffer, 1, size, file );
	if ( bytesread < size ) {
		perror( "Failed to read file" );
		free( buffer );
		fclose( file );
		return had;
	}
	fclose( file );
	had.data = buffer;
	had.size = size;
	return had;
}
