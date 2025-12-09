// Avatar (AV) Module
// Begun 2005/3/11
// Copyright Kwame Alexander

#include "avatar.h"

static int Init_Avatar (float x, float y, float z,
                        float pitch, float yaw, float roll,
                        int game_object, int initial_state,
                        int num_stats, int stat[GO_MAX_STATS],
                        float x_scale, float y_scale, float z_scale);
static void Old_Loader (char *filename);
static void New_Loader (char *filename);
static int Command_to_Num (char *command);
static void Collision (void);
static void Player (int av_num);
static void Croak (int av_num);
static void Escalator (int av_num);
static void Light (int av_num);
static void Moving_Light (int av_num);
static int Matter_To_Avatar (int m_num);

static int num_avatars, GO_List[AV_MAX_FILES];
static char file_list[AV_MAX_FILES][20];
static Avatar *avatar[AV_MAX_AVATARS];

void
AV_Initialize (void)
{
    int i;

    num_avatars = 0;
    
    for (i = 0; i < AV_MAX_FILES; i++) {
        strcpy (file_list[i], "");
        GO_List[i] = -1;
    }
}// end AV_Initialize


void
AV_Shutdown (void)
{
    AV_Reset();
}// end AV_Shutdown


void
AV_Reset (void)
{
    int i;
    char temp[50];

    for (i = 0; i < num_avatars; i++) {
        PH_Destroy_Matter (avatar[i]->matter);
        free(avatar[i]);
    }

    for (i = 0; i < AV_MAX_FILES; i++) {
        strcpy (file_list[i], "");
        GO_List[i] = -1;
    }

    num_avatars = 0;
}// end AV_Reset


void
AV_Load (char *filename)
{
    char temp[30];
    FILE *fp;
    
    fp = fopen (filename, "rt");
    fscanf(fp, "%s", temp);
    fclose(fp);
        
    if (temp[0] == 'O' || temp[0] == 'o') {
        Old_Loader(filename);
    }
    else {
        New_Loader(filename);
    }
}// end AV_Load


void
AV_Draw (int av_num)
{
    Avatar *av;
    
    if (av_num < 0 || av_num >= num_avatars) {
        return;
    }
    av = avatar[av_num];

    if (av->visible) {
        GO_Draw (av->game_object,
             av->x, av->y, av->z, av->pitch, av->yaw, av->roll,
             av->x_scale, av->y_scale, av->z_scale,
             av->framecounter, av->current_anim);
    }
}// end AV_Draw


void
AV_Draw_All (void)
{
    int av_num;
    Avatar *av;

    for (av_num = 0; av_num < num_avatars; av_num++) {
        av = avatar[av_num];
        if (av->visible) {
            GO_Draw (av->game_object,
                 av->x, av->y, av->z, av->pitch, av->yaw, av->roll,
                 av->x_scale, av->y_scale, av->z_scale,
                 av->framecounter, av->current_anim);
        }
    }
}// end AV_Draw_All


static int
Init_Avatar (float x, float y, float z,
             float pitch, float yaw, float roll,
             int game_object, int initial_state,
             int num_stats, int stat[GO_MAX_STATS],
             float x_scale, float y_scale, float z_scale)
{
    int i;
    float brightness, radius, m, e;
    RGB colour;
    Avatar *av;
    
    avatar[num_avatars] = (Avatar *)malloc(sizeof(Avatar)+1);
    av = avatar[num_avatars];
    
    av->x = x;
    av->y = y;
    av->z = z;
    av->pitch = pitch;
    av->yaw = yaw;
    av->roll = roll;
    av->state = initial_state;
    av->framecounter = 0;
    av->current_anim = 0;
    av->visible = 1;

    // This is being changed to save memory
    av->game_object = game_object;

    // This will be dynamically allocated
    for (i = 0; i < num_stats; i++) {
        av->stat[i] = stat[i];
    }
    
    GO_Get_Lamp (game_object, &colour, &brightness, &radius);
    if (brightness != -1.) {
        av->lamp = RN_Lamp_Init (x, y, z,
                                 colour.r, colour.g, colour.b,
                                 brightness, radius);
    }
    else {
        av->lamp = -1;
    }
    
    // Set direction for convenience
    av->direction.x = 0.;
    av->direction.y = 0.;
    av->direction.z = 1.;
    VM_Vector_Rotate (&av->direction, &av->direction,
                      av->pitch, av->yaw, av->roll);
                      
    // Scaling
    av->x_scale = x_scale;
    av->y_scale = y_scale;
    av->z_scale = z_scale;
    
    //Physics
    GO_Get_Mass_Elasticity (game_object, &m, &e);
    av->matter = PH_Create_Matter(x, y, z, 0.,0.,0.,m,e);

    ++num_avatars;
    return (num_avatars - 1);
}// end Init_Avatar


