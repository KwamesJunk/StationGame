// Renderer (RN) Module
// This won't be easy
// Begun 2004/9/14
// Copyright Kwame Alexander

#include "renderer.h"

// Prototypes
static void World_to_Camera (Vertex *world_ver, Vertex *camera_ver);
static void World_to_Camera_Face (Vertex world_ver[], Vertex camera_ver[]);
static void Camera_to_Screen (Vertex *camera_ver, Vertex *screen_ver);
static void Camera_to_Screen_Face (Vertex camera_ver[], Vertex screen_ver[]);
static void Polygon_Quicksort (float *A, int p, int r, int *p_list);
static void Security_Camera (BITMAP *buffer);
static void Highlight_Lamps (void);
static float Lamp_Falloff (float r, float x);

// fix these later (evil globals)
static int num_polygons, num_cameras;
static Polygon_ *polygon_list[MAX_POLYGONS];
static Camera camera[MAX_CAMERAS];
static int max_polygons = 0, active_camera, num_lamps;
static Lamp lamp[MAX_LAMPS], ambient;
extern int rendering_mode;

void
RN_Initialize (void)
{
    int f;

    
    num_polygons = 0;
    for (f = 0; f < MAX_POLYGONS; f++) {
        polygon_list[f] = (Polygon_ *)malloc (sizeof (Polygon_));
    }
    
    // Set up ambient light (location doesn't matter)
    ambient.r = 1.;
    ambient.g = 1.;
    ambient.b = 1.;
    ambient.brightness = .1;

    active_camera = 0;
    num_cameras = 0;
    num_lamps = 0;
} // end RN_Initialize

void RN_Shutdown (void)
{
    int f;
    char temp[30];
    FILE *fp;

    for (f = 0; f < MAX_POLYGONS; f++) {
        free (polygon_list[f]);
    }
    sprintf(temp,"Max Polygons: %d", max_polygons);
    GU_Filecheck("max_poly.txt",temp);
} // end RN_Shutdown

