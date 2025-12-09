// Physics (PH) header
// Started 2005/03/27
// Just for fun!
// Copyright Kwame Alexander

#ifndef PHYSICS_MODULE
#define PHYSICS_MODULE

#include "room.h"
#include "datastrc.h"

#define PH_MAX_MATTER       200
#define PH_SECTION_SIZE    2000
#define PH_MAX_NODES         10

typedef struct Matter_type
{
    Vertex loc;
    Vertex vel;
    float mass;
    float elasticity;
    
    int collision[PH_MAX_NODES * 7];
    int num_collisions;
} Matter;

typedef struct Section_Type
{
    int node[PH_MAX_NODES];
} Section;

typedef struct Grid_Type
{
    Section ***section;
    int x_length, y_length, z_length;
    float x_offset, y_offset, z_offset;
} Grid;

void PH_Initialize (void);
void PH_Shutdown (void);
int PH_Create_Matter (float x, float y, float z,
                      float x_vel, float y_vel, float z_vel,
                      float mass, float elasticity);
int PH_Create_Matter_V (Vertex *location, Vertex *velocity,
                        float mass, float elasticity);
void PH_Destroy_Matter (int matter_num);
void PH_Update (void);
void PH_Get_Location (int m_num, float *x, float *y, float *z);
void PH_Set_Location (int m_num, float x, float y, float z);
void PH_Get_Veloctiy (int m_num, float *x, float *y, float *z);
void PH_Set_Velocity (int m_num, float x_vel, float y_vel, float z_vel);
void PH_Set_X_Velocity (int m_num, float x_vel);
void PH_Set_Y_Velocity (int m_num, float y_vel);
void PH_Set_Z_Velocity (int m_num, float z_vel);
void PH_Add_Velocity (int m_num, float x_vel, float y_vel, float z_vel);
void PH_Create_Universe (float min_x, float max_x,
                         float min_y, float max_y,
                         float min_z, float max_z);
void PH_Destroy_Universe (void);
void PH_Collision (int m_num, int list[PH_MAX_NODES * 7], int *num_nodes);
#endif
