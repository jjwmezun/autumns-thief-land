#include "camera.h"

void camera_center_sprite
(
    camera_t * camera,
    float sx,
    float sy,
    float sw,
    float sh,
    float mw,
    float mh
)
{
    // Position camera so sprite is centered.
    camera->x = sx + sw * 0.5f - camera->w * 0.5f;
    camera->y = sy + sh * 0.5f - camera->h * 0.5f;

    // Keep camera in bounds.
    const float max_x = mw * 16.0f - camera->w;
    if ( camera->x > max_x )
    {
        camera->x = max_x;
    }
    else if ( camera->x < 0.0f )
    {
        camera->x = 0.0f;
    }

    const float max_y = mh * 16.0f - camera->h;
    if ( camera->y > max_y )
    {
        camera->y = max_y;
    }
    else if ( camera->y < 0.0f )
    {
        camera->y = 0.0f;
    }
}

void camera_follow_sprite
(
    camera_t * camera,
    float sx,
    float sy,
    float sw,
    float sh,
    float mw,
    float mh
)
{
    // If camera goes past 3/4 o’ the screen to the right, move it to follow the player.
	const float xdiff = ( sx + sw ) - ( camera->x + camera->w * 0.75f );
	if ( xdiff > 0.0f )
	{
		camera->x += xdiff;
        const float xdiff2 = ( camera->x + camera->w ) - mw * 16.0f;
        if ( xdiff2 > 0.0f )
        {
            camera->x -= xdiff2;
        }
	}
    // If the camera goes past 1/4 o’ the screen to the left, move it to follow the player.
    else
    {
        const float xdiff = ( sx ) - ( camera->x + camera->w * 0.25f );
        if ( xdiff < 0.0f )
        {
            camera->x += xdiff;
            if ( camera->x < 0.0f )
            {
                camera->x = 0.0f;
            }
        }
    }

    // If camera goes past 3/4 o’ the screen to the bottom, move it to follow the player.
    const float ydiff = ( sy ) - ( camera->y + camera->h * 0.75f );
    if ( ydiff > 0.0f )
    {
        camera->y += ydiff;
        const float ydiff2 = ( camera->y + camera->h ) - mh * 16.0f;
        if ( ydiff2 > 0.0f )
        {
            camera->y -= ydiff2;
        }
    }
    // If the camera goes past 1/4 o’ the screen to the top, move it to follow the player.
    else
    {
        const float ydiff = ( sy + sh ) - ( camera->y + camera->h * 0.25f );
        if ( ydiff < 0.0f )
        {
            camera->y += ydiff;
            if ( camera->y < 0.0f )
            {
                camera->y = 0.0f;
            }
        }
    }
}
