// Avatar (AV) Header
// Begun 2005/3/11
// Copyright Kwame Alexander

#ifndef AVATAR_MODULE
#define AVATAR_MODULE

#include <stdlib.h>
#include <time.h>
#include "gameobj.h"
#include "room.h"
#include "vector.h"
#include "physics.h"

#define AV_MAX_AVATARS          50
#define AV_MAX_FILES            20

#define AV_FILENAME              0
#define AV_NUM_AVATARS           1
#define AV_X_SCALE               2
#define AV_Y_SCALE               3
#define AV_Z_SCALE               4
#define AV_STATS                 5
#define AV_LAMP                  6
#define AV_START_AREA            7
#define AV_RANDOM_STATS          8
#define AV_NEXT                  9
#define AV_DONE                 10
#define AV_NO_SUCH_COMMAND      11
#define AV_ORIENTATION          12
#define AV_RANDOM_ORIENTATION   13
#define AV_START_AREA_SEQ       14

#define AV_MAX_START_AREAS      10
#define AV_LAMP_OFF              0
#define AV_LAMP_ON               1

// Avatars are in-game instances of Game Objects
typedef struct Avatar_Type
{
    float x, y, z;
    float pitch, yaw, roll;
    int game_object;
    int state;
    int stat[GO_MAX_STATS];
    long framecounter;
    int current_anim;
    int lamp; // lamp #
    Vector direction;
    float x_scale, y_scale, z_scale;
    int visible;
    int matter;
} Avatar;

typedef struct Loader_Type
{
    char filename[30];
    int num_avatars;
    float x_scale_min, x_scale_max;
    float y_scale_min, y_scale_max;
    float z_scale_min, z_scale_max;
    int x_scale_step, y_scale_step, z_scale_step;
    int num_stats;
    int lamp;
    int num_areas;
    float x_area_min[AV_MAX_START_AREAS], x_area_max[AV_MAX_START_AREAS];
    float y_area_min[AV_MAX_START_AREAS], y_area_max[AV_MAX_START_AREAS];
    float z_area_min[AV_MAX_START_AREAS], z_area_max[AV_MAX_START_AREAS];
    int stat_min[GO_MAX_STATS], stat_max[GO_MAX_STATS];
    float pitch, yaw, roll;
} Loader;
    
void AV_Initialize (void);
void AV_Shutdown (void);
void AV_Load (char *filename);
void AV_Draw (int av_num);
void AV_Draw_All (void);
void AV_Reset (void);
void AV_Update (void);
int AV_Init (float x, float y, float z,
             float pitch, float yaw, float roll,
             char *go_file, int initial_state,
             int num_stats, int stat[GO_MAX_STATS],
             float x_scale, float y_scale, float z_scale);
void AV_Translate (int av_num, float x, float y, float z);
void AV_Rotate (int av_num, float pitch, float yaw, float roll);
void AV_Set_Animation (int av_num, int animation);
void AV_Set_Visibility (int av_num, int visible);
void AV_Get_Location_Pointers (int av_num, int *x, int *y, int *z);
void AV_Get_Location (int av_num, Vertex *location);
#endif
