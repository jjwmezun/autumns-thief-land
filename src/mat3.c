#include "mat3.h"

mat3 mat3_identity()
{
    mat3 m;
    m.m[ 0 ] = 1.0f; m.m[ 1 ] = 0.0f; m.m[ 2 ] = 0.0f;
    m.m[ 3 ] = 0.0f; m.m[ 4 ] = 1.0f; m.m[ 5 ] = 0.0f;
    m.m[ 6 ] = 0.0f; m.m[ 7 ] = 0.0f; m.m[ 8 ] = 1.0f;
    return m;
}

mat3 mat3_scale( mat3 m, float w, float h )
{
    m.m[ 0 ] = w;
    m.m[ 4 ] = h;
    return m;
}

mat3 mat3_trans( mat3 m, float x, float y )
{
    m.m[ 2 ] = x;
    m.m[ 5 ] = y;
    return m;
}
