// Object (O3D) Module
// I don't really know how I'm going to do this
// September 20, 2004
// Copyright Kwame Alexander

#include "object3d.h"

static Obj3D_ptr object[MAX_OBJECTS];
static int used_object[MAX_OBJECTS];

static void
destroy_Obj3D (Obj3D_ptr obj)
{
    int v, f, a, m;

    free (obj->vertex);
    free (obj->vertex_colour);
    free (obj->vertex_normal);

    for (f = 0; f < obj->num_faces; f++) {
        free (obj->face[f].vertex);
        free (obj->face[f].vertex_index);

        if (obj->face[f].type == PT_TEX || obj->face[f].type == PT_ATEX ||
            obj->face[f].type == PT_MASK)
        {
            if (obj->face[f].num_frames > 1) {
                for (a = 0; a < obj->face[f].num_frames; a++) {
                    GFX_Destroy_Image(obj->face[f].frame[a]);
                }
                free (obj->face[f].frame);
            }
            else {
                GFX_Destroy_Image(obj->face[f].texture);
            }
        }
    }

    if (obj->num_meshes > 1) {
        for (m = 0; m < obj->num_meshes; m++) {
            free (obj->mesh[m]);
        }
        free (obj->mesh);
    }
    free (obj->face);
} // end destroy_Obj3D

void
O3D_Reset(void)
{
    int obj;
    
    for (obj = 0; obj < MAX_OBJECTS; obj++) {
        if (used_object[obj]) {
            destroy_Obj3D(object[obj]);
        }
    }
} // end O3D_Reset

void
O3D_Rotate (int obj_index, float pitch, float yaw, float roll)
{
    int v, f, msh;
    Obj3D_ptr obj;
    FILE *fp;

    /*fp = fopen("rotate.txt","wt");
    fprintf(fp, "obj_index=%d", obj_index);
    fclose(fp);*/
    
    obj = object[obj_index];

    // Vertices and vertex normals and meshes
    for (v = 0; v < obj->num_vertices; v++) {
        VM_Vector_Rotate(&obj->vertex[v], &obj->vertex[v], pitch, yaw, roll);
        VM_Vector_Rotate(&obj->vertex_normal[v], &obj->vertex_normal[v], pitch, yaw, roll);
        if (obj->num_meshes > 1) {
            for (msh = 0; msh < obj->num_meshes; msh++) {
                VM_Vector_Rotate(&obj->mesh[msh][v], &obj->mesh[msh][v], pitch, yaw, roll);
            }
        }
    }

    // Face normals and centres
    for (f = 0; f < obj->num_faces; f++) {
        VM_Vector_Rotate(&obj->face[f].normal, &obj->face[f].normal, pitch, yaw, roll);
        VM_Vector_Rotate(&obj->face[f].centre, &obj->face[f].centre, pitch, yaw, roll);
    }
} // end O3D_Rotate


int
O3D_Load (char *filename)
{
    int obj_num;
    char temp[20];
    FILE *fp;

    fp = fopen (filename, "rt");
    fscanf (fp, "%s", temp);
    fclose (fp);

    for (obj_num = 0; obj_num < MAX_OBJECTS; obj_num++) {
        if (!used_object[obj_num]) {
            break;
        }
    }
    
    if (obj_num == MAX_OBJECTS) {
        //Full
        return (-1);
    }
    used_object[obj_num] = 1;

    if (!strcmp (temp, "3DG1")) {
        object[obj_num] = Load_3DG1 (filename, obj_num);
    }
    else {
        object[obj_num] = Load_Complex (filename, obj_num);
    }
    
    if (object[obj_num] == NULL) {
        used_object[obj_num] = 0;
        return (-1);// failure
    }
    
    
    return (obj_num);
} // end O3D_Load