int AV_Init (float x, float y, float z,
             float pitch, float yaw, float roll,
             char *go_file, int initial_state,
             int num_stats, int stat[GO_MAX_STATS],
             float x_scale, float y_scale, float z_scale)
{
    int i, slot;
    float brightness, radius, m, e;
    RGB colour;
    Avatar *av;

    avatar[num_avatars] = (Avatar *)malloc(sizeof(Avatar)+1);
    av = avatar[num_avatars];

    av->x = x;
    av->y = y;
    av->z = z;
    av->pitch = pitch;
    av->yaw = yaw;
    av->roll = roll;
    av->state = initial_state;
    av->framecounter = 0;
    av->current_anim = 0;
    av->visible = 1;

    // Load Game Object
    // Save some space!
    for (slot = 0; slot < AV_MAX_FILES; slot++) {
        if (!strcasecmp(go_file, file_list[slot])) {
            break;
        }
    }

    // A new file
    if (slot == AV_MAX_FILES) {
        // Find empty slot
        for (slot = 0; slot < AV_MAX_FILES; slot++) {
            if (GO_List[slot] == -1) {
                break;
            }

            if (slot == AV_MAX_FILES) {
                GU_Filecheck ("error.txt", "Avatar->Old_Loader: Too many game object files");
                GU_Exit_Program ();
            }
        }
        GO_List[slot] = GO_Load (go_file);
        strcpy (file_list[slot], go_file);

    }
    av->game_object = GO_List[slot];

    // This will be dynamically allocated
    for (i = 0; i < num_stats; i++) {
        av->stat[i] = stat[i];
    }

    GO_Get_Lamp (GO_List[slot], &colour, &brightness, &radius);
    if (brightness != -1.) {
        av->lamp = RN_Lamp_Init (x, y, z,
                                 colour.r, colour.g, colour.b,
                                 brightness, radius);
    }

    // Set direction for convenience
    av->direction.x = 0.;
    av->direction.y = 0.;
    av->direction.z = 1.;
    VM_Vector_Rotate (&av->direction, &av->direction,
                      av->pitch, av->yaw, av->roll);

    // Scaling
    av->x_scale = x_scale;
    av->y_scale = y_scale;
    av->z_scale = z_scale;

    // Physics
    GO_Get_Mass_Elasticity (av->game_object, &m, &e);
    av->matter = PH_Create_Matter (x, y, z, 0.,0.,0.,m,e);
    ++num_avatars;
    return (num_avatars - 1);
}// end AV_Init


void
AV_Update (void)
{
    int i, behaviour;
    char error[50];
    Avatar *av;

    
    PH_Update ();
    
    for (i = 0; i < num_avatars; i++) {
        av = avatar[i];
        ++av->framecounter;

        PH_Get_Location(av->matter, &av->x, &av->y, &av->z);
        if (av->lamp != -1) {
            RN_Lamp_Locate(av->lamp,av->x, av->y, av->z);
        }
        
        behaviour = GO_Get_Behaviour(av->game_object);
        switch (behaviour)
        {
        case 0:
            /*av->yaw += .5;
            if (av->yaw >= 360.) {
                av->yaw = 0.;
            }
            av->pitch += .1;
            if (av->pitch >= 360.) {
                av->pitch = 0.;
            }*/
            break;
        case 1:
            Player (i);
            break;
        case 2:
            Croak (i);
            break;
        case 3:
            // Do nothing
            break;
        case 4:
            Escalator (i);
            break;
        case 5:
            Light (i);
            break;
        case 6:
            //PH_Set_Velocity(av->matter,0.,0.,10.);
            Moving_Light (i);
            break;
        default:
            sprintf(error,"Avatar->Avatar_Update: No such behaviour (%d)", behaviour);
            GU_Filecheck("",error);
            GU_Exit_Program ();
            break;
        }
    }
} // end AV_Update

