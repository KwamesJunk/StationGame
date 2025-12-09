// Renderer (RN) header
// Sep. 15, 2004
// Copyright Kwame Alexander

#ifndef RENDERER_MODULE
#define RENDERER_MODULE

#include <stdio.h>
#include <math.h>
#include <allegro.h>
#include "datastrc.h"
#include "graphics.h"
#include "vector.h"

// Only for use in this module
#define MAX_CAMERAS        10
//#define ANGLE(a)     255.*a/360.
//#define DEGREES(a)   360.*a/255.
#define MAX_POLYGONS 6000
#define MAX_LAMPS    20
#define FALLOFF_MIN  100.
#define FALLOFF_MAX  3000.
#define ATEX_DIST    200.

// Only for use in this module
#define PT_FLAT              0
#define PT_GOURAUD           1
#define PT_GOURAUD_FLAT      2
#define PT_TEX               3
#define PT_ATEX              4
#define PT_MASK              5
#define PT_WIREFRAME         6
#define PT_REFLECT           7
#define PT_TRANS             8
#define PT_REFRACT           9
#define PT_GLOW             10
#define PT_TEX_GLOW         11

// For use in any module
#define RN_NON_TRACKING      0
#define RN_TRACKING          1
#define RN_LAMP_OFF          0
#define RN_LAMP_ON           1
#define RN_AMBIENT          -1

#define RN_Lamp_Locate(l,x,y,z)      RN_Lamp_Set_Location(l,x,y,z)

typedef struct Camera_Type
{
    Vertex location;
    float pitch, yaw, roll; // direction
    Vector direction;
    Vertex *target;
    int tracking;
} Camera, *Camera_ptr;

typedef struct Lamp_Type
{
    Vertex location;
    float r, g, b;
    float brightness;
    int on;
    float radius;
} Lamp, *Lamp_ptr;

void RN_Initialize(void);
void RN_Shutdown(void);
void RN_Send_Polygon(Polygon_ *polygon);
void RN_Render(void);
//-------------Camera Section----------------------
int RN_Camera_Init(float x, float y, float z, float pitch, float yaw,
                   float roll, int tracking);
float RN_Camera_Get_X(int index);
float RN_Camera_Get_Y(int index);
float RN_Camera_Get_Z(int index);
float RN_Camera_Get_Pitch(int index);
float RN_Camera_Get_Yaw(int index);
float RN_Camera_Get_Roll(int index);
int RN_Camera_Get_Current(void);
void RN_Camera_Set_X(int index, float x);
void RN_Camera_Set_Y(int index, float y);
void RN_Camera_Set_Z(int index, float z);
void RN_Camera_Locate(int camera_num, float x, float y, float z);
void RN_Camera_Set_Pitch(int index, float pitch);
void RN_Camera_Set_Yaw(int index, float yaw);
void RN_Camera_Set_Roll(int index, float roll);
void RN_Camera_Aim(int camera_num, float pitch, float yaw, float roll);
void RN_Camera_Rotate(int index, float pitch, float yaw, float roll);
void RN_Camera_Translate(int index, float x, float y, float z);
void RN_Camera_Reset(void);
void RN_Camera_Tracking_Update(void);
void RN_Camera_Switch(int index);
void RN_Camera_Set_Target(int index, Vertex *target);
void RN_Camera_Get_Direction (int index, Vector *v);
//-------------Lamp Section------------------------
int RN_Lamp_Init(float x, float y, float z, int red, int green, int blue,
                 float brightness, float radius);
float RN_Lamp_Get_X(int index);
float RN_Lamp_Get_Y(int index);
float RN_Lamp_Get_Z(int index);
void RN_Lamp_Get_Location(int index, Vertex *location);
int RN_Lamp_Get_Red(int index);
int RN_Lamp_Get_Green(int index);
int RN_Lamp_Get_Blue(int index);
float RN_Lamp_Get_Brightness(int index);
int RN_Lamp_Get_Status(int index);//On/Off
void RN_Lamp_Set_Colour(int index, int r, int g, int b);
void RN_Lamp_Set_Brightness(int index, float brightness);
void RN_Lamp_Set_Location(int index, float x, float y, float z);
void RN_Lamp_Set_Status(int index, int status);//On/Off
void RN_Lamp_Translate(int index, float x, float y, float z);
void RN_Lamp_Adjust_Colour(int index, int r, int g, int b);
void RN_Lamp_Adjust_Brightness(int index, float bright);
void RN_Lamp_Status_Toggle(int index);
void RN_Lamp_Reset(void);
#endif
