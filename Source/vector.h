// Vector Math (VM) Header
// Started September 25, 2004
// Copyright Kwame Alexander
// This will be particularly difficult

#ifndef VECTOR_MATH_MODULE
#define VECTOR_MATH_MODULE

#include <math.h>
#include <allegro.h>

typedef struct Vector_type
{
    float x;
    float y;
    float z;
} Vector, Vertex;

void VM_Initialize(void);
float VM_Dot_Product(Vector *u, Vector *v);
void VM_Cross_Product(Vector *u, Vector *v, Vector *r);
void VM_Vector_Rotate(Vector *v, Vector *r,
                      float pitch, float yaw, float roll);
void VM_Vector_Reverse(Vector *v, Vector *r);
void VM_Vector_Add(Vector *v, Vector *u, Vector *r);
void VM_Vector_Normalize(Vector *v, Vector *r);
float VM_Vector_Length(Vector *v);
float VM_Distance (Vertex *a, Vertex *b);
void VM_Vector_Create(Vertex *tip, Vertex *tail, Vertex *result);
void VM_Vector_Scale(Vector *v, float factor, Vector *r);
#endif
