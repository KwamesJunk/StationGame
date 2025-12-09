// Room (RM) Header
// Begun 2005/2/28
// Copyright Kwame Alexander

#ifndef ROOM_MODULE
#define ROOM_MODULE

#include "object3D.h"
#include "datastrc.h"

#define RM_MAX_FILES  20
#define RM_MAX_OBJECTS  30

void RM_Initialize (void);
void RM_Shutdown (void);
void RM_Draw (void);
void RM_Load (char *filename);
void RM_Reset (void);
int RM_Collision (float x, float y, float z);
int RM_Collision_Vertex (Vertex *v);
int RM_Collision_Volume (Volume *v);
#endif
