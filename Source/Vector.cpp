// Vector Math (VM) Module
// Started September 25, 2004
// Copyright Kwame Alexander
// This will be particularly difficult

#include "vector.h"

static float sine[3601], cosine[3601], tangent[3601];

void
VM_Initialize (void)
{
    int i;
    
    for (i = 0; i < 3601; i++) {
        sine[i] = (float)sin(i/10. * 3.14159 / 180.);
        cosine[i] = (float)cos(i/10. * 3.14159 / 180.);
        tangent[i] = (float)tan(i/10. * 3.14159 / 180.);
    }
} // end VM_Initialize

float
VM_Dot_Product(Vector *u, Vector *v)
{
    return (u->x * v->x + u->y * v->y + u->z * v->z);
} // end VM_Dot_Product

void
VM_Cross_Product(Vector *u, Vector *v, Vector *r)
{
    cross_product_f (u->x, u->y, u->z, v->x, v->y, v->z,
                     &r->x, &r->y, &r->z);
} // end VM_Cross_Product

void
VM_Vector_Rotate(Vector *v, Vector *r,
                 float pitchh, float yaww, float rolll)
{
    float x, y, z, x0, y0, z0;
    int pitch, yaw, roll;
    FILE *fp;
    

    pitch = (int)(-pitchh * 10.) % 3600;
    yaw = (int)(yaww * 10.) % 3600;
    roll = (int)(-rolll * 10.) % 3600;
    
    if (pitch < 0) {
        pitch += 3600;
    }
    if (yaw < 0) {
        yaw += 3600;
    }
    if (roll < 0) {
        roll += 3600;
    }
    
    if (pitch < 0 || yaw < 0 || roll < 0 ||
        pitch >= 3600 || yaw >= 3600 || roll >= 3600)
    {
        fp = fopen("rotate.txt", "wt");
        fprintf(fp, "p = %d y = %d r = %d", pitch, yaw, roll);
        fclose(fp);
        allegro_exit();
    }
    
/*    // roll
    x0 = v->x * cosine[roll] - v->y * sine[roll];
    y0 = v->x * sine[roll] + v->y * cosine[roll];
    z0 = v->z;
    
    // pitch
    x = x0;
    y = y0 * cosine[pitch] - z0 * sine[pitch];
    z = y0 * sine[pitch] + z0 * cosine[pitch];
    
    // yaw
    r->x = z * sine[yaw] + x * cosine[yaw];
    r->y = y;
    r->z = z * cosine[yaw] - x * sine[yaw];*/
    
    // yaw
    x0 = v->z * sine[yaw] + v->x * cosine[yaw];
    y0 = v->y;
    z0 = v->z * cosine[yaw] - v->x * sine[yaw];

    // pitch
    x = x0;
    y = y0 * cosine[pitch] - z0 * sine[pitch];
    z = y0 * sine[pitch] + z0 * cosine[pitch];

    // roll
    r->x = x * cosine[roll] - y * sine[roll];
    r->y = x * sine[roll] + y * cosine[roll];
    r->z = z;
} // end VM_Vector_Rotate

void
VM_Vector_Reverse(Vector *v, Vector *r)
{
    r->x = -v->x;
    r->y = -v->y;
    r->z = -v->z;
} // end VM_Vector_Reverse

void
VM_Vector_Add(Vector *v, Vector *u, Vector *r)
{
    r->x = v->x + u->x;
    r->y = v->y + u->y;
    r->z = v->z + u->z;
} // end VM_Vector_Add

void
VM_Vector_Normalize(Vector *v, Vector *r)
{
    r->x = v->x;
    r->y = v->y;
    r->z = v->z;
    normalize_vector_f (&r->x, &r->y, &r->z);
} // end VM_Vector_Normalize

float
VM_Vector_Length(Vector *v)
{
    return(vector_length_f(v->x, v->y, v->z));
} // end VM_Vector_Length

float
VM_Distance (Vertex *a, Vertex *b)
{
    return (vector_length_f(a->x - b->x, a->y - b->y, a->z - b->z));
}// end VM_Distance

void
VM_Vector_Create (Vertex *tip, Vertex *tail, Vector *result)
{
    result->x = tip->x - tail->x;
    result->y = tip->y - tail->y;
    result->z = tip->z - tail->z;
} // end VM_Vector_Create


void
VM_Vector_Scale(Vector *v, float factor, Vector *r)
{
    r->x = v->x * factor;
    r->y = v->y * factor;
    r->z = v->z * factor;
} // end VM_Vector_Scale
/*
Subtraction
*/