static Obj3D_ptr
Load_3DG1 (char *filename, int obj_num)
{

    int v, f, num_v, num_f, temp_i, r, g, b, i, non_planar, j;
    int temp_idx[10], x, ff;
    long colour;
    float temp_f, red, green, blue;
    char temp[40];
    FILE *fp,*fp2;
    Obj3D_ptr obj;
    Vertex uu, vv, *tempv[10];

    obj = (Obj3D_ptr)malloc (sizeof (Obj3D));

    fp = fopen (filename, "rt");

    fscanf (fp, "%s", temp);//Filetype
    fscanf (fp, "%d", &obj->num_vertices);
    num_v = obj->num_vertices;
    obj->num_meshes = 1;

    obj->vertex = (Vertex *)malloc (num_v * sizeof (Vertex) + 1);

    for (v = 0; v < num_v; v++) {

        fscanf (fp, "%f", &obj->vertex[v].x);
        fscanf (fp, "%f", &obj->vertex[v].y);
        fscanf (fp, "%f", &obj->vertex[v].z);

    }

    // count faces
    num_f = 0;
    do {
        fscanf (fp, "%s", temp);
        if (temp[0] == '#') {
            break;
        }
        else {
            num_v = atoi(temp);
        }
        /*sprintf (temp,"%d: num_v=%d vertices=", num_f, num_v);
        GU_Filecheck("vindex.txt", temp);*/
        for (v = 0; v < num_v; v++) {
            fscanf (fp, "%d", &temp_i);
            /*sprintf(temp, "%d ", temp_i);
            GU_Filecheck("vindex.txt", temp);*/
        }
        if (num_v > 3) {
            num_f += (num_v - 3);
        }

        fscanf (fp, "%x", &temp_i);
        /*sprintf(temp, "colour=%x\n", temp_i);
        GU_Filecheck("vindex.txt", temp);*/
        ++num_f;

    } while (!feof(fp));

    obj->num_faces = num_f;
    obj->face = (Face *)malloc (num_f * sizeof (Face));
    obj->vertex_normal = (Vertex *)malloc (obj->num_vertices *
                                          sizeof (Vertex));
    obj->vertex_colour = (RGB *)malloc (obj->num_vertices *
                                        sizeof (RGB));
    // Return to beginning
    fseek (fp, SEEK_SET, 0);

    // Advance to faces
    fscanf (fp, "%s", temp);
    fscanf (fp, "%d", &temp_i);
    for (v = 0; v < obj->num_vertices; v++) {
        fscanf (fp, "%f", &temp_f);
        fscanf (fp, "%f", &temp_f);
        fscanf (fp, "%f", &temp_f);
    }

    // Get face info
    for (f = 0; f < obj->num_faces; f++) {
        fscanf (fp, "%d", &num_v);

        // for normals
        for (v = 0; v < num_v; v++) {
            fscanf (fp, "%d", &temp_i);
            temp_idx[v] = temp_i;
        }
        
        // Set colour
        fscanf (fp, "%x", &colour);

        colour = colour >> 8;

        b = colour >> 16;
        colour -= (b << 16);
        g = colour >> 8;
        colour -= (g << 8);
        r = colour;

        // Apply vertices to faces
        // make two triangles from non-planar quad
        //if (num_v == 3) {
        for (x = 0; x <= num_v - 3; x++) {
            ff = f + x;
            // Normal planar polygon
            obj->face[ff].vertex = (Vertex **)malloc (3 * sizeof (Vertex *) + 1);
            obj->face[ff].vertex_index = (int *)malloc (3 * sizeof (int) + 1);

            obj->face[ff].vertex[0] = &obj->vertex[temp_idx[0]];
            obj->face[ff].vertex_index[0] = temp_idx[0];
            obj->face[ff].vertex[1] = &obj->vertex[temp_idx[1 + x]];
            obj->face[ff].vertex_index[1] = temp_idx[1 + x];
            obj->face[ff].vertex[2] = &obj->vertex[temp_idx[2 + x]];
            obj->face[ff].vertex_index[2] = temp_idx[2 + x];

            obj->face[ff].num_vertices = 3;
            obj->face[ff].obj = obj_num;
            
            obj->face[ff].colour.r = r;
            obj->face[ff].colour.g = g;
            obj->face[ff].colour.b = b;
            obj->face[ff].type = PT_GOURAUD;
        }
        
        f += (num_v - 3);

    }// end for f

    fclose (fp);
    
    // Find centres and make face normals
    for (f = 0; f < obj->num_faces; f++) {
        obj->face[f].centre.x = obj->face[f].centre.y = obj->face[f].centre.z = 0.;

        for (v = 0; v < 3; v++) {
            obj->face[f].centre.x += obj->face[f].vertex[v]->x;
            obj->face[f].centre.y += obj->face[f].vertex[v]->y;
            obj->face[f].centre.z += obj->face[f].vertex[v]->z;
        }

        obj->face[f].centre.x /= 3;
        obj->face[f].centre.y /= 3;
        obj->face[f].centre.z /= 3;
        
        VM_Vector_Create (obj->face[f].vertex[1],
                          obj->face[f].vertex[0], &uu);
        VM_Vector_Create (obj->face[f].vertex[2],
                          obj->face[f].vertex[0], &vv);
        VM_Cross_Product (&uu, &vv, &obj->face[f].normal);
        normalize_vector_f (&obj->face[f].normal.x,
                            &obj->face[f].normal.y,
                            &obj->face[f].normal.z);
    }

    ff=1;
    
    // Generate vertex colours and make vertex normals
    for (v = 0; v < obj->num_vertices; v++) {//vertices
        red = 0.;
        green = 0.;
        blue = 0.;
        obj->vertex_normal[v].x = 0.;
        obj->vertex_normal[v].y = 0.;
        obj->vertex_normal[v].z = 0.;
        temp_i = 0;
        for (f = 0; f < obj->num_faces; f++) {//faces
            for (i = 0; i < 3; i++) {//face vertices
                 if (obj->face[f].vertex_index[i] == v) {
                    /*if (v == 0 && ff) {
                        sprintf(temp,"r:%d g:%d b:%d face:%d num_faces:%d num_vertices:%d",
                                obj->face[f].colour.r,
                                obj->face[f].colour.g,
                                obj->face[f].colour.b, f, obj->num_faces, obj->num_vertices);
                        GU_Filecheck("vindex.txt", temp);
                        ff = 0;
                    }*/
                    
                    // colour
                    red += (float)obj->face[f].colour.r;
                    green += (float)obj->face[f].colour.g;
                    blue += (float)obj->face[f].colour.b;
                    ++temp_i;

                    //normal
                    obj->vertex_normal[v].x += obj->face[f].normal.x;
                    obj->vertex_normal[v].y += obj->face[f].normal.y;
                    obj->vertex_normal[v].z += obj->face[f].normal.z;
                } // end if
            } // end for i

        }// end for f
        normalize_vector_f (&obj->vertex_normal[v].x,
                            &obj->vertex_normal[v].y,
                            &obj->vertex_normal[v].z);
        if (temp_i == 0) { // Avoid div-by-0
            obj->vertex_colour[v].r = 0;
            obj->vertex_colour[v].g = 0;
            obj->vertex_colour[v].b = 255;
        }//endif
        else {
            red /= temp_i;
            green /= temp_i;
            blue /= temp_i;
            
            if (red > 255.) {
                red = 255.;
            }
            if (green > 255.) {
                green = 255.;
            }
            if (blue > 255.) {
                blue = 255.;
            }
            obj->vertex_colour[v].r = (unsigned char)red;
            obj->vertex_colour[v].g = (unsigned char)green;
            obj->vertex_colour[v].b = (unsigned char)blue;
               
        }
    } // end for v

    return (obj);
}//end Load_3DG1