void
RN_Render (void)
{
    int v, f, lit, face_type, num_vertices, vertex_index, l;
    int r[3], g[3], b[3];
    float dp, red, green, blue, d_falloff, distance, l_falloff;
    float min_x, min_y, camera_min_z;
    float max_x, max_y, camera_max_z;
    Vertex screen_ver[3], world_ver[3], camera_ver[3];
    Vector sightline, light, camera_vec;
    FILE *fp;


    //Highlight_Lamps();
    RN_Camera_Tracking_Update ();

    for (f = 0; f < num_polygons; f++) {

        // Convenience
        num_vertices = 3;
        //obj = polygon_list[f]->obj;
        face_type = polygon_list[f]->type;

        // For light falloff due to distance
        distance = vector_length_f (camera[active_camera].location.x-polygon_list[f]->centre.x,
                                    camera[active_camera].location.y-polygon_list[f]->centre.y,
                                    camera[active_camera].location.z-polygon_list[f]->centre.z);

        // Falloff for distance from camera
        /*if (distance >= FALLOFF_MIN && distance < FALLOFF_MAX) {
            d_falloff = -1./(FALLOFF_MAX - FALLOFF_MIN) * distance +
                        FALLOFF_MAX/(FALLOFF_MAX - FALLOFF_MIN);
        }
        else if (distance >= FALLOFF_MAX) {
            d_falloff = 0.;
        }
        else {*/
            d_falloff = 1.;
        //}

        min_x = min_y = camera_min_z = 1000000.;
        max_x = max_y = camera_max_z = -1000000.;


        World_to_Camera_Face (polygon_list[f]->vertex, camera_ver);
        Camera_to_Screen_Face (camera_ver, screen_ver);

        if (rendering_mode == RM_SOFTWARE) {
            for (v = 0; v < 3; v++) {
                // Find maxima and minima for clipping
                // Hither clip
                if (camera_ver[v].z < camera_min_z) {
                    camera_min_z = camera_ver[v].z;
                }
               /* // Left clip
                if (screen_ver[v].x < min_x) {
                    min_x = screen_ver[v].x;
                }
                // Bottom clip
                if (screen_ver[v].y < min_y) {
                    min_y = screen_ver[v].y;
                }*/

                // Yon clip
                if (camera_ver[v].z > camera_max_z) {
                    camera_max_z = camera_ver[v].z;
                }
                // Right clip
              /*  if (screen_ver[v].x > max_x) {
                    max_x = screen_ver[v].x;
                }
                // Top clip
                if (screen_ver[v].y > max_y) {
                    max_y = screen_ver[v].y;
                }*/
            } // end for vertices*/
        }
        else if (rendering_mode == RM_OPENGL) {
            camera_max_z = SCR_WIDTH / 2. + 1.;
        }
        
        camera_vec.x = 0.;
        camera_vec.y = 0.;
        camera_vec.z = 1.;
        VM_Vector_Rotate (&camera_vec, &camera_vec, camera[active_camera].pitch,
                          camera[active_camera].yaw, camera[active_camera].roll);
        VM_Vector_Normalize(&camera_vec, &camera_vec);
        VM_Vector_Scale(&camera_vec, -SCR_WIDTH/2, &camera_vec);
        camera_vec.x += camera[active_camera].location.x;
        camera_vec.y += camera[active_camera].location.y;
        camera_vec.z += camera[active_camera].location.z;

        VM_Vector_Create (&camera_vec, &polygon_list[f]->centre, &sightline);
        dp = VM_Dot_Product (&sightline, &polygon_list[f]->normal);

        // Cull and clip!
        if (camera_max_z > SCR_WIDTH / 2. &&  dp > 0.)
            
        {
            // Choose rendering style and do it!
            switch (face_type)
            {
            case PT_FLAT:
                red = ambient.r * ambient.brightness;
                green = ambient.g * ambient.brightness;
                blue = ambient.b * ambient.brightness;

                for (l = 0; l < num_lamps; l++) {
                    if (lamp[l].on) {
                        
                        // Create appropriate vectors for calculation
                        VM_Vector_Create (&lamp[l].location, &polygon_list[f]->centre, &light);
                        // Lamp distance falloff calculation
                        l_falloff = Lamp_Falloff(lamp[l].radius, VM_Vector_Length (&light));
                              //1. - VM_Vector_Length (&light) / lamp[l].radius;
                        if (l_falloff < 0.) {
                            l_falloff = 0.;//continue;
                        }
                        
                        normalize_vector_f (&light.x, &light.y, &light.z);

                        // lamp intensity (due to angle and brightness)
                        dp = VM_Dot_Product (&light, &polygon_list[f]->normal);
                        if (dp < 0) continue;
                        
                        red += dp * lamp[l].r * lamp[l].brightness * l_falloff;
                        green += dp * lamp[l].g * lamp[l].brightness * l_falloff;
                        blue += dp * lamp[l].b * lamp[l].brightness * l_falloff;
                    }
                }

                // Distance light falloff
                red *= d_falloff;
                green *= d_falloff;
                blue *= d_falloff;

                if (red > 1.) {
                    red = 1.;
                }
                if (red < 0.) {
                    red = 0.;
                }

                if (green > 1.) {
                    green = 1.;
                }
                if (green < 0.) {
                    green = 0.;
                }

                if (blue > 1.) {
                    blue = 1.;
                }
                if (blue < 0.) {
                    blue = 0.;
                }

                // Calculate colour
                red *= (float)polygon_list[f]->colour.r;
                green *=(float)polygon_list[f]->colour.g;
                blue *=(float)polygon_list[f]->colour.b;

                GFX_Triangle_Flat3D(camera_ver, (int)red, (int)green,
                                  (int)blue);

                break;
            case PT_GOURAUD:
                for (v = 0; v < 3; v++) {
                    red = ambient.r * ambient.brightness;
                    green = ambient.g * ambient.brightness;
                    blue = ambient.b * ambient.brightness;

                    for (l = 0; l < num_lamps; l++) {
                        if (lamp[l].on) {
                            VM_Vector_Create (&lamp[l].location, &polygon_list[f]->vertex[v], &light);
                            // Lamp distance falloff calculation
                            l_falloff = Lamp_Falloff(lamp[l].radius, VM_Vector_Length (&light));
                                      //1. - VM_Vector_Length (&light) / lamp[l].radius;
                            if (l_falloff < 0.) {
                                l_falloff = 0.;//continue;
                            }
                            
                            normalize_vector_f (&light.x, &light.y, &light.z);
  
                            // lamp intensity (due to angle)
                            dp = VM_Dot_Product (&light,
                                         &polygon_list[f]->vertex_normal[v]);
                            if (dp < 0) continue;
                            
                            red += dp * lamp[l].r * lamp[l].brightness * l_falloff;
                            green += dp * lamp[l].g * lamp[l].brightness * l_falloff;
                            blue += dp * lamp[l].b * lamp[l].brightness * l_falloff;
                        }
                    }

                    // Distance light falloff
                    red *= d_falloff;
                    green *= d_falloff;
                    blue *= d_falloff;

                    if (red > 1.) {
                        red = 1.;
                    }
                    if (red < 0.) {
                       red = 0.;
                    }

                    if (green > 1.) {
                       green = 1.;
                    }
                    if (green < 0.) {
                       green = 0.;
                    }

                    if (blue > 1.) {
                       blue = 1.;
                    }
                    if (blue < 0.) {
                       blue = 0.;
                    }

                    // Calculate colour
                    red *= (float)polygon_list[f]->vertex_colour[v].r;
                    green *= (float)polygon_list[f]->vertex_colour[v].g;
                    blue *= (float)polygon_list[f]->vertex_colour[v].b;

                    r[v] = (int)red;
                    g[v] = (int)green;
                    b[v] = (int)blue;
                }

                GFX_Triangle_Gouraud3D(camera_ver,r,g,b);

                break;
            case PT_GOURAUD_FLAT:
                for (v = 0; v < num_vertices; v++) {

                    //vertex_index = polygon_list[f]->vertex_index[v];

                    red = ambient.r * ambient.brightness;
                    green = ambient.g * ambient.brightness;
                    blue = ambient.b * ambient.brightness;

                    for (l = 0; l < num_lamps; l++) {
                        if  (lamp[l].on) {
                            VM_Vector_Create (&lamp[l].location, &polygon_list[f]->centre, &light);
                            // Lamp distance falloff calculation
                            l_falloff = Lamp_Falloff(lamp[l].radius, VM_Vector_Length (&light));
                                        //1 - VM_Vector_Length (&light) / lamp[l].radius;
                            if (l_falloff < 0.) {
                                l_falloff = 0.; // continue
                            }
                            
                            normalize_vector_f (&light.x, &light.y, &light.z);

                            dp = VM_Dot_Product (&light, &polygon_list[f]->normal);
                            if (dp < 0) continue;
                            
                            // lamp intensity (due to angle) fix later
                            red += dp * lamp[l].r * lamp[l].brightness * l_falloff;
                            green += dp * lamp[l].g * lamp[l].brightness * l_falloff;
                            blue += dp * lamp[l].b * lamp[l].brightness * l_falloff;
                        }
                    }
                    // Distance light falloff
                    red *= d_falloff;
                    green *= d_falloff;
                    blue *= d_falloff;

                    if (red > 1.) {
                        red = 1.;
                    }
                    if (red < 0.) {
                       red = 0.;
                    }

                    if (green > 1.) {
                       green = 1.;
                    }
                    if (green < 0.) {
                       green = 0.;
                    }

                    if (blue > 1.) {
                       blue = 1.;
                    }
                    if (blue < 0.) {
                       blue = 0.;
                    }
                    // Calculate colour
                    red *= (float)polygon_list[f]->vertex_colour[v].r;
                    green *= (float)polygon_list[f]->vertex_colour[v].g;
                    blue *= (float)polygon_list[f]->vertex_colour[v].b;

                    r[v] = (int)red;
                    g[v] = (int)green;
                    b[v] = (int)blue;

                }//end for//Graphics(above)

                GFX_Triangle_Gouraud3D(camera_ver,r,g,b);

                break;
            case PT_TEX:
                red = ambient.r * ambient.brightness;
                green = ambient.g * ambient.brightness;
                blue = ambient.b * ambient.brightness;

                
                for (l = 0; l < num_lamps; l++) {
                    if (lamp[l].on) {
                        // Create appropriate vectors for calculation
                        VM_Vector_Create (&lamp[l].location, &polygon_list[f]->centre, &light);
                        // Lamp distance falloff calculation
                        l_falloff = Lamp_Falloff(lamp[l].radius, VM_Vector_Length (&light));
                                //1 - VM_Vector_Length (&light) / lamp[l].radius;
                        if (l_falloff < 0.) {
                            l_falloff = 0.; // continue
                        }
                            
                        normalize_vector_f (&light.x, &light.y, &light.z);

                        dp = VM_Dot_Product (&light, &polygon_list[f]->normal);
                        if (dp < 0) continue;
                        
                        red += dp * lamp[l].r * lamp[l].brightness * l_falloff;
                        green += dp * lamp[l].g * lamp[l].brightness * l_falloff;
                        blue += dp * lamp[l].b * lamp[l].brightness * l_falloff;
                    }
                }

                
                // Distance light falloff
                red *= d_falloff;
                green *= d_falloff;
                blue *= d_falloff;

                if (red > 1.) {
                    red = 1.;
                }
                if (red < 0.) {
                    red = 0.;
                }

                if (green > 1.) {
                    green = 1.;
                }
                if (green < 0.) {
                    green = 0.;
                }

                if (blue > 1.) {
                    blue = 1.;
                }
                if (blue < 0.) {
                    blue = 0.;
                }

                // Calculate colour
                red *= 255.;
                green *= 255.;
                blue *= 255.;

                GFX_Triangle_Textured3D(camera_ver, (int)red, (int)green,
                                      (int)blue, polygon_list[f]->u,
                                      polygon_list[f]->v, polygon_list[f]->texture);
                break;
            case PT_ATEX:
                /*red = ambient.r * ambient.brightness;
                green = ambient.g * ambient.brightness;
                blue = ambient.b * ambient.brightness;

                for (l = 0; l < num_lamps; l++) {
                    if (lamp[l].on) {
                        // Create appropriate vectors for calculation
                        VM_Vector_Create (&lamp[l].location, &polygon_list[f]->centre, &light);
                        normalize_vector_f (&light.x, &light.y, &light.z);
                        light.x = -light.x;
                        light.z = -light.z;

                        // lamp intensity (due to angle and brightness)
                        dp = VM_Dot_Product (&light, &polygon_list[f]->normal);
                        if (dp < 0) continue;
                        
                        red += dp * lamp[l].r * lamp[l].brightness;
                        green += dp * lamp[l].g * lamp[l].brightness;
                        blue += dp * lamp[l].b * lamp[l].brightness;
                    }
                }

                // Distance light falloff
                red *= d_falloff;
                green *= d_falloff;
                blue *= d_falloff;

                if (red > 1.) {
                    red = 1.;
                }
                if (red < 0.) {
                    red = 0.;
                }

                if (green > 1.) {
                    green = 1.;
                }
                if (green < 0.) {
                    green = 0.;
                }

                if (blue > 1.) {
                    blue = 1.;
                }
                if (blue < 0.) {
                    blue = 0.;
                }

                // Calculate colour
                red *= 255.;
                green *= 255.;
                blue *= 255.;

                // Set up for blending and add face (u,v)//Graphics
                for (v = 0; v < num_vertices; v++) {
                    screen_ver_ptr[v]->c = 255;
                    screen_ver_ptr[v]->u = polygon_list[f]->u[v];
                    screen_ver_ptr[v]->v = polygon_list[f]->v[v];
                }
                //Graphics
                set_multiply_blender ((int)red, (int)green, (int)blue, 255);
*//*
                    triangle3d_f (dest, POLYTYPE_ATEX_LIT|POLYTYPE_ZBUF,
                                    polygon_list[f]->texture, screen_ver_ptr[0],
                                     screen_ver_ptr[1], screen_ver_ptr[2]);
*/
               /* break;
            case PT_MASK:
                red = ambient.r * ambient.brightness;
                green = ambient.g * ambient.brightness;
                blue = ambient.b * ambient.brightness;

                for (l = 0; l < num_lamps; l++) {
                    if (lamp[l].on) {
                        // Create appropriate vectors for calculation
                        VM_Vector_Create (&lamp[l].location, &polygon_list[f]->centre, &light);
                        normalize_vector_f (&light.x, &light.y, &light.z);

                        // lamp intensity (due to angle and brightness)
                        dp = VM_Dot_Product (&light, &polygon_list[f]->normal);
                        if (dp > 0) continue;
                        
                        red += dp * lamp[l].r * lamp[l].brightness;
                        green += dp * lamp[l].g * lamp[l].brightness;
                        blue += dp * lamp[l].b * lamp[l].brightness;
                    }
                }

                // Distance light falloff
                red *= d_falloff;
                green *= d_falloff;
                blue *= d_falloff;

                if (red > 1.) {
                    red = 1.;
                }
                if (red < 0.) {
                    red = 0.;
                }

                if (green > 1.) {
                    green = 1.;
                }
                if (green < 0.) {
                    green = 0.;
                }

                if (blue > 1.) {
                    blue = 1.;
                }
                if (blue < 0.) {
                    blue = 0.;
                }

                // Calculate colour
                red *= 255.;
                green *= 255.;
                blue *= 255.;

                // Set up for blending and add face (u,v)
                for (v = 0; v < num_vertices; v++) {//Graphics
                    screen_ver_ptr[v]->c = 255;
                    screen_ver_ptr[v]->u = polygon_list[f]->u[v];
                    screen_ver_ptr[v]->v = polygon_list[f]->v[v];
                }
                //Graphics
                set_multiply_blender ((int)red, (int)green, (int)blue, 255);

                    polygon3d_f(dest, POLYTYPE_PTEX_MASK_LIT|POLYTYPE_ZBUF, polygon_list[f]->texture,
                                    num_vertices, screen_ver_ptr);
*/

              //  break;
            case PT_GLOW:
                    GFX_Triangle_Flat3D(camera_ver,
                                      polygon_list[f]->colour.r,
                                      polygon_list[f]->colour.g,
                                      polygon_list[f]->colour.b);
                break;
            case PT_TEX_GLOW:
                GFX_Triangle_Textured3D(camera_ver, 255, 255, 255,
                                      polygon_list[f]->u,
                                      polygon_list[f]->v, polygon_list[f]->texture);
                break;
            case PT_TRANS: // I'll work this out later
                break;
            case PT_WIREFRAME:// I'll work this out later
                break;
            case PT_REFLECT:// I'll work this out later
                break;
            case PT_REFRACT:// I'll work this out later
                break;
            default:
                break;
            } // end switch polytype
        } // end if not culled
    }// end for face

    if (num_polygons > max_polygons) max_polygons = num_polygons;
    
    num_polygons = 0;

    GFX_Clear_Buffer();

} // end RN_Render

