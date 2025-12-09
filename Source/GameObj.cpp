// Game Object (GO) Module
// Begun 2005/3/1
// Copyright Kwame Alexander

#include "gameobj.h"

static int Filename_to_Num (char *filename);
static int Load_Model (char *filename);
static void Load_Animation (char *filename, Animation *anim);
static void Calculate_Animation (Animation *anim, int frame_count,
                                 int *start_mesh, int *end_mesh,
                                 float *interpolation,
                                 int *curr_cel, int *info_length);
static int model_list[GO_MAX_FILES];
static int used[GO_MAX_GAME_OBJECTS];
static char file_list[GO_MAX_FILES][30];
static Game_Object *game_obj[GO_MAX_GAME_OBJECTS];


void
GO_Initialize (void)
{
    int i;
    FILE *fp;


    for (i = 0; i < GO_MAX_GAME_OBJECTS; i++) {
        used[i] = 0;
    }
    
    for (i = 0; i < GO_MAX_FILES; i++) {
        strcpy (file_list[i], "");
        model_list[i] = -1;
    }
    
}// end GO_Initialize

void
GO_Shutdown (void)
{
    int i;
    
    for (i = 0; i < GO_MAX_GAME_OBJECTS; i++) {
        GO_Destroy(i);
    }
}// end GO_Shutdown

int
GO_Load (char *filename)
{
    int a[3], go_num, i;
    float b;
    char temp[50];
    FILE *fp;
    Game_Object *obj;
    
    // Check for empty spot in Game Object list
    for (go_num = 0; go_num < GO_MAX_GAME_OBJECTS; go_num++) {
        if (!used[go_num]) {
            break;
        }
    }

    if (go_num == GO_MAX_GAME_OBJECTS) {
        // full
        return (-1);
    }

    game_obj[go_num] = (Game_Object *)malloc(sizeof(Game_Object)+1);
    obj = game_obj[go_num];
    used[go_num] = 1;

    fp = fopen(filename, "rt");

    fscanf(fp, "%s", temp);
    obj->model = Load_Model (temp);
    O3D_Get_Centroid (model_list[obj->model], &obj->centroid);
    obj->radius = 150.;
    
    fscanf (fp, "%f", &obj->x_offset);
    fscanf (fp, "%f", &obj->y_offset);
    fscanf (fp, "%f", &obj->z_offset);
    fscanf (fp, "%f", &obj->pitch_offset);
    fscanf (fp, "%f", &obj->yaw_offset);
    fscanf (fp, "%f", &obj->roll_offset);
    fscanf (fp, "%s", temp);
    if (!strcasecmp (temp, "passable")) {
        obj->passable = GO_PASSABLE;
    }
    else {
        obj->passable = GO_NOT_PASSABLE;
    }
    fscanf (fp, "%f", &obj->min_x);
    fscanf (fp, "%f", &obj->max_x);
    fscanf (fp, "%f", &obj->min_z);
    fscanf (fp, "%f", &obj->max_z);
    fscanf (fp, "%d", &obj->behaviour);
    fscanf (fp, "%s", temp);//type
    //obj->type = Type_to_Num (temp);
    obj->type = 0;
    fscanf (fp, "%s", temp);
    if (!strcasecmp(temp, "lamp")) {
        obj->lamp = GO_LAMP;
        fscanf (fp, "%d", &obj->lamp_colour.r);
        fscanf (fp, "%d", &obj->lamp_colour.g);
        fscanf (fp, "%d", &obj->lamp_colour.b);
        fscanf (fp, "%f", &obj->lamp_brightness);
        fscanf (fp, "%f", &obj->lamp_radius);
    }
    else {
        obj->lamp = GO_NOT_LAMP;
    }


    // Animation file
    fscanf (fp, "%d", &obj->num_anim);
    for (i = 0; i < obj->num_anim; i++) {
        fscanf (fp, "%s", temp);
        Load_Animation (temp, &obj->anim[i]);
    }
    
    // Scale (for fat and thin people)
    fscanf (fp, "%f", &obj->x_scale);
    fscanf (fp, "%f", &obj->y_scale);
    fscanf (fp, "%f", &obj->z_scale);

    // Mass and Elasticity (For Physics)
    fscanf (fp, "%s", temp);
    fscanf (fp, "%f", &obj->mass);
    fscanf (fp, "%s", temp);
    fscanf (fp, "%f", &obj->elasticity);
    
    // Forgot base stats!  Also, make them float!


    // finished
    fclose (fp);

/*    fp = fopen("go_check.txt","wt");
    fprintf (fp,"Model#: %d\nBehaviour: %d\n%s", obj->model,
                  obj->behaviour, file_list[0]);
    fclose(fp);*/

    return (go_num);
}// end GO_Load