static Obj3D_ptr
Load_Complex (char *filename, int obj_num)
{

    int v, f, num_v, num_f, temp_i, r, g, b, i, num_m, m;
    int temp_idx[10], num_meshes, vcol_generate, num_these_faces;
    int temp_u[10], temp_v[10], x, new_faces, num_frames;
    long colour;
    float temp_f, red, green, blue;
    char temp[200], face_type[20], tex_file[20][20];
    FILE *fp,*fp2;
    fpos_t faces_pos;
    Obj3D_ptr obj;
    Vertex uu, vv, *tempv[10], centroid;
    Face *face;
    PALETTE pal;

    obj = (Obj3D_ptr)malloc (sizeof (Obj3D));

    fp = fopen (filename, "rt");

    Skip_Comment (fp, '#');
    fscanf (fp, "%s", temp);// Filetype

    Skip_Comment (fp, '#');
    fscanf (fp, "%s", temp); // Handling of vertex colours

    if (temp[0] == 'G' || temp[0] == 'g') { // 'G' is for generate!
        vcol_generate = 1;
    }
    else {
        vcol_generate = 0;
    }

    Skip_Comment (fp, '#');
    fscanf (fp, "%d", &obj->num_meshes); // Num meshes
    num_m = obj->num_meshes;

    Skip_Comment (fp, '#');
    fscanf (fp, "%d", &obj->num_vertices); // Num vertices
    num_v = obj->num_vertices;


    obj->vertex = (Vertex *)malloc ((num_v+1) * sizeof (Vertex));
    obj->vertex_colour = (RGB *)malloc ((num_v+1) * sizeof (RGB));
    obj->vertex_normal = (Vertex *)malloc ((num_v+1) * sizeof (Vertex));

    if (num_m > 1) {
        obj->mesh = (Vertex **)malloc (num_m * sizeof (Vertex *));

        for (m = 0; m < num_m; m++) {
            obj->mesh[m] = (Vertex *)malloc ((num_v+1) * sizeof (Vertex));
            for (v = 0; v < num_v; v++) {
                Skip_Comment (fp, '#');
                fscanf (fp, "%f", &obj->mesh[m][v].x);
                fscanf (fp, "%f", &obj->mesh[m][v].y);
                fscanf (fp, "%f", &obj->mesh[m][v].z);

                // temp[0] == 'X' is a *major* kludge!
                if (!vcol_generate && (m == 0 || temp[0] == 'X')) {
                    fscanf (fp, "%d", &obj->vertex_colour[v].r);
                    fscanf (fp, "%d", &obj->vertex_colour[v].g);
                    fscanf (fp, "%d", &obj->vertex_colour[v].b);
                }
            }// end for v
        }// end for m

        for (v = 0; v < num_v; v++) {
            obj->vertex[v].x = obj->mesh[0][v].x;
            obj->vertex[v].y = obj->mesh[0][v].y;
            obj->vertex[v].z = obj->mesh[0][v].z;
        }
    }// end if num_m > 1
    else {
        for (v = 0; v < num_v; v++) {
            Skip_Comment (fp, '#');
            fscanf (fp, "%f", &obj->vertex[v].x);
            fscanf (fp, "%f", &obj->vertex[v].y);
            fscanf (fp, "%f", &obj->vertex[v].z);

            if (!vcol_generate) {
                fscanf (fp, "%d", &obj->vertex_colour[v].r);
                fscanf (fp, "%d", &obj->vertex_colour[v].g);
                fscanf (fp, "%d", &obj->vertex_colour[v].b);
            }
        }
    }

    // count faces
    num_f = 0;
    // Save fileposition for easy return to faces
    fgetpos (fp, &faces_pos);
    do {
        Skip_Comment (fp, '#');
        fscanf (fp, "%s", face_type); // Face type

        if (!strcasecmp (face_type, "done")) {
            break;
        }
        
        Skip_Comment (fp, '#');
        fscanf (fp, "%d", &num_these_faces); // Num faces of that type

        for (f = 0; f < num_these_faces; f++) {
            Skip_Comment (fp, '#');
            fscanf (fp, "%d", &num_v); // Num vertices in face

            for (v = 0; v < num_v; v++) {
                fscanf (fp, "%d", &temp_i);
                tempv[v] = &obj->vertex[temp_i]; // The vertices
            }
            if (num_v > 3) { // higher-order polygon (faces will be added)
                num_f += (num_v - 3);
            }


            // Attributes for each face type
            if (!strcasecmp (face_type, "FLAT") ||
                !strcasecmp (face_type, "GFLAT") ||
                !strcasecmp (face_type, "GOURAUD") ||
                !strcasecmp (face_type, "GLOW"))
            {
                for (i = 0; i < 3; i++) {
                    fscanf (fp, "%d", &tempv); // RGB Colour
                }
            }
            else if (!strcasecmp (face_type, "TEXTURE") ||
                     !strcasecmp (face_type, "TEX_GLOW"))
            {
                fscanf (fp, "%s", temp); // Filename
                for (v = 0; v < num_v; v++) {
                    fscanf (fp, "%d", &temp_i);// u
                    fscanf (fp, "%d", &temp_i);// v
                }
            }
            else if (!strcasecmp (face_type, "ANIMATION") ||
                     !strcasecmp (face_type, "ANIMATION_GLOW"))
            {
                fscanf (fp, "%d", &temp_i); // Animation frames
                for (x = 0; x < temp_i; x++) {
                    fscanf (fp, "%s", temp); // Filenames
                }
                for (v = 0; v < num_v; v++) {
                    fscanf (fp, "%d", &temp_i);// u
                    fscanf (fp, "%d", &temp_i);// v
                }
            }
            ++num_f;
        }
        Skip_Comment (fp, '#');
    } while (!feof(fp));

    obj->num_faces = num_f;
    obj->face = (Face *)malloc ((num_f+1) * sizeof (Face));

    // Return to beginning of face info
    fsetpos (fp, &faces_pos);

    // Get face info
    for (f = 0; f < obj->num_faces; f++) {

        Skip_Comment (fp, '#');
        fscanf (fp, "%s", face_type);
        Skip_Comment (fp, '#');
        fscanf (fp, "%d", &num_these_faces);

        for (i = 0; i < num_these_faces; i++) {

            Skip_Comment (fp, '#');
            fscanf (fp, "%d", &num_v);

            // Get vertices and indices
            for (v = 0; v < num_v; v++) {
                fscanf (fp, "%d", &temp_i);
                tempv[v] = &obj->vertex[temp_i];
                temp_idx[v] = temp_i;
            }

            // Attributes for each face type
            if (!strcasecmp (face_type, "FLAT")) {
                fscanf (fp, "%d", &r);
                fscanf (fp, "%d", &g);
                fscanf (fp, "%d", &b);
                obj->face[f+i].type = PT_FLAT;
            }
            else if (!strcasecmp (face_type, "GFLAT")) {
                fscanf (fp, "%d", &r);
                fscanf (fp, "%d", &g);
                fscanf (fp, "%d", &b);
                obj->face[f+i].type = PT_GOURAUD_FLAT;
            }
            else if (!strcasecmp (face_type, "GOURAUD")) {
                fscanf (fp, "%d", &r);
                fscanf (fp, "%d", &g);
                fscanf (fp, "%d", &b);
                obj->face[f+i].type = PT_GOURAUD;
            }
            else if (!strcasecmp (face_type, "GLOW")) {
                fscanf (fp, "%d", &r);
                fscanf (fp, "%d", &g);
                fscanf (fp, "%d", &b);
                obj->face[f+i].type = PT_GLOW;
            }
            else if (!strcasecmp (face_type, "TEX_GLOW")) {
                fscanf (fp, "%s", temp); // Filename

                for (v = 0; v < num_v; v++) {
                    fscanf (fp, "%d", &temp_u[v]);// u
                    fscanf (fp, "%d", &temp_v[v]);// v
                }
                obj->face[f+i].type = PT_TEX_GLOW;
            }
            else if (!strcasecmp (face_type, "TEXTURE")) {
                fscanf (fp, "%s", temp); // Filename

                for (v = 0; v < num_v; v++) {
                    fscanf (fp, "%d", &temp_u[v]);// u
                    fscanf (fp, "%d", &temp_v[v]);// v
                }

                obj->face[f+i].type = PT_TEX;
            }
            else if (!strcasecmp (face_type, "ANIMATION") ||
                     !strcasecmp (face_type, "ANIMATION_GLOW"))
            {
                // Doing everything in here
                // Somewhat kludgy
                face = &obj->face[f+i];
                fscanf (fp, "%d", &num_frames); // Animation frames
                obj->face[f+i].num_frames = num_frames;
                obj->face[f+i].frame = (int *)malloc (sizeof (int) * obj->face[f+i].num_frames);

                // Load frames
                for (x = 0; x < num_frames; x++) {
                    fscanf (fp, "%s", tex_file[x]);
                    obj->face[f+i].frame[x] = GFX_Load_Image(tex_file[x]);
                }

                // Load (u,v) (only one (u,v) for each face)
                for (v = 0; v < num_v; v++) {
                    fscanf (fp, "%d", &temp_u[v]);// u
                    fscanf (fp, "%d", &temp_v[v]);// v
                    //] = obj->face[f+i].u[v];
                    // = obj->face[f+i].v[v];
                }

                Skip_Comment (fp, '#');

                obj->face[f+i].texture = obj->face[f+i].frame[0];

                if (!strcasecmp (face_type, "ANIMATION")) {
                    obj->face[f+i].type = PT_ANIMATION;
                }
                else {
                    obj->face[f+i].type = PT_ANIM_GLOW;
                }
            }
            else {
                        //fprintf (fp2, "%s",face_type);
                        fclose(fp);
                return (NULL);
            }

            // Apply vertices to faces (and create new faces as necessary)
            for (x = 0; x < num_v - 2; x++) {
                face = &obj->face[f+i];
                face->vertex = (Vertex **)malloc (3 * sizeof (Vertex *) + 1);
                // Why 4?  I don't know.  3 doesn't work.
                face->vertex_index = (int *)malloc (4 * sizeof (int) + 1);
                face->vertex[0] = tempv[0];
                face->vertex[1] = tempv[x + 1];
                face->vertex[2] = tempv[x + 2];
                face->vertex_index[0] = temp_idx[0];
                face->vertex_index[1] = temp_idx[x + 1];
                face->vertex_index[2] = temp_idx[x + 2];
                face->num_vertices = 3;
                face->obj = obj_num;

                // Keep face types the same
                if (x > 0) {
                    face->type = obj->face[f+i-1].type;
                    face->centre.x = obj->face[f+i-1].centre.x;
                    face->centre.y = obj->face[f+i-1].centre.y;
                    face->centre.z = obj->face[f+i-1].centre.z;
                }
                else {
                    // Same centres
                    face->centre.x = 0.;
                    face->centre.y = 0.;
                    face->centre.z = 0.;
                    for (v = 0; v < num_v; v++) {
                        face->centre.x += tempv[v]->x;
                        face->centre.y += tempv[v]->y;
                        face->centre.z += tempv[v]->z;
                    }
                    face->centre.x /= (float)num_v;
                    face->centre.y /= (float)num_v;
                    face->centre.z /= (float)num_v;
                }

                if (face->type == PT_TEX||
                    face->type == PT_TEX_GLOW)
                {
                    face->texture = GFX_Load_Image(temp);
                    face->u[0] = temp_u[0];
                    face->u[1] = temp_u[x + 1];
                    face->u[2] = temp_u[x + 2];
                    face->v[0] = temp_v[0];
                    face->v[1] = temp_v[x + 1];
                    face->v[2] = temp_v[x + 2];
                    face->colour.r = face->colour.g = face->colour.b = 0;
                    face->num_frames = 1;
                }


                if (face->type == PT_FLAT ||
                    face->type == PT_GFLAT ||
                    face->type == PT_GOURAUD ||
                    face->type == PT_GLOW)
                {
                    face->colour.r = r;
                    face->colour.g = g;
                    face->colour.b = b;
                }

                if (face->type == PT_ANIMATION ||
                    face->type == PT_ANIM_GLOW)
                {
                    face->u[0] = temp_u[0];
                    face->u[1] = temp_u[x + 1];
                    face->u[2] = temp_u[x + 2];
                    face->v[0] = temp_v[0];
                    face->v[1] = temp_v[x + 1];
                    face->v[2] = temp_v[x + 2];

                    // Copy information from previous broken face
                    if (x > 0) {
                        face->num_frames = obj->face[f+i-1].num_frames;
                        face->frame = (int *)malloc (sizeof (int) * face->num_frames);

                        for (r = 0; r < face->num_frames; r++) {
                            face->frame[r] = GFX_Load_Image(tex_file[r]);
                        }
                        face->colour.r = face->colour.g = face->colour.b = 0;
                        face->texture = face->frame[0];
                    }
                }

                ++f;
            }// end for x

            new_faces = num_v - 3;
            f -= (new_faces + 1); // return to original value

            f += new_faces;  // This could be done better
        } // end for i
        f = f + i - 1;//correction for i
    }// end for f

    for (f = 0; f < obj->num_faces; f++) {
        if (obj->face[f].type == PT_ANIMATION){
            obj->face[f].type = PT_TEX;
        }
        if (obj->face[f].type == PT_ANIM_GLOW){
            obj->face[f].type = PT_TEX_GLOW;
        }
        VM_Vector_Create (obj->face[f].vertex[1],
                               obj->face[f].vertex[0], &uu);
        VM_Vector_Create (obj->face[f].vertex[2],
                               obj->face[f].vertex[0], &vv);
        VM_Cross_Product(&uu, &vv, &obj->face[f].normal);
        normalize_vector_f (&obj->face[f].normal.x,
                            &obj->face[f].normal.y,
                            &obj->face[f].normal.z);
    }

    // Find centres
/*    for (f = 0; f < obj->num_faces; f++) {
        obj->face[f].centre.x = obj->face[f].centre.y = obj->face[f].centre.z = 0.;

        for (v = 0; v < 3; v++) {
            obj->face[f].centre.x += obj->face[f].vertex[v]->x;
            obj->face[f].centre.y += obj->face[f].vertex[v]->y;
            obj->face[f].centre.z += obj->face[f].vertex[v]->z;
        }

        obj->face[f].centre.x /= 3.;
        obj->face[f].centre.y /= 3.;
        obj->face[f].centre.z /= 3.;
    }*/

    // Generate vertex colours and make vertex normals


    /*//Neat effect.  Remember it!
    centroid.x = centroid.y = centroid.z = 0;
    for (v = 0; v < obj->num_vertices; v++){
        centroid.x += obj->vertex[v].x;
        centroid.y += obj->vertex[v].y;
        centroid.z += obj->vertex[v].z;
    }
    centroid.x /= obj->num_vertices;
    centroid.y /= obj->num_vertices;
    centroid.z /= obj->num_vertices;
    
    for (v = 0; v < obj->num_vertices; v++) {
        VM_Vector_Create(&obj->vertex[v], &centroid, &obj->vertex_normal[v]);
        normalize_vector_f(&obj->vertex_normal[v].x,
                         &obj->vertex_normal[v].y,
                         &obj->vertex_normal[v].z);
    }*/
        
    for (v = 0; v < obj->num_vertices; v++) {//vertices
        red = 0.;
        green = 0.;
        blue = 0.;
        obj->vertex_normal[v].x = 0.;
        obj->vertex_normal[v].y = 0.;
        obj->vertex_normal[v].z = 0.;
        temp_i = 0;
        for (f = 0; f < obj->num_faces; f++) {//faces
            for (i = 0; i < 3; i++) {//face vertices
                 if (obj->face[f].vertex_index[i] == v) {
                    if (vcol_generate) {
                        // colour
                        red += (float)obj->face[f].colour.r;
                        green += (float)obj->face[f].colour.g;
                        blue += (float)obj->face[f].colour.b;
                    }
                    ++temp_i;

                    //normal
                    obj->vertex_normal[v].x += obj->face[f].normal.x;
                    obj->vertex_normal[v].y += obj->face[f].normal.y;
                    obj->vertex_normal[v].z += obj->face[f].normal.z;
                } // end if
            } // end for i

        }// end for f

        normalize_vector_f (&obj->vertex_normal[v].x,
                            &obj->vertex_normal[v].y,
                            &obj->vertex_normal[v].z);

        if (vcol_generate) {
            if (temp_i == 0) { // Avoid div-by-0
                obj->vertex_colour[v].r = 0;
                obj->vertex_colour[v].g = 0;
                obj->vertex_colour[v].b = 0;
            }//endif
            else {
                obj->vertex_colour[v].r = //rand () % 256;
                   (unsigned char)(red / (float)temp_i);
                obj->vertex_colour[v].g = //rand () % 256;
                   (unsigned char)(green / (float)temp_i);
                obj->vertex_colour[v].b = //rand () % 256;
                   (unsigned char)(blue / (float)temp_i);
            }
        }
    } // end for v
    
    fclose (fp);

//    fclose (fp2);
    return (obj);
}//end Load_Complex

