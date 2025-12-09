// Object3D (O3D) Module Header
// I don't really know how I'm going to do this
// September 20, 2004
// Copyright Kwame Alexander

#ifndef OBJECT3D_MODULE
#define OBJECT3D_MODULE

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allegro.h>
#include "datastrc.h"
#include "renderer.h"
#include "vector.h"

#define MAX_OBJECTS     100
#define O3D_Draw_V(o,v,p,y,r,s,e,f,fi,i) O3D_Draw(o,v.x,v.y,v.z,p,y,r,s,e,f,fi,i);

typedef struct Frame_type
{
    int frame;
    int duration;
} Frame, *Frame_ptr;

typedef struct Face_type
{
    Vertex **vertex; //*vertex[num_vertices]
    Vertex centre;
    int num_vertices;
    RGB colour;
    int type;
    Vertex normal;
    int *vertex_index;// index number of vertices pointed to
    int obj; // index to parent
    int texture;
    int *frame; //frame[num_frames]
    int num_frames;
    int u[3], v[3]; // u/v[num_vertices]
} Face, *Face_ptr;

typedef struct Obj3D_type
{
    Vertex *vertex;
    Vertex **mesh;
    int num_vertices;// [num_vertices]
    Face *face;// face[num_faces]
    int num_faces;
    Vertex *vertex_normal;//[num_vertices]
    RGB *vertex_colour;//[num_vertices]
    int num_meshes;
} Obj3D, *Obj3D_ptr;

static void destroy_Obj3D(Obj3D_ptr obj);
static Obj3D_ptr Load_3DG1(char *filename, int obj_num);
static Obj3D_ptr Load_Complex(char *filename, int obj_num);
static float Angle_Vertex(Vertex *u, Vertex *v);
static void Skip_Comment(FILE *fp, char indicator);
static void Interpolate_Mesh(int start, int end, float factor, int obj);
static void Recalculate_Face_Normals(int obj_num);// rename as Refresh_Object?

void O3D_Reset(void);
void O3D_Rotate(int obj, float pitch, float yaw, float roll);
int O3D_Load(char *filename);
void O3D_Draw(int obj, float x, float y, float z, float pitch, float yaw,
              float roll, int start, int end, float factor,
              int **frame_info, int info_length);
              //frame_info[polygon][frame]
void O3D_Draw_Scale (int obj_num, float x, float y, float z,
                float pitch, float yaw, float roll, int start, int end,
                float factor, int **frame_info, int info_length,
                float x_scale, float y_scale, float z_scale);
void O3D_Object_Save (int obj_num, char *filename);
void O3D_Scale_Model (int obj_num, float factor);
void O3D_Translate_Model (int obj_num, float x, float y, float z);
void O3D_Shutdown (void);
void O3D_Destroy (int obj_num);
void O3D_Initialize (void);
void O3D_Get_Centroid (int obj_num, Vertex *centroid);
#endif