static void
World_to_Camera (Vertex *world_ver, Vertex *camera_ver)
{
    int v;


    camera_ver->x = world_ver->x - camera[active_camera].location.x;
    camera_ver->y = world_ver->y - camera[active_camera].location.y;
    camera_ver->z = world_ver->z - camera[active_camera].location.z;

    VM_Vector_Rotate(camera_ver, camera_ver,
                     -camera[active_camera].pitch,
                     -camera[active_camera].yaw,
                     -camera[active_camera].roll);
} // end World_to_Camera

static void
World_to_Camera_Face (Vertex world_ver[], Vertex camera_ver[])
{
    int v;

    for (v = 0; v < 3; v++) {
    
        camera_ver[v].x = world_ver[v].x - camera[active_camera].location.x;
        camera_ver[v].y = world_ver[v].y - camera[active_camera].location.y;
        camera_ver[v].z = world_ver[v].z - camera[active_camera].location.z;

        VM_Vector_Rotate(&camera_ver[v], &camera_ver[v],
                     -camera[active_camera].pitch,
                     -camera[active_camera].yaw,
                     -camera[active_camera].roll);
    }
} // end World_to_Camera_Face

void
RN_Send_Polygon (Polygon_ *polygon)
{
    FILE *fp;
    
    if (num_polygons < MAX_POLYGONS - 1) {
        *polygon_list[num_polygons] = *polygon;
        ++num_polygons;
    }
    else {
        GU_Filecheck ("","Polygon overrun!");
        GU_Exit_Program ();
    }
} // end RN_Send_Polygon

