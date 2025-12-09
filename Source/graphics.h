// Graphics (GFX) Header
// I'm hiding the graphical sections of the API here
// Renderer will call on this extensively
// Copyright September 21, 2004
// Ha!  It's in good working condition! Sep. 25, 2004!

// Wrap V3D_f and then change every instance to a new name

#ifndef GRAPHICS_MODULE
#define GRAPHICS_MODULE

#include <math.h>
#include <string.h>
#include <allegro.h>
#include <alleggl.h>
#include "datastrc.h"
#include "vector.h"

#define MAX_IMAGES  50
#define RM_SOFTWARE  0
#define RM_OPENGL    1
#define GFX_PI 3.1415926535897932384626433832795
#define RAD_TO_DEG (180./GFX_PI)
#define YON_CLIP_MAX 30000.
void GFX_Initialize(void);
void GFX_Shutdown(void);
int GFX_Load_Image(char *filename);
void GFX_Destroy_Image(int pic_num);
void GFX_Blit_Image(int pic_num, int x, int y);
void GFX_Blit_to_Screen(int pic_num, int x, int y);
void GFX_Blit_Buffer(void);
void GFX_Clear_Buffer (void);
void GFX_Blit_Text(char *text, float x, float y, int r, int g, int b);
void GFX_Blit_Text_Screen(char *text, int x, int y, int r, int g, int b);
void GFX_Triangle_Flat(Vertex point[3], int r, int g, int b);
void GFX_Triangle_Gouraud(Vertex point[3], int r[3], int g[3], int b[3]);
void GFX_Triangle_Textured(Vertex point[3], int r, int g, int b,
                           int u[3], int v[3], int tex);
void GFX_Triangle_Flat3D(Vertex point[3], int r, int g, int b);
void GFX_Triangle_Gouraud3D(Vertex point[3], int r[3], int g[3], int b[3]);
void GFX_Triangle_Textured3D(Vertex point[3], int r, int g, int b,
                           int u[3], int v[3], int tex);
#endif