static float
Angle_Vertex (Vertex *u, Vertex *v)
{
    float dp, v_len, u_len, ret_val;

    dp = VM_Dot_Product(u, v);
    u_len = vector_length_f (u->x, u->y, u->z);
    v_len = vector_length_f (v->x, v->y, v->z);
    ret_val = acos (dp / (u_len * v_len)) * 180 / 3.14159;

    return (ret_val);
} // end Angle_Vertex


static void
Skip_Comment (FILE *fp, char indicator)
{
    char test, temp[200];

    test = fgetc (fp);

    while ((test == indicator || test == '\n') &&
           test != EOF)
    {
        fseek (fp, -1, SEEK_CUR);
        fgets (temp, 199, fp);
        test = fgetc (fp);
    }

    if (test != EOF) {
        fseek (fp, -1, SEEK_CUR);
    }

} // end Check_Comment


void
O3D_Draw (int obj_num, float x, float y, float z,
          float pitch, float yaw, float roll, int start, int end,
          float factor, int **frame_info, int info_length)
{
    int v, f, num_v, num_f, ff;
    Face_ptr face;
    Vertex *vertex, *vertex_normal, uu, vv, temp1, temp2;
    Polygon_ polygon;
    Obj3D *obj;
    FILE *fp;

    static int flag = 0, max=0;

    obj = object[obj_num];
    num_v = obj->num_vertices;
    num_f = obj->num_faces;
    vertex = (Vertex *)malloc (num_v * sizeof (Vertex));
    vertex_normal = (Vertex *)malloc (num_v * sizeof (Vertex));

    Interpolate_Mesh (start, end, factor, obj_num);


    // transfer
    for (v = 0; v < num_v; v++) {
        vertex[v].x = obj->vertex[v].x;
        vertex[v].y = obj->vertex[v].y;
        vertex[v].z = obj->vertex[v].z;
        vertex_normal[v].x = obj->vertex_normal[v].x;
        vertex_normal[v].y = obj->vertex_normal[v].y;
        vertex_normal[v].z = obj->vertex_normal[v].z;
    }

    // rotate and translate here
    for (v = 0; v < num_v; v++) {
        if (pitch != 0. || yaw != 0. || roll != 0.) {
            VM_Vector_Rotate(&vertex[v], &vertex[v], pitch, yaw, roll);
            VM_Vector_Rotate(&vertex_normal[v], &vertex_normal[v], pitch, yaw, roll);
        }
        vertex[v].x += x;
        vertex[v].y += y;
        vertex[v].z += z;
    }


    // Copy face information to list
    for (f = 0; f < num_f; f++) {
        for (v = 0; v < 3; v++) {
            //vertex
            polygon.vertex[v] =
                vertex[obj->face[f].vertex_index[v]];

            //vertex normal
            polygon.vertex_normal[v] =
                vertex_normal[obj->face[f].vertex_index[v]];

            polygon.u[v] = obj->face[f].u[v];//u
            polygon.v[v] = obj->face[f].v[v];//v
            polygon.vertex_colour[v] =
                obj->vertex_colour[obj->face[f].vertex_index[v]];//colour
        }

        polygon.colour = obj->face[f].colour;
        polygon.type = obj->face[f].type;

        // Generate face normals
        VM_Vector_Rotate(&obj->face[f].normal, &temp1, pitch, yaw, roll);
        /*temp1 = polygon.vertex[1];
        temp2 = polygon.vertex[0];
        VM_Vector_Create (&temp1, &temp2, &uu);
        temp1 = polygon.vertex[2];
        temp2 = polygon.vertex[0];
        VM_Vector_Create (&temp1, &temp2, &vv);
        temp1 = polygon.normal;
        VM_Cross_Product(&uu, &vv, &temp1);*/
        polygon.normal = temp1;
        /*normalize_vector_f (&polygon.normal.x,
                            &polygon.normal.y,
                            &polygon.normal.z);*/

        // Generate centres
        VM_Vector_Rotate(&obj->face[f].centre, &temp1, pitch, yaw, roll);
        polygon.centre.x = temp1.x + x;
        polygon.centre.y = temp1.y + y;
        polygon.centre.z = temp1.z + z;
/*        for (v = 0; v < 3; v++) {
            polygon.centre.x +=
                polygon.vertex[v].x;
            polygon.centre.y +=
                polygon.vertex[v].y;
            polygon.centre.z +=
                polygon.vertex[v].z;
        }
        polygon.centre.x /= 3.;
        polygon.centre.y /= 3.;
        polygon.centre.z /= 3.;*/
        
        // Texture
        for (ff = 0; ff < info_length; ff++) {
            if (f == frame_info[ff][0]) {
                polygon.texture = obj->face[f].frame[frame_info[ff][1]];
                break;
            }
        }
        // if not anim
        if (ff == info_length) {
            polygon.texture = obj->face[f].texture;
        }

        RN_Send_Polygon(&polygon);
    }// end for faces

    free (vertex);
    free (vertex_normal);
} // end O3D_Draw