static void
Polygon_Quicksort (float *A, int p, int r, int *p_list)
{
	int i, j, q, temp;
	float x, tempf;

	if (p < r) {
		x = A[p];
		i = p - 1;
		j = r + 1;
		q = -1;

		while (q != j) {
			do {
				--j;
			} while (A[j] > x);

			do {
				++i;
			} while (A[i] < x);

			if (i < j) {
				tempf = A[i];
				A[i] = A[j];
				A[j] = tempf;
				temp = p_list[i];
				p_list[i] = p_list[j];
				p_list[j] = temp;
			} /* end if */
			else {
				q = j;
			} /* end else */
		} /* end while */

		Polygon_Quicksort (A, p, q, p_list);
		Polygon_Quicksort (A, q + 1, r, p_list);
	} /* end if */
} // end Polygon_Quicksort

static void
Camera_to_Screen (Vertex *camera_ver, Vertex *screen_ver)
{
    int v;

    screen_ver->z = camera_ver->z;

    //Viewport crap
    persp_project_f (camera_ver->x, camera_ver->y,
                     camera_ver->z, &screen_ver->x, &screen_ver->y);
    screen_ver->y = SCR_HEIGHT - screen_ver->y;

} // end Camera_to_Screen

static void
Camera_to_Screen_Face (Vertex camera_ver[3], Vertex screen_ver[3])
{
    int v;
    for (v = 0; v < 3; v++) {

        screen_ver[v].z = camera_ver[v].z;

        //Viewport crap
        persp_project_f (camera_ver[v].x, camera_ver[v].y,
                         camera_ver[v].z, &screen_ver[v].x, &screen_ver[v].y);
        screen_ver[v].y = SCR_HEIGHT - screen_ver[v].y;
    }
} // end Camera_to_Screen_Face

