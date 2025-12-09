// Graphics (GFX) Module
// I'm hiding the graphical sections of the API here
// Renderer will call on this extensively
// Copyright September 21, 2004

#include "graphics.h"

static void
myPerspective(GLfloat fov,GLfloat aspect,GLfloat near,GLfloat far);
static void projection(float x,float y,float z,float *x2,float *y2);

static BITMAP *pic[MAX_IMAGES], *double_buffer, *font_block;
static int used_pic[MAX_IMAGES], pic_w[MAX_IMAGES], pic_h[MAX_IMAGES];
static int scale = 3;
static GLuint openGLpic[MAX_IMAGES];
char image_file[MAX_IMAGES][20], stuff[20];
static ZBUFFER *zbuf;
static FILE *fp;
static float view_distance;
int rendering_mode;
FONT *stuff_font;

void
GFX_Initialize(void)
{
    int i;

    //rendering_mode = RM_SOFTWARE;
    rendering_mode = RM_OPENGL;
    view_distance = sin((90./ 2.)*(GFX_PI/180.)) * 320./
                        sin((90./2.)*(GFX_PI/180.));

    if (rendering_mode == RM_SOFTWARE) {
        set_color_depth (16);
        set_gfx_mode (GFX_AUTODETECT, SCR_WIDTH,
                      SCR_HEIGHT, 0, 0);
        double_buffer = create_bitmap (SCR_WIDTH+1, SCR_HEIGHT+1);
        set_clip(double_buffer, 0, 0, SCR_WIDTH - 1, SCR_HEIGHT - 1);

        zbuf = create_zbuffer (double_buffer);
        set_zbuffer (zbuf);
        view_distance = SCR_WIDTH;
        set_projection_viewport (0, -80, SCR_WIDTH, SCR_WIDTH);
    }
    else if (rendering_mode == RM_OPENGL) {
        install_allegro_gl();
        allegro_gl_clear_settings();
        allegro_gl_set(AGL_RENDERMETHOD, true);
        allegro_gl_set(AGL_COLOR_DEPTH, 16);
        allegro_gl_set(AGL_DOUBLEBUFFER, 1);
        allegro_gl_set (AGL_Z_DEPTH, 16);
        allegro_gl_set(AGL_SUGGEST, AGL_COLOR_DEPTH | AGL_DOUBLEBUFFER |
                       AGL_Z_DEPTH | AGL_RENDERMETHOD);

        set_color_depth (16);
        set_gfx_mode(GFX_OPENGL_FULLSCREEN, SCR_WIDTH, SCR_HEIGHT, 0, 0);
        glClearColor(0., .3, 0., 0.0);

        stuff_font = allegro_gl_convert_allegro_font_ex(font,
                     AGL_FONT_TYPE_TEXTURED, 32.0, GL_ALPHA8);

        // 3D Steup that I don't really understand yet
        glCullFace(GL_BACK);
        glEnable(GL_CULL_FACE);
        glMatrixMode(GL_PROJECTION);
        
        glFrustum(-SCR_WIDTH/2, SCR_WIDTH/2,
                  -SCR_HEIGHT/2, SCR_HEIGHT/2,
                  view_distance, YON_CLIP_MAX*scale+view_distance);

  //      glFrustum(-20., 20., -15., 15., 20., 10000.);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatef(0., 0., -view_distance);
    	glEnable (GL_DEPTH_TEST);
    	
    	//font_block=create_bitmap(512,8);
    	font_block=create_bitmap(256,16);
    }
    
    for (i = 0; i < MAX_IMAGES; i++) {
        used_pic[i] = 0;
        strcpy (image_file[i], "");
    }
    
} // end GFX_Initialize