void
GO_Destroy (int go_num)
{
    int i, a, c, p;
    Game_Object *obj;

    if (used[go_num]) {
        obj = game_obj[go_num];
        for (i = 0; i < GO_MAX_GAME_OBJECTS; i++) {
            if (used[i]) {
                if (obj->model == game_obj[i]->model &&
                    i != go_num)
                {
                    break;
                }
            }
        }

        if (i == GO_MAX_GAME_OBJECTS) {
            O3D_Destroy (model_list[obj->model]);
            model_list[obj->model] = -1;
            strcpy (file_list[obj->model], "");
        }
        used[go_num] = 0;
        
        // destroy polygon animations
        for (a = 0; a < obj->num_anim; a++) {
            for (c = 0; c < obj->anim[a].num_cels; c++) {
                for (p = 0; p < obj->anim[a].cel[c].num_polygon_frames; p++) {
                    free (obj->anim[a].cel[c].polygon_frame_info[p]);
                }
                free (obj->anim[a].cel[c].polygon_frame_info);
            }
        }
        free(game_obj[go_num]);
    }
}// end GO_Destroy


void
GO_Draw (int go_num, float x, float y, float z,
         float pitch, float yaw, float roll,
         float x_scale, float y_scale, float z_scale,
         int framecounter, int anim)
{
    int start, end, curr_cel, info_length, i;
    float interp;
    Game_Object *obj;
    char temp[50];
    
    if (used[go_num]) {
        obj = game_obj[go_num];

        if (obj->num_anim) {
            Calculate_Animation (&obj->anim[anim], framecounter, &start, &end, &interp,
                             &curr_cel, &info_length);
            O3D_Draw_Scale(model_list[obj->model],
                 x + obj->x_offset, y + obj->y_offset, z + obj->z_offset,
                 pitch + obj->pitch_offset, yaw + obj->yaw_offset,
                 roll + obj->roll_offset,
                 start,end,interp,
                 obj->anim[anim].cel[curr_cel].polygon_frame_info,info_length,
                 obj->x_scale*x_scale, obj->y_scale*y_scale,
                 obj->z_scale*z_scale);

        }
        else {
            start = end = info_length = 0;
            interp = 0.;
//            frame_info = NULL;

            O3D_Draw_Scale(model_list[obj->model],
                     x + obj->x_offset, y + obj->y_offset, z + obj->z_offset,
                     pitch + obj->pitch_offset, yaw + obj->yaw_offset,
                     roll + obj->roll_offset,
                     0,0,0.,NULL,0,
                     obj->x_scale*x_scale, obj->y_scale*y_scale,
                     obj->z_scale*z_scale);
        }

        /*O3D_Draw (model_list[obj->model],
                 x + obj->x_offset, y + obj->y_offset, z + obj->z_offset,
                 pitch + obj->pitch_offset, yaw + obj->yaw_offset,
                 roll + obj->roll_offset,
                 0,0,0.,NULL,0);*/
    }
}// end GO_Draw


static int
Filename_to_Num (char *filename)
{
    int i;

    for (i = 0; i < GO_MAX_FILES; i++) {
        if (!strcasecmp(file_list[i], filename)) {
            break;
        }
    }

    if (i < GO_MAX_FILES) {
        return (i);
    }
    else {
        return (-1);
    }
}// end Filename_to_Num

static int
Load_Model (char *filename)
{
    int empty_spot;
    
    if (Filename_to_Num(filename) == -1) {
        empty_spot = Filename_to_Num("");
        if (empty_spot == -1) {
            //no more room
            return (-1);
        }
        strcpy(file_list[empty_spot], filename);
        model_list[empty_spot] = O3D_Load(filename);
        return (empty_spot);
    }
    //else {
        return (Filename_to_Num(filename));
    //}
}// end Load_Model

int
GO_Get_Behaviour (int go_num)
{
    if (used[go_num]) {
        return (game_obj[go_num]->behaviour);
    }
}// end GO_Get_Behaviour

