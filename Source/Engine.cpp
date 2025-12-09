// Copyright Kwame Alexander 2004
// 2004/6/25  Changed object structure to use Face_type
// 2004/9/21  Almost unrecognizable.  Currently modularizing
// 2005/3/26  Almost completely data-driven.  Only player is loaded
//           manually.

#include "engine.h"

static void Write_FPS (int framecount, int start_time, int end_time);

static int camera[10];
static int object[1];

#define POTATOo
#ifndef POTATO
int main (void)
{         
    int frameskip = 10, move_anim = 0;
    int frames, mae, ato, skip_wait, ambient_wait;
    char stuff[100], stuff2[100];
    float fps, interp;
    Vertex player;

    srand (time(0));
	allegro_init ();
    install_keyboard ();
    GFX_Initialize();
    VM_Initialize();
    RN_Initialize();
    O3D_Initialize();
    GO_Initialize();
    PH_Initialize();
    AV_Initialize();
    RM_Initialize();

    object[PLAYER] =      AV_Init (0., -390., 700., 0.,0.,0.,
                                   "player.go_",0,0,NULL,1.,1.,1.);
                                   
    // Player's position (orientation later)
    AV_Get_Location (object[PLAYER], &player);
    AV_Set_Visibility(object[PLAYER], 0);

    // Place and point cameras
    camera[0] = RN_Camera_Init(player.x, player.y+310.+373.6, player.z, 0., 0., 0., RN_NON_TRACKING);
    camera[1] = RN_Camera_Init(0., 1000., 4000., 0., 0., 0., RN_TRACKING);
    RN_Camera_Set_Target (camera[1], &player);
    camera[2] = RN_Camera_Init(-4000., 500., -1000., 0., 0., 0., RN_TRACKING);
    RN_Camera_Set_Target (camera[2], &player);
    camera[3] = RN_Camera_Init(player.x, 3000, player.z, -90., 0., 0., RN_NON_TRACKING);
    camera[4] = RN_Camera_Init(player.x, 3000, player.z, -90., 0., 0., RN_NON_TRACKING);
    camera[5] = RN_Camera_Init(player.x, 3000/4., player.z-5196.1/4., 0., 0., 0., RN_TRACKING);
    RN_Camera_Set_Target (camera[5], &player);

    // Set ambient ligh
    RN_Lamp_Set_Brightness(RN_AMBIENT, .5);

    // Load Room
    RM_Load ("station.rm_");
    AV_Load ("station.av_");
    
    stuff[0] = stuff2[0] ='\0';
    frames = 0;
    fps = 0.;
    skip_wait = clock()+1000;
    ambient_wait = clock()+600;

    mae = clock ();
    while (!key[KEY_ESC]) {
        ++frames;

        if (keypressed ()) {
        
            if (key[KEY_LSHIFT] || key[KEY_RSHIFT]) {
                if (RN_Camera_Get_Current() == camera[0]) {
                    if (key[KEY_DOWN]) {
                        if (RN_Camera_Get_Pitch (camera[0]) > -90.) {
                            RN_Camera_Rotate(camera[0], -.5, 0., 0.);
                        }
                    }
                    if (key[KEY_UP]) {
                        if (RN_Camera_Get_Pitch (camera[0]) < 90.) {
                            RN_Camera_Rotate(camera[0], .5, 0., 0.);
                        }
                    }
                }
            }
            else {
                if (key[KEY_LEFT]) {
                    RN_Camera_Rotate(camera[0], 0., -.5, 0.);
                    RN_Camera_Rotate(camera[4], 0., 0., -.5);
                }
                if (key[KEY_RIGHT]) {
                    RN_Camera_Rotate(camera[0], 0., .5, 0.);
                    RN_Camera_Rotate(camera[4], 0., 0., .5);
                }
            }

            if (key[KEY_Q] && skip_wait < clock()) {
                ++frameskip;
                skip_wait = clock()+500;
            }
            if (key[KEY_A] && skip_wait < clock()) {
                if (--frameskip < 1)
                    frameskip = 1;
                skip_wait = clock()+500;
                
            }
            if (key[KEY_1]) {
                RN_Camera_Switch(camera[0]);
                AV_Set_Visibility(object[PLAYER], 0);
            }
            if (key[KEY_2]) {
                RN_Camera_Switch(camera[1]);
                AV_Set_Visibility(object[PLAYER], 1);
            }
            if (key[KEY_3]) {
                RN_Camera_Switch(camera[2]);
                AV_Set_Visibility(object[PLAYER], 1);
            }
            if (key[KEY_4]) {
                RN_Camera_Switch(camera[3]);
                AV_Set_Visibility(object[PLAYER], 1);
            }
            if (key[KEY_5]) {
                RN_Camera_Switch(camera[4]);
                AV_Set_Visibility(object[PLAYER], 1);
            }
            if (key[KEY_6]) {
                RN_Camera_Switch(camera[5]);
                AV_Set_Visibility(object[PLAYER], 1);
            }

            if (key[KEY_W]) {
                move_anim = 0;
            }
            if (key[KEY_R]) {
                move_anim = 1;
            }
            
            if (key[KEY_STOP] && ambient_wait < clock()) {
                RN_Lamp_Adjust_Brightness(RN_AMBIENT, .1);
                ambient_wait = clock()+100;
            }
            if (key[KEY_COMMA] && ambient_wait < clock()) {
                RN_Lamp_Adjust_Brightness(RN_AMBIENT, -.1);
                ambient_wait = clock()+100;
            }
        }

        AV_Update();

        // Locate cameras
        AV_Get_Location(object[PLAYER], &player);
        RN_Camera_Locate(camera[0], player.x, player.y+310.+373.6, player.z);
        RN_Camera_Locate(camera[3], player.x, 3000., player.z);
        RN_Camera_Locate(camera[4], player.x, 3000., player.z);
        RN_Camera_Locate(camera[5], player.x, 3000./4.+.3*(400.+player.y), player.z-5196.1/4.);


        if (!(frames % frameskip)) {
            RM_Draw ();
            AV_Draw_All();

            RN_Render ();

            if (move_anim == 1) {
                //GFX_Blit_Text("Takami is my girlfriend!", 0, 0, 255,0,0);
                sprintf(stuff," x: %.1f y: %.1f z: %.1f ", player.x, player.y, player.z);
                GFX_Blit_Text(stuff, -256, 300, 255,0,0);
            }
            else {
                sprintf(stuff," x: %.1f y: %.1f z: %.1f ", player.x, player.y, player.z);
                GFX_Blit_Text(stuff, -256, 300, 0,0,255);
            }

            if (skip_wait >= clock ()) {
                sprintf (stuff, " Frameskip: %d ", frameskip);
                GFX_Blit_Text(stuff, -256, 260, 0, 255, 0);
            }
            
            if (ambient_wait >= clock ()-400) {
                sprintf (stuff, " Ambient Light: %.1f", RN_Lamp_Get_Brightness(RN_AMBIENT));
                GFX_Blit_Text(stuff, 0., 260., 0, 255, 0);
            }
            GFX_Blit_Buffer();
        }//end if flag
    }// end while escape button not hit

    ato = clock();


    
    RM_Shutdown();
    AV_Shutdown();
    PH_Shutdown();
    GO_Shutdown();
    O3D_Shutdown();
    RN_Shutdown();
    GFX_Shutdown();

    Write_FPS (frames, mae, ato);
	return (0);
} // end main
END_OF_MAIN();
#endif


static void
Write_FPS (int framecount, int start_time, int end_time)
{
    char filename[50], contents[50], old_filename[50];
    float fps;
    FILE *fp;
    
    fps = (float)framecount / (float)(end_time - start_time) * 1000.;
    sprintf(filename,"%.0ffps.txt", fps);
    sprintf(contents, "%.2f frames per second.",fps);
    
    if (!(fp = fopen ("fps.txt", "rt"))) {
        fp = fopen ("fps.txt", "wt");
        fprintf (fp, "%s", filename);
        fclose (fp);
        GU_Filecheck (filename, contents);
    }
    else {
        fscanf (fp, "%s", old_filename);
        fclose (fp);
        remove (old_filename);
        fp = fopen ("fps.txt", "wt");
        fprintf (fp, "%s\n", filename);
        fprintf (fp, "Kwame is great! So is Takami!");
        fclose (fp);
        GU_Filecheck (filename, contents);
    }
}// end Write_FPS
