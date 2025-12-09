// Physics (PH) module
// Started 2005/03/27
// Just for fun!
// Copyright Kwame Alexander
// Later add forces!

#include "physics.h"

static void Grid_Update (int index, Vertex *old_loc, Vertex *new_loc);
static void Grid_Get_List (Vertex *location, int list[PH_MAX_NODES*7],
                    int *num_nodes);
static void Update_Collisions (void);

static int used[PH_MAX_MATTER], grid_defined;
static float force[10], ground = -400.;
static Matter *matter[PH_MAX_MATTER];
static Grid grid;


void
PH_Initialize (void)
{
    int i;

    
    for (i = 0; i < PH_MAX_MATTER; i++) {
        used[i] = 0;
    }

    
    force[0] = -.1;// Gravity
    grid_defined = 0;
    PH_Create_Universe (-5500., 5500., -900., 2500., -2500., 10500.);

}// end PH_Initialize


void
PH_Shutdown (void)
{
    int i;
    
    for (i = 0; i < PH_MAX_MATTER; i++) {
        PH_Destroy_Matter (i);
    }
    PH_Destroy_Universe ();
}// end PH_Shutdown


int
PH_Create_Matter (float x, float y, float z,
                  float x_vel, float y_vel, float z_vel,
                  float mass, float elasticity)
{
    int i, j;
    Matter *m;
    

    for (i = 0; i < PH_MAX_MATTER; i++) {
        if (!used[i]) {
            break;
        }
    }
    
    if (i == PH_MAX_MATTER) {
        GU_Filecheck ("", "Physics->PH_Create_Matter: Too many instances");
        GU_Exit_Program ();
    }
    
    used[i] = 1;
    matter[i] = (Matter *)malloc(sizeof (Matter) + 1);
    m = matter[i];
    
    m->loc.x = x;
    m->loc.y = y;
    m->loc.z = z;
    m->vel.x = x_vel;
    m->vel.y = y_vel;
    m->vel.z = z_vel;
    m->mass = mass;
    m->elasticity = elasticity;
    
    Grid_Update(i, &m->loc, &m->loc);
    
    for (j = 0; j < PH_MAX_NODES * 7; j++) {
        m->collision[j] = -1;
    }
    return (i);
}// end PH_Create_Matter


int
PH_Create_Matter_V (Vertex *location, Vertex *velocity,
                    float mass, float elasticity)
{
    int i, j;
    Matter *m;

    for (i = 0; i < PH_MAX_MATTER; i++) {
        if (!used[i]) {
            break;
        }
    }

    if (i == PH_MAX_MATTER) {
        GU_Filecheck ("", "Physics->PH_Create_Matter: Too many instances");
        GU_Exit_Program ();
    }

    used[i] = 1;
    matter[i] = (Matter *)malloc(sizeof (Matter) + 1);
    m = matter[i];

    m->loc.x = location->x;
    m->loc.y = location->y;
    m->loc.z = location->z;
    m->vel.x = velocity->x;
    m->vel.y = velocity->y;
    m->vel.z = velocity->z;
    m->mass = mass;
    m->elasticity = elasticity;
    
    Grid_Update(i, &m->loc, &m->loc);
    
    for (j = 0; j < PH_MAX_NODES * 7; j++) {
        m->collision[j] = -1;
    }
    
    return (i);
}// end PH_Create_Matter_V


void
PH_Destroy_Matter (int matter_num)
{
    if (used[matter_num]) {
        free(matter[matter_num]);
        used[matter_num] = 0;
    }
}// end PH_Destroy_Matter


void
PH_Update (void)
{
    int i;
    Matter *m;
    Vertex old_loc;
    
    Update_Collisions ();
    
    for (i = 0; i < PH_MAX_MATTER; i++) {
        if (used[i]) {
            m = matter[i];
            old_loc.x = m->loc.x;
            old_loc.y = m->loc.y;
            old_loc.z = m->loc.z;

            if (m->mass > 0.) {
                m->vel.y += force[0];
            }

            if (!RM_Collision (m->loc.x+m->vel.x, m->loc.y, m->loc.z)) {
                m->loc.x += m->vel.x;
            }
            else {
                 m->vel.x = -m->vel.x*m->elasticity;// bounce!
            }
            if (!RM_Collision (m->loc.x, m->loc.y+m->vel.y, m->loc.z) &&
                m->loc.y > ground - m->vel.y)
            {
                m->loc.y += m->vel.y;
            }
            else {
                 m->vel.y = -m->vel.y*m->elasticity;// bounce!
            }
            if (!RM_Collision (m->loc.x, m->loc.y, m->loc.z+m->vel.z)) {
                m->loc.z += m->vel.z;
            }
            else {
                m->vel.z = -m->vel.z*m->elasticity;// bounce!
            }
            Grid_Update (i, &old_loc, &m->loc);
        }
    }
}// end PH_Update