//-------------Camera Section----------------------
int
RN_Camera_Init (float x, float y, float z, float pitch, float yaw,
                float roll, int tracking)
{char temp[50];
    camera[num_cameras].location.x = x;
    camera[num_cameras].location.y = y;
    camera[num_cameras].location.z = z;
    
    camera[num_cameras].direction.x = 0.;
    camera[num_cameras].direction.y = 0.;
    camera[num_cameras].direction.z = 1.;
    
    camera[num_cameras].pitch = pitch;
    camera[num_cameras].yaw = yaw;
    camera[num_cameras].roll = roll;
    
    VM_Vector_Rotate (&camera[num_cameras].direction,
               &camera[num_cameras].direction,
               pitch, yaw, roll);
    camera[num_cameras].tracking = tracking;
    
    //sprintf(temp,"camera: %d", num_cameras);
    //GU_Filecheck("",temp);
    ++num_cameras;
    return (num_cameras - 1);
} // end RN_Camera_Init

void
RN_Camera_Locate (int camera_num, int x, int y, int z)
{
    camera[camera_num].location.x = x;
    camera[camera_num].location.y = y;
    camera[camera_num].location.z = z;
} // end RN_Locate_Camera

void
RN_Camera_Aim (int camera_num, float pitch, float yaw, float roll)
{
    Camera *cam;
    
    cam = &camera[camera_num];

    camera[camera_num].pitch = pitch;
    camera[camera_num].yaw = yaw;
    camera[camera_num].roll = roll;
    
    camera[camera_num].direction.x = 0;
    camera[camera_num].direction.y = 0;
    camera[camera_num].direction.z = 1;
    VM_Vector_Rotate (&camera[camera_num].direction,
               &camera[camera_num].direction,
               pitch, yaw, roll);
} // end RN_Aim_Camera

float
RN_Camera_Get_X (int index)
{
    return (camera[index].location.x);
} // end RN_Get_Camera_X

float
RN_Camera_Get_Y (int index)
{
    return (camera[index].location.y);
} // end RN_Get_Camera_Y

float
RN_Camera_Get_Z (int index)
{
    return (camera[index].location.z);
} // end RN_Get_Camera_Z

float
RN_Camera_Get_Pitch (int index)
{
    return (camera[index].pitch);
} // end RN_Get_Camera_Pitch

float
RN_Camera_Get_Yaw (int index)
{
    return (camera[index].yaw);
} // end RN_Get_Camera_Yaw

float
RN_Camera_Get_Roll (int index)
{
    return (camera[index].roll);
} // end RN_Get_Camera_Roll

void
RN_Camera_Set_X (int index, float x)
{
    camera[index].location.x = x;
} // end RN_Set_Camera_X

void
RN_Camera_Set_Y (int index, float y)
{
    camera[index].location.y = y;
} // end RN_Set_Camera_Y

void
RN_Camera_Set_Z (int index, float z)
{
    camera[index].location.z = z;
} // end RN_Set_Camera_Z

void
RN_Camera_Set_Pitch (int index, float pitch)
{
    float diff;
    
    diff = pitch - camera[index].pitch;
    camera[index].pitch = pitch;
    VM_Vector_Rotate (&camera[index].direction,
               &camera[index].direction,
               diff, 0., 0.);
} // end RN_Set_Camera_Pitch

