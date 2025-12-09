// Data type header
// Temporary
// Only until approprate modules are created
// Sep.15, 2004
// Copyright Kwame Alexander

#ifndef DATA_STRUCT_HEADER
#define DATA_STRUCT_HEADER

#include <allegro.h>
#include "vector.h"

#define SCR_WIDTH    640
#define SCR_HEIGHT   480
#define MAX_POLYGONS_OBJ 1500


#define PT_GFLAT     PT_GOURAUD_FLAT
#define PT_ANIMATION -320
#define PT_ANIM_GLOW -321


typedef struct RGB_f_Type
{
    float r;
    float g;
    float b;
} RGB_f;

typedef struct Polygon_type
{
    Vertex vertex[3];
    Vertex centre;
    RGB colour;
    int type;
    Vector normal;
    int texture;
    int u[3], v[3]; // texture coordinates
    Vector vertex_normal[3];
    RGB vertex_colour[3];
} Polygon_, *Polygon_ptr;

typedef struct Volume_Type
{
    float min_x, max_x;
    float min_y, max_y;
    float min_z, max_z;
} Volume;

void GU_Filecheck (char *filename, char *comment);
void GU_Exit_Program (void);
#endif