void
O3D_Draw_Scale (int obj_num, float x, float y, float z,
                float pitch, float yaw, float roll, int start, int end,
                float factor, int **frame_info, int info_length,
                float x_scale, float y_scale, float z_scale)
{
    int v, f, num_v, num_f, ff;
    Face_ptr face;
    Vertex *vertex, *vertex_normal, uu, vv, temp1, temp2;
    Polygon_ polygon;
    Obj3D *obj;
    FILE *fp;

    static int flag = 0, max;

    obj = object[obj_num];
    num_v = obj->num_vertices;
    num_f = obj->num_faces;
    vertex = (Vertex *)malloc (num_v * sizeof (Vertex));
    vertex_normal = (Vertex *)malloc (num_v * sizeof (Vertex));


    Interpolate_Mesh (start, end, factor, obj_num);

    // transfer
    for (v = 0; v < num_v; v++) {
        vertex[v] = obj->vertex[v];
        vertex_normal[v] = obj->vertex_normal[v];
    }

    // scale, rotate and translate (in this order)
    for (v = 0; v < num_v; v++) {
        vertex[v].x *= x_scale;// Maybe speed this up with some ifs
        vertex[v].y *= y_scale;
        vertex[v].z *= z_scale;
        VM_Vector_Rotate(&vertex[v], &vertex[v], pitch, yaw, roll);
        VM_Vector_Rotate(&vertex_normal[v], &vertex_normal[v], pitch, yaw, roll);
        vertex[v].x += x;
        vertex[v].y += y;
        vertex[v].z += z;
    }


    // Copy face information to list
    for (f = 0; f < num_f; f++) {
        for (v = 0; v < 3; v++) {
            //vertex
            polygon.vertex[v] =
                vertex[obj->face[f].vertex_index[v]];

            //vertex normal
            polygon.vertex_normal[v] =
                vertex_normal[obj->face[f].vertex_index[v]];

            polygon.u[v] = obj->face[f].u[v];//u
            polygon.v[v] = obj->face[f].v[v];//v
            polygon.vertex_colour[v] =
                obj->vertex_colour[obj->face[f].vertex_index[v]];//colour
        }

        polygon.colour = obj->face[f].colour;
        polygon.type = obj->face[f].type;

        // Generate face normals
        VM_Vector_Rotate(&obj->face[f].normal, &temp1, pitch, yaw, roll);
        /*temp1 = polygon.vertex[1];
        temp2 = polygon.vertex[0];
        VM_Vector_Create (&temp1, &temp2, &uu);
        temp1 = polygon.vertex[2];
        temp2 = polygon.vertex[0];
        VM_Vector_Create (&temp1, &temp2, &vv);
        temp1 = polygon.normal;
        VM_Cross_Product(&uu, &vv, &temp1);*/
        polygon.normal = temp1;
        /*normalize_vector_f (&polygon.normal.x,
                            &polygon.normal.y,
                            &polygon.normal.z);*/

        // Generate centres
        VM_Vector_Rotate(&obj->face[f].centre, &temp1, pitch, yaw, roll);
        polygon.centre.x = temp1.x + x;
        polygon.centre.y = temp1.y + y;
        polygon.centre.z = temp1.z + z;
        /*for (v = 0; v < 3; v++) {
            polygon.centre.x +=
                polygon.vertex[v].x;
            polygon.centre.y +=
                polygon.vertex[v].y;
            polygon.centre.z +=
                polygon.vertex[v].z;
        }
        polygon.centre.x /= 3.;
        polygon.centre.y /= 3.;
        polygon.centre.z /= 3.;*/

        // Texture
        for (ff = 0; ff < info_length; ff++) {
            if (f == frame_info[ff][0]) {
                polygon.texture = obj->face[f].frame[frame_info[ff][1]];
                break;
            }
        }
        // if not anim
        if (ff == info_length) {
            polygon.texture = obj->face[f].texture;
        }

        RN_Send_Polygon(&polygon);
    }// end for faces

    free (vertex);
    free (vertex_normal);
} // end O3D_Draw_Scale


