#ifndef STATE_H
#define STATE_H

#include "camera.h"
#include "map.h"
#include "ow.h"
#include "sprite_system.h"

#define STATE_TITLE     0
#define STATE_LEVEL     1
#define STATE_OVERWORLD 2

typedef struct lv_state_t
{
    map_t map;
    sprite_system_t sprite_system;
} lv_state_t;

typedef struct letter_t
{
    unsigned int diry;
    int delay;
    float y;
    float accy;
    float vy;
    tile_id_t gfx;
} letter_t;

typedef struct title_state_t
{
    letter_t letters[ 17 ];
} title_state_t;

typedef struct state_t
{
    unsigned int type;
    union {
        lv_state_t level;
        title_state_t title;
        ow_t overworld;
    }
    data;
} state_t;

#endif // STATE_H

void state_change( unsigned int new_state );
void state_init_title( camera_t * camera );
void state_update( camera_t * camera );