void
GO_Get_Lamp (int go_num, RGB *colour, float *brightness,
             float *radius)
{
    Game_Object *obj;

    obj = game_obj[go_num];
    
    if (obj->lamp == GO_LAMP) {
        *brightness = obj->lamp_brightness;
        colour->r = obj->lamp_colour.r;
        colour->g = obj->lamp_colour.g;
        colour->b = obj->lamp_colour.b;
        *radius = obj->lamp_radius;
    }
    else {
        *brightness = -1.;
        colour->r = colour->g = colour->b = 0;
        *radius = -1.;
    }
}// end GO_Get_Lamp

int
GO_Get_Num_Stats (int go_num)
{
    return (game_obj[go_num]->num_stats);
}// end GO_Get_Num_Stats

static void
Load_Animation (char *filename, Animation *anim)
{
    int i, num_cels = 0, num_frames, **frame_info;
    char temp[20];
    FILE *fp;
    
    if (!(fp = fopen (filename, "rt"))) {
        GU_Filecheck("","Game Object->Load_Animation: File loading problem");
        GU_Filecheck("",filename);
        GU_Exit_Program ();
    }

    fscanf (fp, "%s", anim->name);
    fscanf (fp, "%s", temp);
    if (!strcasecmp (temp, "loop")) {
        anim->loop = GO_LOOP;
    }
    else {
        anim->loop = GO_NOT_LOOP;
    }

    do {
        fscanf (fp, "%d", &anim->repetitions[num_cels]);

        fscanf (fp, "%d", &anim->cel[num_cels].start_mesh);
        fscanf (fp, "%d", &anim->cel[num_cels].end_mesh);
        fscanf (fp, "%d", &anim->cel[num_cels].num_steps);
        fscanf (fp, "%d", &anim->cel[num_cels].num_polygon_frames);

        num_frames = anim->cel[num_cels].num_polygon_frames;
        if (num_frames > 0) {
            anim->cel[num_cels].polygon_frame_info =
                        (int **)malloc(sizeof (int *) * num_frames+1);
            //frame_info = anim->cel[num_cels].polygon_frame_info;
        }
        else {
            anim->cel[num_cels].polygon_frame_info = NULL;
        }
        for (i = 0; i < num_frames; i++) {
            anim->cel[num_cels].polygon_frame_info[i] = (int *)malloc(sizeof (int) * 2+1);
            fscanf (fp, "%d", &anim->cel[num_cels].polygon_frame_info[i][0]);
            fscanf (fp, "%d", &anim->cel[num_cels].polygon_frame_info[i][1]);
        }
        ++num_cels;

        fscanf (fp, "%s", temp);
    } while (num_cels < GO_MAX_CELS && strcasecmp(temp, "done"));

    anim->num_cels = num_cels;
    
    anim->start_frame[0] = 0;

    for (i = 0; i < num_cels; i++) {
        if (i > 0) {
            anim->start_frame[i] = anim->start_frame[i - 1] +
                                   anim->cel[i].num_steps;
        }
        anim->step_size[i] = 1./ anim->cel[i].num_steps;
    }
    anim->length = anim->start_frame[num_cels - 1] +
                   anim->cel[num_cels - 1].num_steps;
    fclose (fp);
} // end Load_Animation

static void
Calculate_Animation (Animation *anim, int frame_count,
                     int *start_mesh, int *end_mesh,
                     float *interpolation,
                     int *curr_cel, int *info_length)
{
    int framecounter, i, cel_pos;
    
    framecounter = frame_count % anim->length;
    
    for (i = 0; i < anim->num_cels; i++) {
        if (anim->start_frame[i] > framecounter) {
            break;
        }
    }
    
    *curr_cel = i - 1;
    cel_pos = framecounter - anim->start_frame[*curr_cel];
    *interpolation = cel_pos * anim->step_size[*curr_cel];
    *start_mesh = anim->cel[*curr_cel].start_mesh;
    *end_mesh = anim->cel[*curr_cel].end_mesh;
    //frame_info = anim->cel[*curr_cel].polygon_frame_info;
    *info_length = anim->cel[*curr_cel].num_polygon_frames;// Awful name!
    
}// end Calculate_Animation

void
GO_Get_Centroid_Radius (int go_num, Vertex *centroid, float *radius)
{
    centroid = &game_obj[go_num]->centroid;
    radius = &game_obj[go_num]->radius;
}// end void GO_Get_Centroid_Radius

void
GO_Get_Mass_Elasticity (int go_num, float *mass, float *elasticity)
{
    *mass = game_obj[go_num]->mass;
    *elasticity = game_obj[go_num]->elasticity;
}// end GO_Get_Mass_Elasticity
