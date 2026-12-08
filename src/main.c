#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspdebug.h>
#include <math.h>
#include <string.h>

PSP_MODULE_INFO("Crazy Taxi PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define BUF_WIDTH 512
#define SCR_WIDTH 480
#define SCR_HEIGHT 272
#define LIST_SIZE (256 * 1024)

static unsigned int __attribute__((aligned(16))) display_list[LIST_SIZE];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

static Vertex road[] = {
    {0xff303030, -18.0f, -0.15f, -100.0f},
    {0xff303030,  18.0f, -0.15f, -100.0f},
    {0xff303030,  18.0f, -0.15f,   20.0f},
    {0xff303030, -18.0f, -0.15f, -100.0f},
    {0xff303030,  18.0f, -0.15f,   20.0f},
    {0xff303030, -18.0f, -0.15f,   20.0f}
};

/* Placeholder taxi body: six faces, two triangles per face. */
static Vertex taxi[] = {
    /* top */
    {0xff20b8e8,-1.0f,0.65f,-2.0f},{0xff20b8e8,1.0f,0.65f,-2.0f},{0xff20b8e8,1.0f,0.65f,2.0f},
    {0xff20b8e8,-1.0f,0.65f,-2.0f},{0xff20b8e8,1.0f,0.65f,2.0f},{0xff20b8e8,-1.0f,0.65f,2.0f},
    /* left */
    {0xff0878b8,-1.0f,-0.2f,-2.0f},{0xff0878b8,-1.0f,0.65f,2.0f},{0xff0878b8,-1.0f,0.65f,-2.0f},
    {0xff0878b8,-1.0f,-0.2f,-2.0f},{0xff0878b8,-1.0f,-0.2f,2.0f},{0xff0878b8,-1.0f,0.65f,2.0f},
    /* right */
    {0xff0878b8,1.0f,-0.2f,-2.0f},{0xff0878b8,1.0f,0.65f,-2.0f},{0xff0878b8,1.0f,0.65f,2.0f},
    {0xff0878b8,1.0f,-0.2f,-2.0f},{0xff0878b8,1.0f,0.65f,2.0f},{0xff0878b8,1.0f,-0.2f,2.0f},
    /* front */
    {0xff0878b8,-1.0f,-0.2f,2.0f},{0xff0878b8,1.0f,0.65f,2.0f},{0xff0878b8,-1.0f,0.65f,2.0f},
    {0xff0878b8,-1.0f,-0.2f,2.0f},{0xff0878b8,1.0f,-0.2f,2.0f},{0xff0878b8,1.0f,0.65f,2.0f},
    /* rear */
    {0xff0878b8,-1.0f,-0.2f,-2.0f},{0xff0878b8,-1.0f,0.65f,-2.0f},{0xff0878b8,1.0f,0.65f,-2.0f},
    {0xff0878b8,-1.0f,-0.2f,-2.0f},{0xff0878b8,1.0f,0.65f,-2.0f},{0xff0878b8,1.0f,-0.2f,-2.0f},
    /* bottom */
    {0xff075080,-1.0f,-0.2f,-2.0f},{0xff075080,1.0f,-0.2f,2.0f},{0xff075080,1.0f,-0.2f,-2.0f},
    {0xff075080,-1.0f,-0.2f,-2.0f},{0xff075080,-1.0f,-0.2f,2.0f},{0xff075080,1.0f,-0.2f,2.0f}
};

static float carX = 0.0f;
static float carZ = 0.0f;
static float heading = 0.0f;
static float speed = 0.0f;

static void setupGu(void) {
    sceGuInit();
    sceGuStart(GU_DIRECT, display_list);
    sceGuDrawBuffer(GU_PSM_8888, (void*)0, BUF_WIDTH);
    sceGuDispBuffer(SCR_WIDTH, SCR_HEIGHT, (void*)0x88000, BUF_WIDTH);
    sceGuDepthBuffer((void*)0x110000, BUF_WIDTH);
    sceGuOffset(2048 - (SCR_WIDTH / 2), 2048 - (SCR_HEIGHT / 2));
    sceGuViewport(2048, 2048, SCR_WIDTH, SCR_HEIGHT);
    sceGuDepthRange(65535, 0);
    sceGuScissor(0, 0, SCR_WIDTH, SCR_HEIGHT);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuEnable(GU_DEPTH_TEST);
    sceGuDepthFunc(GU_GEQUAL);
    sceGuFrontFace(GU_CW);
    sceGuShadeModel(GU_SMOOTH);
    sceGuEnable(GU_CULL_FACE);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void drawScene(void) {
    ScePspFVector3 eye = {0.0f, 5.5f, 11.0f};
    ScePspFVector3 center = {0.0f, 0.0f, -3.0f};
    ScePspFVector3 up = {0.0f, 1.0f, 0.0f};
    ScePspCtrlData pad;

    sceCtrlPeekBufferPositive(&pad, 1);
    if (pad.Buttons & PSP_CTRL_LEFT) heading += 0.035f;
    if (pad.Buttons & PSP_CTRL_RIGHT) heading -= 0.035f;
    if (pad.Buttons & PSP_CTRL_UP) speed += 0.012f;
    if (pad.Buttons & PSP_CTRL_DOWN) speed -= 0.018f;
    if (speed > 0.45f) speed = 0.45f;
    if (speed < -0.20f) speed = -0.20f;
    speed *= 0.992f;

    carX += sinf(heading) * speed;
    carZ -= cosf(heading) * speed;
    if (carX > 12.0f) carX = 12.0f;
    if (carX < -12.0f) carX = -12.0f;

    eye.x = carX - sinf(heading) * 9.0f;
    eye.z = carZ + cosf(heading) * 9.0f;
    center.x = carX;
    center.z = carZ - 3.0f;

    sceGuStart(GU_DIRECT, display_list);
    sceGuClearColor(0xff9b7048);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(55.0f, 16.0f / 9.0f, 0.5f, 250.0f);

    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumLookAt(&eye, &center, &up);

    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();
    sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
                    6, 0, road);

    {
        ScePspFVector3 pos = {carX, 0.35f, carZ};
        ScePspFVector3 rot = {0.0f, heading, 0.0f};
        sceGumPushMatrix();
        sceGumTranslate(&pos);
        sceGumRotateXYZ(&rot);
        sceGumDrawArray(GU_TRIANGLES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D,
                        sizeof(taxi) / sizeof(taxi[0]), 0, taxi);
        sceGumPopMatrix();
    }

    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

int main(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    setupGu();

    while (1) {
        ScePspCtrlData pad;
        sceCtrlPeekBufferPositive(&pad, 1);
        if (pad.Buttons & PSP_CTRL_START) break;
        drawScene();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