void
RN_Camera_Set_Yaw (int index, float yaw)
{
    float diff;

    diff = yaw - camera[index].yaw;
    camera[index].yaw = yaw;
    VM_Vector_Rotate (&camera[index].direction,
               &camera[index].direction,
               0, diff, 0);
} // end RN_Set_Camera_Yaw

void
RN_Camera_Set_Roll (int index, float roll)
{
    float diff;

    diff = roll - camera[index].roll;
    camera[index].roll = roll;
    VM_Vector_Rotate (&camera[index].direction,
               &camera[index].direction,
               0, 0, diff);
} // end RN_Set_Camera_Roll

void
RN_Camera_Rotate (int index, float pitch, float yaw, float roll)
{
    if (!camera[index].tracking) {
        camera[index].pitch += pitch;
        camera[index].yaw += yaw;
        camera[index].roll += roll;
        VM_Vector_Rotate (&camera[index].direction,
               &camera[index].direction,
               0., yaw, roll);
    }
} // end RN_Rotate_Camera

void
RN_Camera_Translate (int index, float x, float y, float z)
{
    //if (!camera[index].tracking) {
        camera[index].location.x += x;
        camera[index].location.y += y;
        camera[index].location.z += z;
    //}
} // end RN_Translate_Camera

void
RN_Camera_Reset (void)
{
    num_cameras = 0;
} // end RN_Reset_Cameras

void
RN_Camera_Tracking_Update (void)
{
    int c;
    float x, y, z, dp, pitch, yaw, roll,fx,fy,fz;
    FILE *fp;
    static int flag = 0;
    Vertex v;

    c = active_camera;

    if (camera[c].tracking) {

        v.x = camera[c].target->x - camera[c].location.x;
        v.y = camera[c].target->y - camera[c].location.y;
        v.z = camera[c].target->z - camera[c].location.z;

        fx = fabs(v.x);
        fy = fabs(v.y);
        fz = fabs(v.z);

        // Yaw
        if (fz > fx) {
            if (v.x > 0) {
                if (v.z > 0) {
                    camera[c].yaw = atan (fx/fz) * 360. / (2. * GFX_PI);
                }
                else {
                    camera[c].yaw = 180.- atan (fx/fz) * 360. / (2. * GFX_PI);
                }
            }
            else {
                if (v.z > 0) {
                    camera[c].yaw = 360.- atan (fx/fz) * 360. / (2. * GFX_PI);
                }
                else {
                    camera[c].yaw = 180.+ atan (fx/fz) * 360. / (2. * GFX_PI);
                }
            }
        }
        else {
            if (v.x > 0) {
                if (v.z > 0) {
                    camera[c].yaw = 90.- atan (fz/fx) * 360. / (2. * GFX_PI);
                }
                else {
                    camera[c].yaw = 90.+ atan (fz/fx) * 360. / (2. * GFX_PI);
                }
            }
            else {
                if (v.z > 0) {
                    camera[c].yaw = 270.+ atan (fz/fx) * 360. / (2. * GFX_PI);
                }
                else {
                    camera[c].yaw = 270.- atan (fz/fx) * 360. / (2. * GFX_PI);
                }
            }
        }

        VM_Vector_Rotate(&v, &v, 0., 360.-camera[c].yaw, 0.);
        
        fx = fabs(v.x);
        fy = fabs(v.y);
        fz = fabs(v.z);
        
        // Pitch
        if (fy >= fz) {
            if (v.y > 0.) {
                camera[c].pitch = 90.- atan(fz/fy) * 360./ (2. * GFX_PI);
            }
            else {
                camera[c].pitch = 270.+ atan(fz/fy) * 360./ (2. * GFX_PI);
            }
        }
        else {
            if (v.y > 0.) {
                camera[c].pitch = atan(fy/fz) * 360./ (2. * GFX_PI);
            }
            else {
                camera[c].pitch = 360.- atan(fy/fz) * 360./ (2. * GFX_PI);
            }
        }
    }
} // end RN_Tracking_Camera_Update

void
RN_Camera_Switch (int index)
{
    if (index >= 0 && index < num_cameras) {
        active_camera = index;
    }
} // end RN_Switch_Camera

void
RN_Camera_Set_Target (int index, Vertex *target)
{
    camera[index].target = target;
} // end RN_Set_Camera_Target

void
RN_Camera_Get_Direction (int index, Vector *v)
{
    v->x = camera[index].direction.x;
    v->y = camera[index].direction.y;
    v->z = camera[index].direction.z;
} // RN_Camera_Get_Direction

void
RN_Camera_Locate (int camera_num, float x, float y, float z)
{
    camera[camera_num].location.x = x;
    camera[camera_num].location.y = y;
    camera[camera_num].location.z = z;
}// end RN_Camera_Locate
//-------------End Camera Section------------------

