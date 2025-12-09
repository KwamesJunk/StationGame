// Room Module (RM)
// Begun 2005/2/28
// Copyright Kwame Alexander

#include "room.h"

static int object[RM_MAX_OBJECTS], num_objects, num_volumes;
static int start[RM_MAX_OBJECTS], end[RM_MAX_OBJECTS];
static int obj_list[RM_MAX_OBJECTS];
static float interp[RM_MAX_OBJECTS];
static char file_list[RM_MAX_FILES][30];
static Volume unpassable[20];
static Vertex obj_loc[RM_MAX_OBJECTS], obj_orient[RM_MAX_OBJECTS];

void
RM_Initialize (void)
{
    int i;
    
    for (i = 0; i < RM_MAX_FILES; i++) {
        strcpy (file_list[i], "");
    }
    for (i = 0; i < RM_MAX_OBJECTS; i++) {
        obj_list[i] = -1;
    }
    
}// end RM_Initialize

void
RM_Shutdown (void)
{
}// end RM_Shutdown

void
RM_Load (char *filename)
{
    int i, j;
    char obj_file[50];
    FILE *fp;

    fp = fopen(filename, "rt");
    
    fscanf(fp,"%d",&num_objects);
    for (i = 0; i < num_objects; i++) {
        fscanf (fp, "%s", obj_file);
        fscanf (fp, "%f", &obj_loc[i].x);
        fscanf (fp, "%f", &obj_loc[i].y);
        fscanf (fp, "%f", &obj_loc[i].z);
        fscanf (fp, "%f", &obj_orient[i].x);
        fscanf (fp, "%f", &obj_orient[i].y);
        fscanf (fp, "%f", &obj_orient[i].z);
        fscanf (fp, "%d", &start[i]);
        fscanf (fp, "%d", &end[i]);
        fscanf (fp, "%f", &interp[i]);
        
        for (j = 0; j < RM_MAX_FILES; j++) {
            if (!strcasecmp(file_list[j], obj_file)) {
                break;
            }
        }
        
        if (j == RM_MAX_FILES) {
            for (j = 0; j < RM_MAX_FILES; j++) {
                if (obj_list[j] == -1) {
                    break;
                }
            }
            if (j == RM_MAX_FILES) {
                GU_Filecheck("","Room->RM_Load: File list is full");
                GU_Exit_Program ();
            }
            strcpy (file_list[j], obj_file);
            obj_list[j] = O3D_Load(obj_file);// New file
            object[i] = j;
        }
        else {
            object[i] = j;
        }

    }
    fscanf(fp,"%d",&num_volumes);
    
    for (i = 0; i < num_volumes; i++) {
        fscanf(fp,"%s", obj_file);// comment
        fscanf(fp,"%f", &unpassable[i].min_x);
        fscanf(fp,"%f", &unpassable[i].max_x);
        fscanf(fp,"%f", &unpassable[i].min_y);
        fscanf(fp,"%f", &unpassable[i].max_y);
        fscanf(fp,"%f", &unpassable[i].min_z);
        fscanf(fp,"%f", &unpassable[i].max_z);
    }
    
    fclose(fp);
}// end RM_Load

int
RM_Collision (float x, float y, float z)
{
    int i, collision = 0;
    Volume *u;
    char temp[30];


    for (i = 0; i < num_volumes; i++) {
        u = &unpassable[i];
        if (x <= u->max_x && x >= u->min_x) {
            if (y <= u->max_y && y >= u->min_y) {
                if (z <= u->max_z && z >= u->min_z) {
                    collision = 1;
                    break;
                }
            }
        }
    }
    return (collision);
}// end RM_Collision

int
RM_Collision_Vertex (Vertex *v)
{
    int i, collision = 0;
    Volume *u;

    for (i = 0; i < num_volumes; i++) {
        u = &unpassable[i];

        if (v->x <= u->max_x && v->x >= u->min_x) {
            if (v->y <= u->max_y && v->y >= u->min_y) {
                if (v->z <= u->max_z && v->z >= u->min_z) {
                    collision = 1;
                    break;
                }
            }
        }
    }
    return (collision);
}// end RM_Collision_Vertex

int
RM_Collision_Volume (Volume *v)
{
    int i, collision = 0;
    Volume *u;
    
    for (i = 0; i < num_volumes; i++) {
        u = &unpassable[i];
        
        if (v->min_x <= u->max_x && v->max_x >= u->min_x) {
            if (v->min_y <= u->max_y && v->max_y >= u->min_y) {
                if (v->min_z <= u->max_z && v->max_z >= u->min_z) {
                    collision = 1;
                    break;
                }
            }
        }
    }
    return (collision);
}// end RM_Collision_Volume

void
RM_Draw (void)
{
    int i;
    static int flag = 1;
    
    for (i = 0; i < num_objects; i++) {
        O3D_Draw(obj_list[object[i]],
                 obj_loc[i].x,obj_loc[i].y,obj_loc[i].z,
                 obj_orient[i].x,obj_orient[i].y,obj_orient[i].z,
                 0, 0, 0., NULL, 0);
    }
}// end RM_Draw