void
GFX_Shutdown(void) {
    int p;
    
    if (rendering_mode == RM_SOFTWARE) {
        for (p = 0; p < MAX_IMAGES; p++) {
            if (!used_pic[p]) {// Why?
                destroy_bitmap(pic[p]);
            }
        }
        destroy_zbuffer(zbuf);
        destroy_bitmap(double_buffer);
    }
    else if (rendering_mode == RM_OPENGL) {
        destroy_bitmap(font_block);
        //destroy_font(stuff_font);
    }
    //set_gfx_mode(GFX_TEXT, 0, 0, 0, 0);
} // end GFX_Shutdown

int
GFX_Load_Image(char *filename)
{
    int i, new_filename = 0;
    PALETTE pal;
    
    // Check for same filename
    for (i = 0; i < MAX_IMAGES; i++) {
        if (!strcmp(image_file[i], filename)) {
            break;
        }
    }
    
    if (i == MAX_IMAGES) { // if it's a new filename
        new_filename = 1;
        for (i = 0; i < MAX_IMAGES; i++) {
            if (!used_pic[i]) {
                break;
            }
        }
    }
    
    if (i == MAX_IMAGES) {
        return (-1);//no free image slots
    }
    
    if (new_filename) {
        if (rendering_mode == RM_SOFTWARE) {
            if (!(pic[i] = load_bitmap(filename, pal))) {
                return (-1); // couldn't load
            }
        }
        else if (rendering_mode == RM_OPENGL) {
            pic[0] = load_bitmap(filename, pal);
            pic[1] = create_bitmap(pic[0]->w, pic[0]->h);
            draw_sprite_v_flip(pic[1], pic[0], 0, 0);
            openGLpic[i] = allegro_gl_make_texture_ex(0, pic[1],
                                                      GL_RGB8);
            pic_w[i] = pic[0]->w;
            pic_h[i] = pic[0]->h;
            destroy_bitmap(pic[1]);
            destroy_bitmap(pic[0]);
        }
        used_pic[i] = 1;
        strcpy(image_file[i], filename);
    }
    else {
        ++used_pic[i];
    }
    
    return (i);
} // end GFX_Load_Image

