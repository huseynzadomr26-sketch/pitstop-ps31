
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sys/stat.h>

#include <io/pad.h>
#include <sysutil/sysutil.h>
#include <tiny3d.h>
#include <matrix.h>

#define MAX_DIRT 25
#define MAX_VERTS 16384
#define SAVE_DIR  "/dev_hdd0/game/PITS00001/USRDIR"
#define SAVE_FILE "/dev_hdd0/game/PITS00001/USRDIR/save.dat"

typedef struct {
    float x, y, z;
} Vec3;

typedef struct {
    Vec3 pos;
    int active;
    int pink;
} DirtSpot;

typedef struct {
    Vec3 v[MAX_VERTS];
    int vert_count;
    int loaded;
} SimpleMesh;

static SimpleMesh g_car_mesh;
static DirtSpot g_dirt[MAX_DIRT];
static int g_money = 0;
static int g_has_water_gun = 0;
static int g_pink_mode = 0;
static int g_running = 1;

static Vec3 g_player_pos = { 0.0f, 1.7f, 6.0f };
static float g_vel_y = 0.0f;
static float g_yaw = 0.0f;
static float g_pitch = 0.0f;

static void sysutil_callback(u64 status, u64 param, void *userdata) {
    if (status == SYSUTIL_EXIT_GAME) {
        g_running = 0;
    }
}

static void save_progress(void) {
    mkdir(SAVE_DIR, 0777);
    FILE *f = fopen(SAVE_FILE, "wb");
    if (f) {
        fwrite(&g_money, sizeof(int), 1, f);
        fclose(f);
    }
}

static void load_progress(void) {
    FILE *f = fopen(SAVE_FILE, "rb");
    if (f) {
        fread(&g_money, sizeof(int), 1, f);
        fclose(f);
    }
}

static void load_obj_mesh(const char *path, SimpleMesh *m) {
    m->vert_count = 0;
    m->loaded = 0;
    FILE *f = fopen(path, "r");
    if (!f) return;

    Vec3 *temp_v = (Vec3 *)malloc(sizeof(Vec3) * MAX_VERTS);
    int tv_count = 0;
    char line[256];

    while (fgets(line, sizeof(line), f)) {
        if (line[0] == 'v' && line[1] == ' ') {
            if (tv_count < MAX_VERTS) {
                sscanf(line + 2, "%f %f %f", &temp_v[tv_count].x, &temp_v[tv_count].y, &temp_v[tv_count].z);
                tv_count++;
            }
        } else if (line[0] == 'f' && line[1] == ' ') {
            int i0 = 0, i1 = 0, i2 = 0;
            char *p = line + 2;
            i0 = atoi(p);
            p = strchr(p, ' ');
            if (p) {
                i1 = atoi(p + 1);
                p = strchr(p + 1, ' ');
                if (p) i2 = atoi(p + 1);
            }
            if (i0 > 0 && i1 > 0 && i2 > 0 && m->vert_count + 3 <= MAX_VERTS) {
                if (i0 <= tv_count && i1 <= tv_count && i2 <= tv_count) {
                    m->v[m->vert_count++] = temp_v[i0 - 1];
                    m->v[m->vert_count++] = temp_v[i1 - 1];
                    m->v[m->vert_count++] = temp_v[i2 - 1];
                }
            }
        }
    }
    free(temp_v);
    fclose(f);
    m->loaded = (m->vert_count > 0);
}

static void spawn_dirt(void) {
    for (int i = 0; i < MAX_DIRT; i++) {
        float ang = (float)i * 0.45f;
        g_dirt[i].pos.x = -2.592f + cosf(ang) * 1.1f;
        g_dirt[i].pos.y = 0.65f + (i % 3) * 0.25f;
        g_dirt[i].pos.z = 2.907f + sinf(ang) * 1.8f;
        g_dirt[i].active = 1;
        g_dirt[i].pink = 0;
    }
}

static void draw_box(float cx, float cy, float cz, float sx, float sy, float sz, u32 color) {
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    tiny3d_SetPolygon(TINY3D_QUADS);
    /* Front */
    tiny3d_VertexPos(cx - hx, cy - hy, cz + hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx + hx, cy - hy, cz + hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx + hx, cy + hy, cz + hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx - hx, cy + hy, cz + hz); tiny3d_VertexColor(color);
    /* Back */
    tiny3d_VertexPos(cx + hx, cy - hy, cz - hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx - hx, cy - hy, cz - hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx - hx, cy + hy, cz - hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx + hx, cy + hy, cz - hz); tiny3d_VertexColor(color);
    /* Top */
    tiny3d_VertexPos(cx - hx, cy + hy, cz + hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx + hx, cy + hy, cz + hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx + hx, cy + hy, cz - hz); tiny3d_VertexColor(color);
    tiny3d_VertexPos(cx - hx, cy + hy, cz - hz); tiny3d_VertexColor(color);
    tiny3d_End();
}

static void draw_car(void) {
    if (g_car_mesh.loaded) {
        tiny3d_SetPolygon(TINY3D_TRIANGLES);
        for (int i = 0; i < g_car_mesh.vert_count; i++) {
            Vec3 p = g_car_mesh.v[i];
            tiny3d_VertexPos(p.x - 2.592f, p.y + 0.238f, p.z + 2.907f);
            tiny3d_VertexColor(0xCC3333FF);
        }
        tiny3d_End();
    } else {
        draw_box(-2.592f, 0.7f, 2.907f, 2.0f, 1.0f, 4.2f, 0xCC3333FF);
    }
}