static void
Old_Loader (char *filename)
{
    int num_av, x_step, y_step, z_step, i, slot;
    float x[2], y[2], z[2];
    char go_file[20], temp[30];
    FILE *fp;
    

    fp = fopen(filename, "rt");
    fscanf (fp, "%s", temp); // Old_Style
    fscanf (fp, "%s", go_file);
    fscanf (fp, "%d", &num_av);
    fscanf (fp, "%f", &x[0]);
    fscanf (fp, "%f", &x[1]);
    fscanf (fp, "%d", &x_step);
    fscanf (fp, "%f", &y[0]);
    fscanf (fp, "%f", &y[1]);
    fscanf (fp, "%d", &y_step);
    fscanf (fp, "%f", &z[0]);
    fscanf (fp, "%f", &z[1]);
    fscanf (fp, "%d", &z_step);

    fclose(fp);

    // Save some space!
    for (slot = 0; slot < AV_MAX_FILES; slot++) {
        if (!strcasecmp(filename, file_list[slot])) {
            break;
        }
    }

    // A new file
    if (slot == AV_MAX_FILES) {
        // Find empty slot
        for (slot = 0; slot < AV_MAX_FILES; slot++) {
            if (GO_List[slot] == -1) {
                break;
            }
            
            if (slot == AV_MAX_FILES) {
                GU_Filecheck ("error.txt", "Avatar->Old_Loader: Too many game object files");
                GU_Exit_Program ();
            }
        }
        GO_List[slot] = GO_Load (go_file);
        strcpy (file_list[slot], go_file);

    }


    for (i = 0; i < num_av; i++) {
        Init_Avatar(-5000.+(float)(rand()%10000),
                    1000.,
                    -2000.+(float)(rand()%12000),
                    (float)(rand()%360),(float)(rand()%360),(float)(rand()%360),
                    GO_List[slot],0,0,NULL,
                    x[0]+((x[1]-x[0])/x_step * (rand()%(x_step+1))),
                    y[0]+((y[1]-y[0])/y_step * (rand()%(y_step+1))),
                    z[0]+((z[1]-z[0])/z_step * (rand()%(z_step+1))));
    }

}// end Old_Loader

