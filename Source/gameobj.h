// Game Object (GO) Header
// Begun 2005/3/1
// Copyright Kwame Alexander

#ifndef GAME_OBJECT_MODULE
#define GAME_OBJECT_MODULE

#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "renderer.h"
#include "object3d.h"

#define GO_MAX_GAME_OBJECTS 50
#define GO_NOT_LAMP          0
#define GO_LAMP              1
#define GO_NOT_PASSABLE      0
#define GO_PASSABLE          1
#define GO_MAX_FILES        50
#define GO_MAX_CELS         20
#define GO_MAX_ANIM         20
#define GO_MAX_STATS        10
#define GO_NOT_LOOP          0
#define GO_LOOP              1

typedef struct Cel_Type
{
    int start_mesh, end_mesh;
    int num_steps;
    int num_polygon_frames;
    int **polygon_frame_info;
} Cel;

typedef struct Animation_Type
{
    char name[30];
    int loop; //GO_LOOP/GO_NOT_LOOP
    int repetitions[GO_MAX_CELS];
    int num_cels;
    Cel cel[GO_MAX_CELS];
    float step_size[GO_MAX_CELS];
    int start_frame[GO_MAX_CELS];
    int length; // total length of animation (for convenience)
} Animation;

typedef struct Game_Object_Type
{
    int type; // for identification puposes
    char name[20];
    int model;
    int behaviour;
    Animation anim[GO_MAX_ANIM];
    float x_offset, y_offset, z_offset;// for drawing puposes
    float pitch_offset, yaw_offset, roll_offset;// for drawing puposes
    float x_scale, y_scale, z_scale;
    float min_x, max_x, min_z, max_z;
    int passable; //0=no 1=yes
    int num_stats;
    int base_stat[GO_MAX_STATS];
    int lamp; // GO_LAMP or GO_NOT_LAMP
    RGB lamp_colour;
    float lamp_brightness;
    float lamp_radius;
    int num_anim;
    Vertex centroid;
    float radius;
    float mass;
    float elasticity;
} Game_Object;

void GO_Initialize (void);
void GO_Shutdown (void);
int GO_Load (char *filename);
void GO_Destroy (int go_num);
void GO_Draw (int go_num, float x, float y, float z,
              float pitch, float yaw, float roll,
              float x_scale, float y_scale, float z_scale,
              int framecounter, int anim);
int GO_Get_Behaviour (int go_num);
void GO_Get_Lamp (int go_num, RGB *colour, float *brightness,
                  float *radius);
int GO_Get_Num_Stats (int go_num);
void GO_Get_Centroid_Radius (int go_num, Vertex *centroid,
                             float *radius);
void GO_Get_Mass_Elasticity (int go_num, float *mass, float *elasticity);
#endif