void // float must be [0, 1] or strange/fun things will happen
Interpolate_Mesh (int start, int end, float factor, int obj_num)
{
    int v, num_v;
    Obj3D_ptr obj;

    if (object[obj_num]->num_meshes == 1) {
        return;
    }

    obj = object[obj_num];
    num_v = obj->num_vertices;

    for (v = 0; v < num_v; v++) {
        obj->vertex[v].x = obj->mesh[start][v].x * (1. - factor) +
                           obj->mesh[end][v].x * factor;
        obj->vertex[v].y = obj->mesh[start][v].y * (1. - factor) +
                           obj->mesh[end][v].y * factor;
        obj->vertex[v].z = obj->mesh[start][v].z * (1. - factor) +
                           obj->mesh[end][v].z * factor;
    }
    Recalculate_Face_Normals (obj_num);
} // end Interpolate_Mesh

static void
Recalculate_Face_Normals (int obj_num)
{
    int f;
    Obj3D_ptr obj;
    Vertex uu, vv;

    obj = object[obj_num];

    for (f = 0; f < obj->num_faces; f++) {
        VM_Vector_Create (obj->face[f].vertex[1],
                     obj->face[f].vertex[0], &uu);
        VM_Vector_Create (obj->face[f].vertex[2],
                     obj->face[f].vertex[0], &vv);
        VM_Cross_Product (&uu, &vv, &obj->face[f].normal);
        normalize_vector_f (&obj->face[f].normal.x,
                            &obj->face[f].normal.y,
                            &obj->face[f].normal.z);
    }

} // end Recalculate_Face_Normals

