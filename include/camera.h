#ifndef CAMERA_H
#define CAMERA_H

typedef struct camera_t
{
    float x;
    float y;
    float w;
    float h;
} camera_t;

void camera_center_sprite
(
    camera_t * camera,
    float sx,
    float sy,
    float sw,
    float sh,
    float mw,
    float mh
);

void camera_follow_sprite
(
    camera_t * camera,
    float sx,
    float sy,
    float sw,
    float sh,
    float mw,
    float mh
);

#endif // CAMERA_H