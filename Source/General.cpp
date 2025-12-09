// General Utilities (GU) Module
// Started 2005/03/18
// Copyright Kwame Alexander
// This is like the module for datastrc.h

#include <stdio.h>
#include <allegro.h>
#include <time.h>
#include "graphics.h"
#include "renderer.h"
#include "object3D.h"
#include "gameobj.h"
#include "avatar.h"
#include "engine.h"

void
GU_Filecheck (char *filename, char *comment)
{
    int i;
    char stuff[100], stuff2[100], stuff3[100], temp[2], file_name[30];
    FILE *fp;


    if (!strcasecmp(filename, "")) {
        strcpy (file_name, "error.txt");
    }
    else {
        strcpy (file_name, filename);
    }
    
    _strdate(stuff);
    stuff2[0] = stuff[6];
    stuff2[1] = stuff[7];
    stuff2[2] = stuff2[5] = '/';
    stuff2[6] = stuff[3];
    stuff2[7] = stuff[4];
    stuff2[3] = stuff[0];
    stuff2[4] = stuff[1];
    
    _strtime(stuff3);
    stuff2[8] = ' ';
    for (i = 0; i < 8; i++) {
        stuff2[i + 9] = stuff3[i];
    }
    stuff2[i+9]='\0';
    sprintf (stuff, "%s %s\n", stuff2, comment);
    fp=fopen(file_name,"at");
    fprintf(fp,"%s",stuff);
    fclose(fp);
}// end GU_Filecheck

void
GU_Exit_Program (void)
{
    GU_Filecheck ("error.txt", "Program exit through GU_Exit_Program");
    AV_Shutdown();
    GO_Shutdown();
    O3D_Shutdown();
    RN_Shutdown();
    GFX_Shutdown();
    allegro_exit();
}// end GU_Exit_Program