static void
New_Loader (char *filename)
{
    int i, j, stats[GO_MAX_STATS], area, step, slot, sequence;
    float start_x, start_y, start_z, x_scale, y_scale, z_scale;
    float a[2];
    char command[20], temp[50];
    Loader loader;
    FILE *fp;
    
    if (!(fp = fopen(filename,"rt"))) {
        GU_Filecheck("error.txt", "Avatar->New_Loader: File loading problem");
        GU_Exit_Program();
    }
    

    
    do {
        // Initialize loader
        loader.x_scale_min = loader.x_scale_max = 1.;
        loader.y_scale_min = loader.y_scale_max = 1.;
        loader.z_scale_min = loader.z_scale_max = 1.;
        loader.x_scale_step = loader.y_scale_step =
        loader.z_scale_step = 1;

        loader.num_stats = 0;
        for (i = 0; i < GO_MAX_STATS; i++) {
            loader.stat_min[i] = loader.stat_max[i] = 0;
        }
        loader.num_areas = 1;
        loader.x_area_min[0] = -5000.;
        loader.x_area_max[0] =  5000.;
        loader.y_area_min[0] =     0.;
        loader.y_area_max[0] =  2000.;
        loader.z_area_min[0] = -5000.;
        loader.z_area_max[0] =  5000.;
        loader.lamp = AV_LAMP_OFF;
        strcpy(loader.filename, ".");
        loader.num_avatars = 0;
        loader.pitch = loader.yaw = loader.roll = 0.;
        
        // Load information
        do {
            fscanf (fp, "%s", command);

            switch(Command_to_Num(command))
            {
            case AV_FILENAME:
                if (strcmp(loader.filename, ".")) {
                    GU_Filecheck("error.txt", "Avatar->New_Loader:More than one attempt to choose filename");
                    GU_Exit_Program();
                }
                fscanf (fp, "%s", loader.filename);
                break;
            case AV_NUM_AVATARS:
                fscanf (fp, "%d", &loader.num_avatars);
                break;
            case AV_X_SCALE:
                fscanf (fp, "%f", &loader.x_scale_min);
                fscanf (fp, "%f", &loader.x_scale_max);
                fscanf (fp, "%d", &loader.x_scale_step);
                break;
            case AV_Y_SCALE:
                fscanf (fp, "%f", &loader.y_scale_min);
                fscanf (fp, "%f", &loader.y_scale_max);
                fscanf (fp, "%d", &loader.y_scale_step);
                break;
            case AV_Z_SCALE:
                fscanf (fp, "%f", &loader.z_scale_min);
                fscanf (fp, "%f", &loader.z_scale_max);
                fscanf (fp, "%d", &loader.z_scale_step);
                break;
            case AV_STATS:
                if (loader.num_stats != 0) {
                    GU_Filecheck("error.txt", "Avatar->New_Loader: Attempt to redfine stats(normal)");
                    GU_Exit_Program();
                }
                fscanf (fp, "%d", &loader.num_stats);
                for (i = 0; i < loader.num_stats; i++) {
                    fscanf (fp, "%d", &loader.stat_min[i]);
                    loader.stat_max[i] = loader.stat_min[i];
                }
                break;
            case AV_LAMP:
                fscanf (fp, "%s", temp);
                if (strcasecmp(temp, "on")) {
                    loader.lamp = AV_LAMP_ON;
                }
                else {
                    loader.lamp = AV_LAMP_OFF;
                }
                break;
            case AV_START_AREA:
                fscanf (fp, "%d", &loader.num_areas);

                for (i = 0; i < loader.num_areas; i++) {
                    fscanf (fp, "%f", &loader.x_area_min[i]);
                    fscanf (fp, "%f", &loader.x_area_max[i]);
                    fscanf (fp, "%f", &loader.y_area_min[i]);
                    fscanf (fp, "%f", &loader.y_area_max[i]);
                    fscanf (fp, "%f", &loader.z_area_min[i]);
                    fscanf (fp, "%f", &loader.z_area_max[i]);
                }
                
                sequence = 0;

                break;
            case AV_START_AREA_SEQ:
                fscanf (fp, "%d", &loader.num_areas);

                for (i = 0; i < loader.num_areas; i++) {
                    fscanf (fp, "%f", &loader.x_area_min[i]);
                    loader.x_area_max[i] = loader.x_area_min[i];
                    fscanf (fp, "%f", &loader.y_area_min[i]);
                    loader.y_area_max[i] = loader.y_area_min[i];
                    fscanf (fp, "%f", &loader.z_area_min[i]);
                    loader.z_area_max[i] = loader.z_area_min[i];
                }
                
                sequence = 1;
                
                break;
            case AV_RANDOM_STATS:
                if (loader.num_stats != 0) {
                    GU_Filecheck("error.txt", "Avatar->New_Loader: Attempt to redfine stats(random)");
                    GU_Exit_Program();
                }
                fscanf (fp, "%d", &loader.num_stats);
                for (i = 0; i < loader.num_stats; i++) {
                    fscanf (fp, "%d", &loader.stat_min[i]);
                    fscanf (fp, "%d", &loader.stat_max[i]);
                }
                break;
            case AV_ORIENTATION:
                fscanf (fp, "%f", &loader.pitch);
                fscanf (fp, "%f", &loader.yaw);
                fscanf (fp, "%f", &loader.roll);
                break;
            case AV_RANDOM_ORIENTATION:
                // do this later
                break;
            case AV_NEXT:
            case AV_DONE:
                break;
            default:
                GU_Filecheck("error.txt", "Bad command in Avatar->New_Loader");
                GU_Exit_Program();
                break;
            } // end switch
        } while (Command_to_Num(command) != AV_NEXT &&
                 Command_to_Num(command) != AV_DONE);


        // Load Game Object
        // Save some space!
        for (slot = 0; slot < AV_MAX_FILES; slot++) {
            if (!strcasecmp(loader.filename, file_list[slot])) {
                break;
            }
        }

        // A new file
        if (slot == AV_MAX_FILES) {
            // Find empty slot
            for (slot = 0; slot < AV_MAX_FILES; slot++) {
                if (GO_List[slot] == -1) {
                    break;
                }
            }
            if (slot == AV_MAX_FILES) {
                    GU_Filecheck ("error.txt", "Avatar->Old_Loader: Too many game object files");
                    GU_Exit_Program ();
            }

            GO_List[slot] = GO_Load (loader.filename);
            strcpy (file_list[slot], loader.filename);
            
        }
        
        // Use information from loader
        for (i = 0; i < loader.num_avatars; i++) {
            // Initial spawn point
            
            if (!sequence) {
                area = rand() % loader.num_areas;
            }
            else {
                area = i % loader.num_areas;
            }
            
            if (loader.x_area_min[area] == loader.x_area_max[area]) {
                start_x = loader.x_area_min[area];
            }
            else {
                start_x = loader.x_area_min[area] +
                      (float)(rand () % (int)(loader.x_area_max[area] - loader.x_area_min[area]));
            }

            if (loader.y_area_min[area] == loader.y_area_max[area]) {
                start_y = loader.y_area_min[area];
            }
            else {
                start_y = loader.y_area_min[area] +
                      (float)(rand () % (int)(loader.y_area_max[area] - loader.y_area_min[area]));
            }

            if (loader.z_area_min[area] == loader.z_area_max[area]) {
                start_z = loader.z_area_min[area];
            }
            else {
                start_z = loader.z_area_min[area] +
                      (float)(rand () % (int)(loader.z_area_max[area] - loader.z_area_min[area]));
            }
            
            // Stats
            for (j = 0; j < loader.num_stats; j++) {
                if (loader.stat_min[j] == loader.stat_max[j]) {
                    stats[j] = loader.stat_min[j];
                }
                else {
                    stats[j] = loader.stat_min[j] +
                          (rand () % (loader.stat_max[j] - loader.stat_min[j]));
                }
            }
            
            // Scaling
            a[0] = loader.x_scale_min;
            a[1] = loader.x_scale_max;
            step = loader.x_scale_step;
            x_scale = a[0]+((a[1]-a[0])/step * (rand()%(step+1)));

            a[0] = loader.y_scale_min;
            a[1] = loader.y_scale_max;
            step = loader.y_scale_step;
            y_scale = a[0]+((a[1]-a[0])/step * (rand()%(step+1)));
            
            a[0] = loader.z_scale_min;
            a[1] = loader.z_scale_max;
            step = loader.z_scale_step;
            z_scale = a[0]+((a[1]-a[0])/step * (rand()%(step+1)));
            

            Init_Avatar(start_x, start_y, start_z,
                        loader.pitch, loader.yaw, loader.roll,
                        GO_List[slot], 0, // 0 is initial state
                        loader.num_stats, stats,
                        x_scale, y_scale, z_scale);
        }
    } while (Command_to_Num(command) != AV_DONE);

    fclose(fp);
}// end New_Loader