void // Just for PT_FLAT for now
O3D_Object_Save (int obj_num, char *filename)
{
    int v, f, m, num_flat, num_gouraud, num_gflat, num_tex;
    FILE *fp;
    Obj3D_ptr obj;
    
    obj = object[obj_num];
    
    fp = fopen (filename, "wt");
    
    fprintf(fp, "Kwame\nVertexColours\n#Number of meshes\n%d\n", obj->num_meshes);
    fprintf(fp, "#Number of vertices\n%d\n", obj->num_vertices);
    
    if (obj->num_meshes == 1) {
        for (v = 0; v < obj->num_vertices; v++) {
            fprintf(fp, "%.1f %.1f %.1f   ", obj->vertex[v].x,
                    obj->vertex[v].y, obj->vertex[v].z);
            fprintf(fp, "%d %d %d\n", obj->vertex_colour[v].r,
                    obj->vertex_colour[v].g, obj->vertex_colour[v].b);
        }
    }
    else {
        for (m = 0; m < obj->num_meshes; m++) {
            fprintf(fp, "#Mesh #%d  %d\n", m, obj->num_meshes);
            for (v = 0; v < obj->num_vertices; v++) {
                fprintf (fp, "%.1f %.1f %.1f", obj->mesh[m][v].x,
                         obj->mesh[m][v].y, obj->mesh[m][v].z);
                if (m == 0) {
                    fprintf (fp, "   %d %d %d", obj->vertex_colour[v].r,
                    obj->vertex_colour[v].g, obj->vertex_colour[v].b);
                }
                fprintf (fp, "\n");
            }
        }
    }
    
    // Faces (Only PT_FLAT, and PT_GOURAUD now)
    num_flat = obj->num_faces;
    num_gouraud = obj->num_faces;
    
    if (obj->face[0].type == PT_FLAT) {
        fprintf (fp, "FLAT\n%d", num_flat);
    }
    else {
        fprintf (fp, "GOURAUD\n%d", num_gouraud);
    }
    
    for (f = 0; f < num_gouraud; f++) {
        fprintf(fp, "\n3  ");
        for (v = 0; v < 3; v++) {
            fprintf (fp, "%d   ", obj->face[f].vertex_index[v]);
        }
        fprintf (fp, "%d %d %d", obj->face[f].colour.r,
                 obj->face[f].colour.g, obj->face[f].colour.b);
    }
    fclose (fp);
} // end O3D_Object_Save