void// This goes in Special Effects
Security_Camera_Effect (BITMAP *buffer)
{
    int i,y,l,r;

    for (i = 0; i < SCR_HEIGHT; i+=2) {
        hline (buffer, 0, i, SCR_WIDTH-1, makecol(0,0,0));
    }

    for (i = 0; i < 5; i++) {
        y = rand () % (SCR_HEIGHT/2);
        l = rand () % (SCR_WIDTH/2);
        r = (rand () % (SCR_WIDTH/2))+(SCR_WIDTH/2);
        hline (buffer, l, y * 2+1, r, makecol(0,0,0));
    }
} // end Security_Camera_Effect

//-------------Lamp Section------------------------
int
RN_Lamp_Init(float x, float y, float z, int red, int green, int blue,
             float brightness, float radius)
{
    if (num_lamps == MAX_LAMPS) {
        GU_Filecheck("", "Renderer->RN_Lamp_Init: Too many lamps");
        GU_Exit_Program ();
        return (-2);
    }
    
    lamp[num_lamps].location.x = x;
    lamp[num_lamps].location.y = y;
    lamp[num_lamps].location.z = z;
    lamp[num_lamps].r = (float)red / 255.;
    lamp[num_lamps].g = (float)green / 255.;
    lamp[num_lamps].b = (float)blue / 255.;
    lamp[num_lamps].brightness = brightness;
    lamp[num_lamps].on = RN_LAMP_ON;
    lamp[num_lamps].radius = radius;
    
    ++num_lamps;
    
    return (num_lamps - 1);
} // end RN_Lamp_Init

void
RN_Lamp_Get_Location(int index, Vertex *location)
{
    *location = lamp[index].location;
} // end RN_Lamp_Get_Location

int
RN_Lamp_Get_Red(int index)
{
    if (index == RN_AMBIENT) {
        return((int)(ambient.r*255.));
    }
    return ((int)(lamp[index].r*255.));
} // end RN_Lamp_Get_Red

int
RN_Lamp_Get_Green(int index)
{
    if (index == RN_AMBIENT) {
        return((int)(ambient.g*255.));
    }
    return((int)(lamp[index].g*255.));
} // end RN_Lamp_Get_Green

int
RN_Lamp_Get_Blue(int index)
{
    if (index == RN_AMBIENT) {
        return((int)(ambient.b*255.));
    }
    return((int)(lamp[index].b*255.));
} // end RN_Lamp_Get_Blue


float
RN_Lamp_Get_Brightness(int index)
{
    if (index == RN_AMBIENT) {
        return(ambient.brightness);
    }
    else {
        return(lamp[index].brightness);
    }
} // end RN_Lamp_Get_Brightness

void
RN_Lamp_Set_Colour(int index, int r, int g, int b)
{
    if (index == RN_AMBIENT) {
        if (r > 0) {
            ambient.r = r / 255.;
        }
        if (g > 0) {
            ambient.g = g / 255.;
        }
        if (b > 0) {
            ambient.b = b / 255.;
        }
    }
    else {
        if (r > 0) {
            lamp[index].r = r / 255.;
        }
        if (g > 0) {
            lamp[index].g = g / 255.;
        }
        if (b > 0) {
            lamp[index].b = b / 255.;
        }
    }
} // end RN_Lamp_Set_Colour

void
RN_Lamp_Set_Brightness(int index, float brightness)
{
    if (index = RN_AMBIENT) {
        ambient.brightness = brightness;
    }
    else {
        lamp[index].brightness = brightness;
    }
} // end RN_Lamp_Set_Brightness

void
RN_Lamp_Set_Location(int index, float x, float y, float z)
{
    lamp[index].location.x = x;
    lamp[index].location.y = y;
    lamp[index].location.z = z;
} // end RN_Lamp_Set_Location

void
RN_Lamp_Set_Status(int index, int status)
{
    lamp[index].on = status;
} // end RN_Lamp_Set_Status

int
RN_Lamp_Get_Status(int index)
{
    return(lamp[index].on);
} // end RN_Lamp_Set_Status

void
RN_Lamp_Translate(int index, float x, float y, float z)
{
    lamp[index].location.x += x;
    lamp[index].location.y += y;
    lamp[index].location.z += z;
} // end RN_Lamp_Translate

void
RN_Lamp_Adjust_Colour(int index, int r, int g, int b)
{
    if (index == RN_AMBIENT) {
        ambient.r += (r / 255.);
        ambient.g += (g / 255.);
        ambient.b += (b / 255.);
    }
    else {
        lamp[index].r += (r / 255.);
        lamp[index].g += (g / 255.);
        lamp[index].b += (b / 255.);
    }
} // end RN_Lamp_Adjust_Colour

void
RN_Lamp_Adjust_Brightness(int index, float bright)
{
    if (index == RN_AMBIENT) {
        ambient.brightness += bright;
    }
    else {
        lamp[index].brightness += bright;
    }
} // end RN_Lamp_Adjust_Brightness

void
RN_Lamp_Status_Toggle(int index)
{
    if (index == RN_AMBIENT) {
    
        if (ambient.on) {
            ambient.on = RN_LAMP_OFF;
        }
        else {
            ambient.on = RN_LAMP_ON;
        }
    }
    else {
        if (lamp[index].on) {
            lamp[index].on = RN_LAMP_OFF;
        }
        else {
            lamp[index].on = RN_LAMP_ON;
        }
    }
} // end RN_Lamp_Status_Toggle

