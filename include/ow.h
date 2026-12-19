#ifndef OW_H
#define OW_H

#include "camera.h"
#include "engine.h"

typedef struct ow_player_t
{
    unsigned int animation_timer : 3;
    unsigned int animation_frame : 2;
    sprite_id_t gfx;
    float x;
    float y;
    float vx;
    float vy;
    float accx;
    float accy;
}
ow_player_t;

typedef struct ow_map_t
{
    uint16_t width;
    uint16_t height;
}
ow_map_t;

typedef struct ow_t
{
    ow_player_t player;
    ow_map_t map;
}
ow_t;

void ow_init( ow_t * overworld, camera_t * camera );
void ow_update( ow_t * overworld, camera_t * camera );

#endif // OW_H