void
GFX_Blit_Image(int pic_num, int x, int y)
{
    float x_lim, y_lim;
    
    

    if (rendering_mode == RM_SOFTWARE) {
        blit (pic[pic_num], double_buffer, 0, 0, x, y, pic[pic_num]->w,
              pic[pic_num]->h);
    }
    else if (rendering_mode == RM_OPENGL) {

        x_lim = 5300.;//(SCR_WIDTH / 2) * (5000 + view_distance) / view_distance;
        y_lim = 5300.* .75; //(SCR_HEIGHT / 2) * (5000 + view_distance) / view_distance;
        glBindTexture(GL_TEXTURE_2D, openGLpic[pic_num]);
        glEnable(GL_TEXTURE_2D);
        glColor3f(1.,1.,1.);
        glBegin(GL_QUADS);
            glTexCoord2f(646./1024., (512.-484.)/512.);
            glVertex3f(x_lim, -y_lim, -5000.);
            glTexCoord2f(646./1024., 1.);
            glVertex3f(x_lim, y_lim, -5000.);
            glTexCoord2f(0., 1.);
            glVertex3f(-x_lim, y_lim, -5000.);
            glTexCoord2f(0., (512.-484.)/512.);
            glVertex3f(-x_lim, -y_lim, -5000.);
        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
} // end GFX_Blit_Image

void
GFX_Destroy_Image(int pic_num)
{
    if (used_pic[pic_num]) {
        --used_pic[pic_num];
        
        if (used_pic[pic_num] <= 0) {
            used_pic[pic_num] = 0; // just to make sure
            if (rendering_mode == RM_SOFTWARE) {
                destroy_bitmap(pic[pic_num]);
            }
            strcpy(image_file[pic_num], "\0");
        }
    }
} // end GFX_Destroy_Image

void
GFX_Blit_Buffer(void)
{
    if (rendering_mode == RM_SOFTWARE) {
        blit (double_buffer, screen, 0, 0, 0, 0, SCR_WIDTH, SCR_HEIGHT);
        clear_to_color(double_buffer,makecol(0,128,0));
    }
    else if (rendering_mode == RM_OPENGL) {
        glFlush();
        allegro_gl_flip();
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        clear_to_color(font_block, 0);
    }
} // end GFX_Blit_Buffer


void
GFX_Blit_to_Screen(int pic_num, int x, int y)
{
  /*  blit (pic[pic_num], screen, 0, 0, x, y, pic[pic_num]->w,
          pic[pic_num]->h);*/
} // end GFX_Blit_to_Screen

void
GFX_Blit_Text(char *text, float x, float y, int r, int g, int b)
{
   int c, length;
   GLuint tempp;

    if (r < 0 || g < 0 || b < 0) {
        c = makecol(255,255,255);
    }
    else {
        c = makecol(r,g,b);
    }

    if (rendering_mode == RM_SOFTWARE) {
        textout(double_buffer, font, text, (int)x, (int)y, c);
    }
    else if (rendering_mode == RM_OPENGL) {
        glColor3f(1., 1., 1.);
        clear_to_color(font_block, 0);
        length = strlen(text) * 8;
        textout(font_block,font,text,0,4,c);
        tempp=allegro_gl_make_texture_ex(0, font_block, GL_RGB8);
        
        glBindTexture(GL_TEXTURE_2D, tempp);
        glEnable(GL_TEXTURE_2D);
        glBegin(GL_QUADS);
            glTexCoord2f(0., 1.);
            glVertex3f(x,y-32.,-100.);

            glTexCoord2f(length/256., 1.);
            glVertex3f(x+length*2,y-32.,-100.);

            glTexCoord2f(length/256., 0.);
            glVertex3f(x+length*2, y,-100.);

            glTexCoord2f(0., 0.);
            glVertex3f(x,y,-100.);

        glEnd();
        glDisable(GL_TEXTURE_2D);
    }
} // end GFX_Blit_Text

void
GFX_Blit_Text_Screen(char *text, int x, int y, int r, int g, int b)
{
    /*int c;

    if (r < 0 || g < 0 || b < 0) {
        c = makecol(255,255,255);
    }
    else {
        c = makecol(r,g,b);
    }

    textout(screen, font, text, x, y, c);*/
} // end GFX_Blit_Text_Screen

void
GFX_Triangle_Flat(Vertex pointt[3], int r, int g, int b)
{
    int v;
    V3D_f point[3];
    
    point[0].c = makecol(r,g,b);
    for (v = 0; v < 3; v++) {
        point[v].x = pointt[v].x;
        point[v].y = pointt[v].y;
        point[v].z = pointt[v].z;
    }

    if (rendering_mode == RM_SOFTWARE) {
        triangle3d_f (double_buffer, POLYTYPE_FLAT|POLYTYPE_ZBUF,
                  NULL, &point[0], &point[1], &point[2]);
    }
    else if (rendering_mode == RM_OPENGL) {
        glBegin(GL_TRIANGLES);
            glColor3f(r/255., g/255., b/255.);
            for (v = 0; v < 3; v++) {
                glVertex2f(pointt[v].x/(640/2) - 1.,
                           1. - pointt[v].y/(480/2));
            }
        glEnd();
    }
} // end GFX_Triangle_Flat

void
GFX_Triangle_Gouraud(Vertex pointt[3], int r[3], int g[3], int b[3])
{
    int i, v;
    V3D_f point[3];
    
    for (i = 0; i < 3; i++) {
        point[i].c = makecol(r[i],g[i],b[i]);
        point[i].x = pointt[i].x;
        point[i].y = pointt[i].y;
        point[i].z = pointt[i].z;    }


    if (rendering_mode == RM_SOFTWARE) {
        triangle3d_f (double_buffer, POLYTYPE_GCOL|POLYTYPE_ZBUF,
                      NULL, &point[0], &point[1], &point[2]);
    }
    else if (rendering_mode == RM_OPENGL) {
        glBegin(GL_TRIANGLES);
            for (v = 0; v < 3; v++) {
                glColor3f(r[v]/255., g[v]/255., b[v]/255.);
                glVertex2f(pointt[v].x/(640/2) - 1.,
                           1. - pointt[v].y/(480/2));
            }
        glEnd();
    }
} // end GFX_Triangle_Gouraud


void // (r, g, b) is for colour of light and amount of light
GFX_Triangle_Textured(Vertex pointt[3], int r, int g, int b,
                      int u[3], int v[3], int tex)
{
    int i;
    V3D_f point[3];


    if (rendering_mode == RM_SOFTWARE) {
        for (i = 0; i < 3; i++) {
        point[i].c = 255;
        point[i].u = u[i];
        point[i].v = v[i];
        point[i].x = pointt[i].x;
        point[i].y = pointt[i].y;
        point[i].z = pointt[i].z;
    }
        set_multiply_blender (r, g, b, 255);
        triangle3d_f (double_buffer, POLYTYPE_PTEX_LIT|POLYTYPE_ZBUF,
                      pic[tex], &point[0], &point[1], &point[2]);
    }
    else if (rendering_mode == RM_OPENGL) {
        glBindTexture(GL_TEXTURE_2D, openGLpic[tex]);
        glColor3f((float)r/256., (float)g/256., (float)b/256.);
        glEnable (GL_TEXTURE_2D);
        glBegin(GL_TRIANGLES);
            for (i = 0; i < 3; i++) {
                glTexCoord2f((float)u[i]/pic_w[tex],
                             (float)(pic_h[tex]-v[i]) /pic_h[tex]);
                glVertex2f(pointt[i].x/(640/2) - 1.,
                           1. - pointt[i].y/(480/2));
            }
        glEnd();
        glDisable (GL_TEXTURE_2D);
    }
} // end GFX_Triangle_Textured


void
GFX_Triangle_Flat3D(Vertex pointt[3], int r, int g, int b)
{
    int v;
    V3D_f point[3];

    if (rendering_mode == RM_SOFTWARE) {
        point[0].c = makecol(r,g,b);
        for (v = 0; v < 3; v++) {
            persp_project_f (pointt[v].x, pointt[v].y, pointt[v].z+SCR_WIDTH/2,
                             &point[v].x, &point[v].y);
            //projection(pointt[v].x, pointt[v].y, pointt[v].z,
              //         &point[v].x, &point[v].y);
            point[v].y = SCR_HEIGHT - point[v].y;
            point[v].z = pointt[v].z+SCR_WIDTH/2;
        }
        triangle3d_f (double_buffer, POLYTYPE_FLAT|POLYTYPE_ZBUF,
                  NULL, &point[0], &point[1], &point[2]);
    }
    else if (rendering_mode == RM_OPENGL) {
        glBegin(GL_TRIANGLES);
            glColor3f(r/255., g/255., b/255.);

            for (v = 2; v >= 0; v--) {
                glVertex3f(pointt[v].x*scale,
                           pointt[v].y*scale,
                           -pointt[v].z*scale);
            }
        glEnd();
    }
} // end GFX_Triangle_Flat3D

void
GFX_Triangle_Gouraud3D(Vertex pointt[3], int r[3], int g[3], int b[3])
{
    int i, v, nv, out[7];
    V3D_f point[7], vtmp[7], vout[7];
    V3D_f *ppoint[7], *ptmp[7], *pout[7];


    if (rendering_mode == RM_SOFTWARE) {
        // Assign pointers for stupid clipping crap
        for (i = 0; i < 7; i++) {
            //
            ppoint[i] = &point[i];
            if (i < 3) {
                point[i].x=pointt[i].x*scale;
                point[i].y=pointt[i].y*scale;
                point[i].z=pointt[i].z*scale;
            }
            pout[i] = &vout[i];
            ptmp[i] = &vtmp[i];
        }

        nv = clip3d_f(POLYTYPE_GCOL, 0,
                      (YON_CLIP_MAX+SCR_WIDTH/2)*scale,
                      3,(AL_CONST V3D_f**)ppoint,pout,ptmp,out);
                      
        for (i = 0; i < nv; i++) {

            if (i < 3) {
                point[i].c = makecol(r[i],g[i],b[i]);
            }
            else {
                point[i].c = point[i - 3].c;
            }
                          
            persp_project_f (vout[i].x, vout[i].y, vout[i].z+SCR_WIDTH/2*scale,
                             &point[i].x, &point[i].y);

            point[i].y = SCR_HEIGHT - point[i].y*scale;
//            point[i].z = pointt[i].z+SCR_WIDTH/2*scale;
            point[i].z = vout[i].z+SCR_WIDTH/2*scale;
        }

        polygon3d_f(double_buffer, POLYTYPE_GCOL|POLYTYPE_ZBUF,
                    NULL, nv, ppoint);
        //triangle3d_f (double_buffer, POLYTYPE_GCOL|POLYTYPE_ZBUF,
        //              NULL, &point[0], &point[1], &point[2]);
    }
    else if (rendering_mode == RM_OPENGL) {
        glBegin(GL_TRIANGLES);
            for (v = 2; v >= 0; v--) {
                glColor3f(r[v]/255., g[v]/255., b[v]/255.);
                glVertex3f(pointt[v].x*scale,
                           pointt[v].y*scale,
                           -pointt[v].z*scale);
            }
        glEnd();
    }
} // end GFX_Triangle_Gouraud3D


void // (r, g, b) is for colour of light and amount of light
GFX_Triangle_Textured3D(Vertex pointt[3], int r, int g, int b,
                      int u[3], int v[3], int tex)
{
    int i;
    V3D_f point[3];


    if (rendering_mode == RM_SOFTWARE) {
        for (i = 0; i < 3; i++) {
            point[i].c = 255;
            point[i].u = u[i];
            point[i].v = v[i];
            persp_project_f (pointt[i].x, pointt[i].y, pointt[i].z+SCR_WIDTH/2,
                             &point[i].x, &point[i].y);
            //projection(pointt[i].x, pointt[i].y, pointt[i].z,
              //         &point[i].x, &point[i].y);
            point[i].y = SCR_HEIGHT - point[i].y;
            point[i].z = pointt[i].z+SCR_WIDTH/2;
        }
        set_multiply_blender (r, g, b, 255);
        triangle3d_f (double_buffer, POLYTYPE_PTEX_LIT|POLYTYPE_ZBUF,
                      pic[tex], &point[0], &point[1], &point[2]);
    }
    else if (rendering_mode == RM_OPENGL) {
        glBindTexture(GL_TEXTURE_2D, openGLpic[tex]);
        glColor3f((float)r/256., (float)g/256., (float)b/256.);
        glEnable (GL_TEXTURE_2D);
        glBegin(GL_TRIANGLES);
            for (i = 2; i >= 0; i--) {
                glTexCoord2f((float)u[i]/pic_w[tex],
                             (float)(pic_h[tex]-v[i]) /pic_h[tex]);
               glVertex3f(pointt[i].x*scale,
                          pointt[i].y*scale,
                          -pointt[i].z*scale);
            }
        glEnd();
        glDisable (GL_TEXTURE_2D);
    }
} // end GFX_Triangle_Textured3D

void
GFX_Clear_Buffer(void)
{
    if (rendering_mode == RM_SOFTWARE) {
        clear_zbuffer(zbuf,0);
    }
} // end GFX_Clear_Buffer

static void
myPerspective(GLfloat fov,GLfloat aspect,GLfloat nearr,GLfloat farr)
{
	GLfloat range;

    range = nearr * tan((fov/2.) * GFX_PI / 180.);
	glFrustum(-range*aspect,range*aspect,-range,range,nearr,farr);
}

static void
projection(float x,float y,float z,float *x2,float *y2)
{//don't use triangle 3d with this
    *x2 =  (SCR_WIDTH/2.) + x* SCR_WIDTH / z;
    *y2 =  (SCR_HEIGHT/2.)- y * SCR_WIDTH / z;
}