void
PH_Get_Location (int m_num, float *x, float *y, float *z)
{
    *x = matter[m_num]->loc.x;
    *y = matter[m_num]->loc.y;
    *z = matter[m_num]->loc.z;
}// end PH_Get_Location


void
PH_Set_Location (int m_num, float x, float y, float z)
{
    matter[m_num]->loc.x = x;
    matter[m_num]->loc.y = y;
    matter[m_num]->loc.z = z;
}// end PH_Get_Location


void
PH_Get_Veloctiy (int m_num, float *x, float *y, float *z)
{
    *x = matter[m_num]->vel.x;
    *y = matter[m_num]->vel.y;
    *z = matter[m_num]->vel.z;
}// end PH_Get_Veloctiy


void
PH_Set_Velocity (int m_num, float x_vel, float y_vel, float z_vel)
{
    matter[m_num]->vel.x = x_vel;
    matter[m_num]->vel.y = y_vel;
    matter[m_num]->vel.z = z_vel;
}// end PH_Set_Velocity


void
PH_Set_X_Velocity (int m_num, float x_vel)
{
    matter[m_num]->vel.x = x_vel;
}// end PH_Set_X_Velocity


void
PH_Set_Y_Velocity (int m_num, float y_vel)
{
    matter[m_num]->vel.y = y_vel;
}// end PH_Set_Y_Velocity


void
PH_Set_Z_Velocity (int m_num, float z_vel)
{
    matter[m_num]->vel.z = z_vel;
}// end PH_Set_Z_Velocity


void
PH_Add_Velocity (int m_num, float x_vel, float y_vel, float z_vel)
{
    matter[m_num]->vel.x += x_vel;
    matter[m_num]->vel.y += y_vel;
    matter[m_num]->vel.z += z_vel;
}// end PH_Add_Velocity

//----------------

// For optimizing collision-detection
void
PH_Create_Universe (float min_x, float max_x,
                    float min_y, float max_y,
                    float min_z, float max_z)
{
    int x, y, z, i;
    float x_length, y_length, z_length;
    char temp[20];

    grid_defined = 1;
    
    x_length = max_x - min_x;
    y_length = max_y - min_y;
    z_length = max_z - min_z;

    grid.x_length = (int)x_length / PH_SECTION_SIZE+1;
    grid.y_length = (int)y_length / PH_SECTION_SIZE+1;
    grid.z_length = (int)z_length / PH_SECTION_SIZE+1;

    grid.x_offset = -min_x;
    grid.y_offset = -min_y;
    grid.z_offset = -min_z;

    grid.section = (Section ***)malloc (sizeof(Section **) * grid.x_length);

    for (x = 0; x < grid.x_length; x++) {
        grid.section[x] = (Section **)malloc (sizeof(Section *) * grid.y_length);
        for (y = 0; y < grid.y_length; y++) {
            grid.section[x][y] = (Section *)malloc (sizeof(Section) * grid.z_length);
            for (z = 0; z < grid.z_length; z++) {
                for (i = 0; i < PH_MAX_NODES; i++) {
                    grid.section[x][y][z].node[i] = -1;
                }
            }
        }
    }
}// end PH_Define_Universe


void
PH_Destroy_Universe (void)
{
    int x, y, z;

    if (grid_defined) {
        for (x = 0; x < grid.x_length; x++) {
            for (y = 0; y < grid.y_length; y++) {
                free(grid.section[x][y]);
            }
            free(grid.section[x]);
        }
        free(grid.section);
        grid_defined = 0;
    }
}// end Destroy_Grid


