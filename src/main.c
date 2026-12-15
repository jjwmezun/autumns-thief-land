#include "config.h"
#include "data.h"
#include "engine.h"
#include "rand.h"
#include "state.h"
#include <stdio.h>

static unsigned int running = 1;
static float prev_ticks = 0.0f;
static float maxdt = 0.0f;
static float timecounts[ 1000 ] = { 0.0f };
static size_t timecount_index = 0;

int main()
{
	// Init game data.
	if ( data_load() != 0 )
	{
		fprintf( stderr, "Failed to load data.\n" );
		return 1;
	}

	// Init game engine.
	if ( engine_init( "Autumn’s Thief Land" ) != 0 )
	{
		fprintf( stderr, "Failed to initialize engine.\n" );
		return 1;
	}

	rand_init();

	camera_t camera = { 0.0f, 0.0f, WINDOW_WIDTH_PIXELS_F, WINDOW_HEIGHT_PIXELS_F };

	state_init_title( &camera );

	while ( running )
	{
		running = engine_loop();

		state_update( &camera );

		engine_render( &camera );

		const float ticks = engine_get_ticks();
		if ( timecount_index < 1000 )
		{
			timecounts[ timecount_index++ ] = ticks - prev_ticks;
		}
		if ( ticks - prev_ticks < 16.0f )
		{
			engine_sleep( 16 - ( ticks - prev_ticks ) );
		}
		prev_ticks = engine_get_ticks();
	}

	// Test lowest FPS.
	float maxtime = 0.0f;
	float totaltime = 0.0f;
	for ( size_t i = 0; i < timecount_index; ++i )
	{
		if ( timecounts[ i ] > maxtime )
		{
			maxtime = timecounts[ i ];
		}
		totaltime += timecounts[ i ];
	}
	float avgtime = totaltime / timecount_index;
	printf( "Max time: %.5f seconds.\n", maxtime / 60.0f );
	printf( "Avg time: %.5f seconds.\n", avgtime / 60.0f );

	engine_close();
	data_free();

	return 0;
}