static void spray_water(void) {
    float fx = -sinf(g_yaw) * cosf(g_pitch);
    float fy = sinf(g_pitch);
    float fz = -cosf(g_yaw) * cosf(g_pitch);

    int remaining = 0;
    for (int i = 0; i < MAX_DIRT; i++) {
        if (!g_dirt[i].active) continue;
        float dx = g_dirt[i].pos.x - g_player_pos.x;
        float dy = g_dirt[i].pos.y - g_player_pos.y;
        float dz = g_dirt[i].pos.z - g_player_pos.z;
        float dist = sqrtf(dx*dx + dy*dy + dz*dz);
        if (dist < 6.0f && dist > 0.1f) {
            float dot = (dx*fx + dy*fy + dz*fz) / dist;
            if (dot > 0.92f) {
                if (g_pink_mode) {
                    g_dirt[i].pink = 1;
                } else {
                    g_dirt[i].active = 0;
                    continue;
                }
            }
        }
        remaining++;
    }

    if (remaining == 0) {
        g_money += 100;
        save_progress();
        spawn_dirt();
    }
}

int main(int argc, const char *argv[]) {
    tiny3d_Init(1024 * 1024);
    ioPadInit(7);
    sysUtilRegisterCallback(0, sysutil_callback, NULL);

    load_progress();
    load_obj_mesh("/dev_hdd0/game/PITS00001/USRDIR/assets_ps3/models/ergoninane-fast-71.obj", &g_car_mesh);
    spawn_dirt();

    padInfo padinfo;
    padData paddata;
    int prev_cross = 0, prev_tri = 0, prev_circle = 0;

    while (g_running) {
        sysUtilCheckCallback();
        ioPadGetInfo(&padinfo);

        if (padinfo.status[0]) {
            ioPadGetData(0, &paddata);

            /* DualShock 3 Left Stick: Move */
            float lx = ((float)paddata.ANA_L_H - 128.0f) / 128.0f;
            float ly = ((float)paddata.ANA_L_V - 128.0f) / 128.0f;
            if (fabsf(lx) < 0.15f) lx = 0.0f;
            if (fabsf(ly) < 0.15f) ly = 0.0f;

            float speed = 0.08f;
            g_player_pos.x += (cosf(g_yaw) * lx + sinf(g_yaw) * ly) * speed;
            g_player_pos.z += (-sinf(g_yaw) * lx + cosf(g_yaw) * ly) * speed;

            /* DualShock 3 Right Stick: Camera Look */
            float rx = ((float)paddata.ANA_R_H - 128.0f) / 128.0f;
            float ry = ((float)paddata.ANA_R_V - 128.0f) / 128.0f;
            if (fabsf(rx) > 0.15f) g_yaw -= rx * 0.045f;
            if (fabsf(ry) > 0.15f) g_pitch -= ry * 0.045f;
            if (g_pitch > 1.2f) g_pitch = 1.2f;
            if (g_pitch < -1.2f) g_pitch = -1.2f;

            /* Cross (X): Pick up / Drop Water Gun */
            if (paddata.BTN_CROSS && !prev_cross) {
                g_has_water_gun = !g_has_water_gun;
            }
            prev_cross = paddata.BTN_CROSS;

            /* Triangle: Toggle Pink Paint */
            if (paddata.BTN_TRIANGLE && !prev_tri) {
                g_pink_mode = !g_pink_mode;
            }
            prev_tri = paddata.BTN_TRIANGLE;

            /* Circle (O): Jump */
            if (paddata.BTN_CIRCLE && !prev_circle && g_player_pos.y <= 1.71f) {
                g_vel_y = 0.14f;
            }
            prev_circle = paddata.BTN_CIRCLE;

            /* R2 or Square: Spray Water */
            if (g_has_water_gun && (paddata.BTN_R2 || paddata.BTN_SQUARE)) {
                spray_water();
            }

            if (paddata.BTN_START) {
                save_progress();
                g_running = 0;
            }
        }

        /* Simple gravity */
        g_player_pos.y += g_vel_y;
        g_vel_y -= 0.008f;
        if (g_player_pos.y < 1.7f) {
            g_player_pos.y = 1.7f;
            g_vel_y = 0.0f;
        }

        /* Render 3D Scene */
        tiny3d_Clear(0xff202835, TINY3D_CLEAR_ALL);
        tiny3d_Project3D();

        MATRIX proj = MatrixPerspective(60.0f, 16.0f / 9.0f, 0.1f, 100.0f);
        MATRIX view = MatrixLookAt(
            g_player_pos.x, g_player_pos.y, g_player_pos.z,
            g_player_pos.x - sinf(g_yaw) * cosf(g_pitch),
            g_player_pos.y + sinf(g_pitch),
            g_player_pos.z - cosf(g_yaw) * cosf(g_pitch),
            0.0f, 1.0f, 0.0f
        );
        tiny3d_SetProjectionMatrix(&proj);
        tiny3d_SetMatrixModelView(&view);

        /* Garage Floor & Workbench */
        draw_box(0.0f, -0.1f, 0.0f, 20.0f, 0.2f, 20.0f, 0x555555FF);
        draw_box(3.5f, 0.5f, -2.0f, 2.0f, 1.0f, 1.0f, 0x8B5A2BFF);

        /* Car */
        draw_car();

        /* Dirt Spots */
        for (int i = 0; i < MAX_DIRT; i++) {
            if (!g_dirt[i].active) continue;
            u32 col = g_dirt[i].pink ? 0xFF69B4FF : 0x332211FF;
            draw_box(g_dirt[i].pos.x, g_dirt[i].pos.y, g_dirt[i].pos.z, 0.28f, 0.28f, 0.28f, col);
        }

        tiny3d_Flip();
    }

    save_progress();
    ioPadEnd();
    return 0;
}