static int
Command_to_Num (char *command)
{
    if (!strcasecmp(command, "filename")) {
        return (AV_FILENAME);
    }
    if (!strcasecmp(command, "num_avatars")) {
        return (AV_NUM_AVATARS);
    }
    if (!strcasecmp(command, "x_scale")) {
        return (AV_X_SCALE);
    }
    if (!strcasecmp(command, "y_scale")) {
        return (AV_Y_SCALE);
    }
    if (!strcasecmp(command, "z_scale")) {
        return (AV_Z_SCALE);
    }
    if (!strcasecmp(command, "stats")) {
        return (AV_STATS);
    }
    if (!strcasecmp(command, "lamp")) {
        return (AV_LAMP);
    }
    if (!strcasecmp(command, "start_area")) {
        return (AV_START_AREA);
    }
    if (!strcasecmp(command, "random_stats")) {
        return (AV_RANDOM_STATS);
    }
    if (!strcasecmp(command, "next")) {
        return (AV_NEXT);
    }
    if (!strcasecmp(command, "done")) {
        return (AV_DONE);
    }
    if (!strcasecmp(command, "orientation")) {
        return (AV_ORIENTATION);
    }
    if (!strcasecmp(command, "r_orientation")) {
        return (AV_RANDOM_ORIENTATION);
    }
    if (!strcasecmp(command, "start_area_seq")) {
        return (AV_START_AREA_SEQ);
    }
    return (-1); // Give up
}// end Command_to_Num