static void
Grid_Update (int index, Vertex *old_loc, Vertex *new_loc)
{
    int x, y, z, old_x, old_y, old_z, i;
    char temp[20];

    x = (int)(new_loc->x + grid.x_offset) / PH_SECTION_SIZE;
    y = (int)(new_loc->y + grid.y_offset) / PH_SECTION_SIZE;
    z = (int)(new_loc->z + grid.z_offset) / PH_SECTION_SIZE;

    old_x = (int)(old_loc->x + grid.x_offset) / PH_SECTION_SIZE;
    old_y = (int)(old_loc->y + grid.y_offset) / PH_SECTION_SIZE;
    old_z = (int)(old_loc->z + grid.z_offset) / PH_SECTION_SIZE;

    if (x > grid.x_length || old_x > grid.x_length ||
        y > grid.y_length || old_y > grid.y_length ||
        z > grid.z_length || old_z > grid.z_length ||
        x < 0 || old_x < 0 ||
        y < 0 || old_y < 0 ||
        z < 0 || old_z < 0)
    {
        return;
    }

    for (i = 0; i < PH_MAX_NODES; i++) {
        if (grid.section[old_x][old_y][old_z].node[i] == index) {
            grid.section[old_x][old_y][old_z].node[i] = -1;
            break;
        }
    }

    for (i = 0; i < PH_MAX_NODES; i++) {
        if (grid.section[x][y][z].node[i] == -1) {
            grid.section[x][y][z].node[i] = index;
            break;
        }
    }
}// end Grid_Update


static void
Grid_Get_List (Vertex *location, int list[PH_MAX_NODES*7],
               int *num_nodes)
{
    int x, y, z, i, counter;


    x = (int)(location->x + grid.x_offset) / PH_SECTION_SIZE;
    y = (int)(location->y + grid.y_offset) / PH_SECTION_SIZE;
    z = (int)(location->z + grid.z_offset) / PH_SECTION_SIZE;

    if (x > grid.x_length || x < 0 ||
        y > grid.y_length || y < 0 ||
        z > grid.z_length || z < 0)
    {
        for (i = 0; i < PH_MAX_NODES*7; i++) {
            list[i] = -1;
        }
        return;
    }

    counter = 0;
    for (i = 0; i < PH_MAX_NODES; i++) {
        if (grid.section[x][y][z].node[i] != -1) {
            list[counter++] = grid.section[x][y][z].node[i];
        }
        
        if (z >= 1) {
            if (grid.section[x][y][z].node[i] != -1) {
                list[counter++] = grid.section[x][y][z-1].node[i];
            }
        }
        if (z < grid.z_length - 1) {
            if (grid.section[x][y][z].node[i] != -1) {
                list[counter++] = grid.section[x][y][z+1].node[i];
            }
        }
        if (y >= 1) {
            if (grid.section[x][y][z].node[i] != -1) {
                list[counter++] = grid.section[x][y-1][z].node[i];
            }
        }
        if (y < grid.y_length - 1) {
            if (grid.section[x][y][z].node[i] != -1) {
                list[counter++] = grid.section[x][y+1][z].node[i];
            }
        }
        if (x >= 1) {
            if (grid.section[x][y][z].node[i] != -1) {
                list[counter++] = grid.section[x-1][y][z].node[i];
            }
        }
        if (x < grid.x_length - 1) {
            if (grid.section[x][y][z].node[i] != -1) {
                list[counter++] = grid.section[x+1][y][z].node[i];
            }
        }
    }
    *num_nodes = counter;
}// end Grid_Get_List

void
PH_Collision (int m_num, int list[PH_MAX_NODES * 7], int *num_nodes)
{
    int i;
    
    for (i = 0; i < matter[m_num]->num_collisions; i++) {
        list[i] = matter[m_num]->collision[i];
    }
    *num_nodes = matter[m_num]->num_collisions;
}

static void
Update_Collisions (void)
{
    int m_num, m_node, j, list[PH_MAX_NODES * 7], num_nodes;
    Matter *m;
    
    for (m_num = 0; m_num < PH_MAX_MATTER; m_num++) {
        if (used[m_num]) {
            m = matter[m_num];
            Grid_Get_List(&m->loc, list, &num_nodes);
            m_node = 0;
            for (j = 0; j < num_nodes; j++) {
                if (list[j] != -1 && list[j] != m_num) {
                    if (VM_Distance (&m->loc,&matter[list[j]]->loc)
                        < 500.)
                    {
                        m->collision[m_node++] = list[j];
                    }
                }
            }
            m->num_collisions = m_node;
        }
    }
}// end Update_Collisions