void
O3D_Scale_Model (int obj_num, float factor)
{
    int v, m;
    Obj3D_ptr obj;
    
    obj = object[obj_num];
    
    for (v = 0; v < obj->num_vertices; v++) {
            obj->vertex[v].x *= factor;
            obj->vertex[v].y *= factor;
            obj->vertex[v].z *= factor;
    }
            
    if (obj->num_meshes > 1) {
        for (m = 0; m < obj->num_meshes; m++) {
            for (v = 0; v < obj->num_vertices; v++) {
                obj->mesh[m][v].x *= factor;
                obj->mesh[m][v].y *= factor;
                obj->mesh[m][v].z *= factor;
            }
        }
    }
} // end O3D_Scale_Model

void
O3D_Destroy (int obj_num)
{
    destroy_Obj3D (object[obj_num]);
    used_object[obj_num] = 0;
}// end O3D_Destroy

void
O3D_Shutdown (void)
{
    O3D_Reset();
}// end O3D_Shutdown

void
O3D_Initialize (void)
{
    int i;
    
    for (i = 0; i < MAX_OBJECTS; i++) {
        used_object[i] = 0;
    }
}// end O3D_Initialize

void
O3D_Translate_Model (int obj_num, float x, float y, float z)
{
    int v, m;
    Obj3D *obj;
    
    obj = object[obj_num];
    
    for (v = 0; v < obj->num_vertices; v++) {
        obj->vertex[v].x += x;
        obj->vertex[v].y += y;
        obj->vertex[v].z += z;
        
        if (obj->num_meshes > 1) {
            for (m = 0; m < obj->num_meshes; m++) {
                obj->mesh[m][v].x += x;
                obj->mesh[m][v].y += y;
                obj->mesh[m][v].z += z;
            }
        }
    }
}// end O3D_Translate_Model

void
O3D_Get_Centroid (int obj_num, Vertex *centroid)
{
    int i;
    Obj3D *obj;
    
    obj = object[obj_num];
    
    centroid->x = 0.;
    centroid->y = 0.;
    centroid->z = 0.;
    
    for (i = 0; i < obj->num_vertices; i++) {
        centroid->x += obj->vertex[i].x;
        centroid->y += obj->vertex[i].y;
        centroid->z += obj->vertex[i].z;
    }
    
    centroid->x /= obj->num_vertices;
    centroid->y /= obj->num_vertices;
    centroid->z /= obj->num_vertices;
}// end O3D_Get_Centroid
