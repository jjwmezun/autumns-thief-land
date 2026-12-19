#ifndef MAT_3_H
#define MAT_3_H

typedef struct mat3
{
    float m[ 9 ];
}
mat3;

mat3 mat3_identity();
mat3 mat3_scale( mat3 m, float w, float h );
mat3 mat3_trans( mat3 m, float x, float y );

#endif // MAT_3_H