void
AV_Translate (int av_num, float x, float y, float z)
{
    Avatar *av;
    
    av = avatar[av_num];
    av->x += x;
    av->y += y;
    av->z += z;
//    if (av->lamp != -1) {
  //      RN_Lamp_Translate (av->lamp, x, y, z);
    //}
}// end AV_Translate


void
AV_Rotate (int av_num, float pitch, float yaw, float roll)
{
    char temp[50];
    
    avatar[av_num]->pitch += pitch;
    avatar[av_num]->yaw   += yaw;
    avatar[av_num]->roll  += roll;
    
    if (avatar[av_num]->yaw > 360.)
        avatar[av_num]->yaw -= 360.;
    VM_Vector_Rotate(&avatar[av_num]->direction,
                     &avatar[av_num]->direction,
                     pitch, yaw, roll);
}// end AV_Rotate


void
AV_Set_Animation (int av_num, int animation)
{
    avatar[av_num]->current_anim = animation;
}// end AV_Set_Animation


void
AV_Set_Visibility (int av_num, int visible)
{
    avatar[av_num]->visible = visible;
}// end AV_Set_Visibility


void
AV_Get_Location (int av_num, Vertex *location)
{
    Avatar *av;
    
    av = avatar[av_num];
    
    location->x = av->x;
    location->y = av->y;
    location->z = av->z;
}// end AV_Get_Location


static void
Player (int av_num)
{
    int list[PH_MAX_NODES*7], num_nodes, i, target, move_flag;
    Avatar *av;
    static float speed = 5.;
    static int move_anim = 0, jump_flag = -1;
    
    av = avatar[av_num];
    move_flag = 0;
    
    if (keypressed ()) {
        if (key[KEY_RCONTROL] || key[KEY_LCONTROL]) {
            if (key[KEY_DOWN]) {
                PH_Set_Y_Velocity(av->matter, -(5.+speed));
                move_flag = 1;
            }
            if (key[KEY_UP]) {
                PH_Set_Y_Velocity(av->matter, 5.+speed);
                move_flag = 1;
            }
        }
        
        if (key[KEY_LSHIFT] || key[KEY_RSHIFT]) {
            if (key[KEY_LEFT]) {
                PH_Set_X_Velocity(av->matter, -av->direction.z*speed);
                PH_Set_Z_Velocity(av->matter, av->direction.x*speed);
                move_flag = 1;
            }
            if (key[KEY_RIGHT]) {
                PH_Set_X_Velocity(av->matter, av->direction.z*speed);
                PH_Set_Z_Velocity(av->matter, -av->direction.x*speed);
                move_flag = 1;
            }
        }
        else {
            if (key[KEY_LEFT]) {
                av->yaw -= .5;
                if (av->yaw < 0.) av->yaw += 360.;
                VM_Vector_Rotate (&av->direction, &av->direction, 0., -.5, 0.);
            }
            if (key[KEY_RIGHT]) {
                av->yaw += .5;
                if (av->yaw >= 360.) av->yaw -= 360.;
                VM_Vector_Rotate (&av->direction, &av->direction, 0., .5, 0.);
            }
        }

        if (!(key[KEY_RCONTROL] || key[KEY_LCONTROL]) &&
            !(key[KEY_LSHIFT] || key[KEY_RSHIFT]))
        {
            if (key[KEY_UP]) {
                PH_Set_X_Velocity(av->matter, av->direction.x*speed);
                PH_Set_Z_Velocity(av->matter, av->direction.z*speed);
                move_flag = 1;
            }
            if (key[KEY_DOWN]) {
                PH_Set_X_Velocity(av->matter, -av->direction.x*speed);
                PH_Set_Z_Velocity(av->matter, -av->direction.z*speed);
                move_flag = 1;
            }
        }
        if (key[KEY_W]) {
            speed = 5.;
            move_anim = 0;
        }
        if (key[KEY_R]) {
            speed = 20.;
            move_anim = 1;
        }
        
        if (key[KEY_SPACE] && av->framecounter > jump_flag) {
            PH_Set_Y_Velocity (av->matter, 15.);
            jump_flag = av->framecounter + 320;
        }

        if (key[KEY_ALT] || key[KEY_ALTGR]) {
            PH_Collision(av->matter, list, &num_nodes);

            for (i = 0; i < num_nodes; i++) {
                target = Matter_To_Avatar(list[i]);
                if (target != -1) {

                    PH_Set_Velocity (list[i], av->direction.x*5., 7.,
                                     av->direction.z*5.);
                    avatar[target]->pitch += 90.;
                }
                else {
                    GU_Filecheck ("","Avatar->Player: No such matter");
                    GU_Exit_Program ();
                }
            }
        }
    }
    if (!move_flag) {//key[KEY_DOWN] && !key[KEY_UP]) {
        av->current_anim = 2;
        PH_Set_X_Velocity(av->matter, 0.);
        PH_Set_Z_Velocity(av->matter, 0.);
    }
    else {
        av->current_anim = move_anim;
    }
}// end Player