void
RN_Lamp_Reset(void)
{
    int l;
    
    for (l = 0; l < num_lamps; l++) {
        lamp[l].on = RN_LAMP_OFF;
    }
    num_lamps = 0;
} // end RN_Lamp_Reset
//-------------End Lamp Section--------------------

static void
Highlight_Lamps (void)
{
    int l, x, y, r, g, b;
    float brightness;
    Polygon_ poly;
    
    for (l = 0; l < num_lamps; l++) {
        brightness = lamp[l].brightness > 1. ? 1.:lamp[l].brightness;
        brightness = brightness < 0. ? 0.:brightness;

        r = (int)(lamp[l].r*255*brightness);
        g = (int)(lamp[l].g*255*brightness);
        b = (int)(lamp[l].b*255*brightness);
        poly.centre=lamp[l].location;
        poly.colour.r= r;//(int)(*brightness);
        poly.colour.g= g;//(int)(255*brightness);
        poly.colour.b= b;//(int)(255*brightness);
        poly.normal.x = 0;
        poly.normal.y = 0;
        poly.normal.z = -1;
        poly.type=PT_GLOW;
        poly.vertex[0].x = poly.centre.x + 10;
        poly.vertex[0].y = poly.centre.y;
        poly.vertex[0].z = poly.centre.z;
        poly.vertex[1].x = poly.centre.x - 10;
        poly.vertex[1].y = poly.centre.y;
        poly.vertex[1].z = poly.centre.z;
        poly.vertex[2].x = poly.centre.x;
        poly.vertex[2].y = poly.centre.y+10;
        poly.vertex[2].z = poly.centre.z;
        *polygon_list[num_polygons++]=poly;
        poly.centre=lamp[l].location;
        poly.colour.r= r;//(int)(255*brightness);
        poly.colour.g= g;//(int)(255*brightness);
        poly.colour.b= b;//(int)(255*brightness);
        poly.normal.x = 0;
        poly.normal.y = 0;
        poly.normal.z = 1;
        poly.type=PT_GLOW;
        poly.vertex[0].x = poly.centre.x + 10;
        poly.vertex[0].y = poly.centre.y;
        poly.vertex[0].z = poly.centre.z;
        poly.vertex[2].x = poly.centre.x - 10;
        poly.vertex[2].y = poly.centre.y;
        poly.vertex[2].z = poly.centre.z;
        poly.vertex[1].x = poly.centre.x;
        poly.vertex[1].y = poly.centre.y+10;
        poly.vertex[1].z = poly.centre.z;
        *polygon_list[num_polygons++]=poly;
        
        poly.centre=lamp[l].location;
        poly.colour.r= r;//(int)(255*brightness);
        poly.colour.g= g;//(int)(255*brightness);
        poly.colour.b= b;//(int)(0*brightness);
        poly.normal.x = 1;
        poly.normal.y = 0;
        poly.normal.z = 0;
        poly.type=PT_GLOW;
        poly.vertex[0].x = poly.centre.x;
        poly.vertex[0].y = poly.centre.y;
        poly.vertex[0].z = poly.centre.z + 10;
        poly.vertex[1].x = poly.centre.x;
        poly.vertex[1].y = poly.centre.y;
        poly.vertex[1].z = poly.centre.z - 10;
        poly.vertex[2].x = poly.centre.x;
        poly.vertex[2].y = poly.centre.y+10;
        poly.vertex[2].z = poly.centre.z;
        *polygon_list[num_polygons++]=poly;
        poly.centre=lamp[l].location;
        poly.colour.r= r;//(int)(255*brightness);
        poly.colour.g= g;//(int)(255*brightness);
        poly.colour.b= b;//(int)(0*brightness);
        poly.normal.x = -1;
        poly.normal.y = 0;
        poly.normal.z = 0;
        poly.type=PT_GLOW;
        poly.vertex[0].x = poly.centre.x;
        poly.vertex[0].y = poly.centre.y;
        poly.vertex[0].z = poly.centre.z + 10;
        poly.vertex[2].x = poly.centre.x;
        poly.vertex[2].y = poly.centre.y;
        poly.vertex[2].z = poly.centre.z - 10;
        poly.vertex[1].x = poly.centre.x;
        poly.vertex[1].y = poly.centre.y+10;
        poly.vertex[1].z = poly.centre.z;
        *polygon_list[num_polygons++]=poly;
    }
}// end Highlight_Lamps

float
RN_Lamp_Get_X (int index)
{
    return (lamp[index].location.x);
}// end Lamp_Get_X

float
RN_Lamp_Get_Y (int index)
{
    return (lamp[index].location.y);
}// end Lamp_Get_Y

float
RN_Lamp_Get_Z (int index)
{
    return (lamp[index].location.z);
}// end Lamp_Get_Z

static float
Lamp_Falloff (float r, float x)
{
    float m, b;
    
    m = 0.99 * (r+1.)/(r);
    b = 1. - m;
    
    //return (m*(1./x*x) + b);
    return (1. - x / r); // linear
}// end Lamp_Falloff

int
RN_Camera_Get_Current(void)
{
    return(active_camera);
}// end RN_Camera_Get_Current