static void
Croak (int av_num)
{
    int wait_time;
    Avatar *av;
    static int flicker = 0;
    
    av = avatar[av_num];

    if (flicker < 0) {
        av->current_anim = 0;
        RN_Lamp_Set_Status(av->lamp, RN_LAMP_ON);
        if (!(rand() % 100)) {
            flicker = rand() % 200;
            av->current_anim = 1;
            RN_Lamp_Set_Status(av->lamp, RN_LAMP_OFF);
        }
    }
    else {
        --flicker;
    }
}// end Croak

static void
Escalator (int av_num)
{
    if (avatar[av_num]->stat[0] == 0) {
        avatar[av_num]->current_anim = 0;
    }
    else {
        avatar[av_num]->current_anim = 1;
    }
}// end Elevator

static void
Light (int av_num)
{
    int r;
    Avatar *av;
    
    av = avatar[av_num];

    r = rand()% 1000;
    if (!r) {
        RN_Lamp_Status_Toggle(av->lamp);
        if (av->current_anim == 0) {
            av->current_anim = 1;
        }
        else {
            av->current_anim = 0;
        }
    }

} //end Light

static void
Moving_Light (int av_num)
{
    static int framecounter = 0, rand_dir = 3;
    Avatar *av;
    
    av = avatar[av_num];

    --framecounter;
    if (framecounter <= 0) {
        rand_dir = (rand() % 4);
        framecounter = 300;
    }

    switch (rand_dir)
    {
    case 0:
        /*if (av->x < (5000-50)) {
            RN_Lamp_Translate(av->lamp, 10., 0., 0.);
            av->x += 10.;
        }
        else {
            //framecounter = 0;
            rand_dir = 1;
        }*/
        PH_Set_Velocity(av->matter,10.,0.,0.);
        break;
    case 1:
        /*if (av->x > -(5000-50)) {
            RN_Lamp_Translate(av->lamp, -10., 0., 0.);
            av->x -= 10;
        }
        else {
            //framecounter = 0;
            rand_dir = 0;
        }*/
        PH_Set_Velocity(av->matter,-10.,0.,0.);
        break;
    case 2:
        /*if (av->z < (10000-50)) {
            RN_Lamp_Translate(av->lamp, 0., 0., 10.);
            av->z += 10.;
        }
        else {
            //framecounter = 0;
            rand_dir = 3;
        }*/
        PH_Set_Velocity(av->matter,0.,0.,10.);
        break;
    case 3:
        /*if (av->z > 50) {
            RN_Lamp_Translate(av->lamp, 0., 0., -10.);
            av->z -= 10.;
        }
        else {
            //framecounter = 0;
            rand_dir = 2;
        }*/
        PH_Set_Velocity(av->matter,0.,0.,-10.);
        break;
    default:
        break;
    }
}// end Moving_Light

static int
Matter_To_Avatar (int m_num)
{
    int i;
    
    for (i = 0; i < num_avatars; i++) {
        if (m_num == avatar[i]->matter) {
            return (m_num);
        }
    }
    return (-1);
}// end Matter_To_Avatar
