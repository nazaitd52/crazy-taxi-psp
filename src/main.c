#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <math.h>

PSP_MODULE_INFO("Crazy Taxi PSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define BUF_WIDTH 512
#define SCR_WIDTH 480
#define SCR_HEIGHT 272
#define LIST_SIZE (256 * 1024)
#define VERTEX_FLAGS (GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_3D)

static unsigned int __attribute__((aligned(16))) display_list[LIST_SIZE];

typedef struct {
    unsigned int color;
    float x, y, z;
} Vertex;

/* Unit cube, centered at the origin. Each face has its own flat color. */
static const Vertex cube[] = {
    /* front */
    {0xffb0b0b0,-1,-1, 1},{0xffb0b0b0, 1,-1, 1},{0xffd0d0d0, 1, 1, 1},
    {0xffb0b0b0,-1,-1, 1},{0xffd0d0d0, 1, 1, 1},{0xffd0d0d0,-1, 1, 1},
    /* back */
    {0xff777777, 1,-1,-1},{0xff777777,-1,-1,-1},{0xff999999,-1, 1,-1},
    {0xff777777, 1,-1,-1},{0xff999999,-1, 1,-1},{0xff999999, 1, 1,-1},
    /* left */
    {0xff888888,-1,-1,-1},{0xff888888,-1,-1, 1},{0xffaaaaaa,-1, 1, 1},
    {0xff888888,-1,-1,-1},{0xffaaaaaa,-1, 1, 1},{0xffaaaaaa,-1, 1,-1},
    /* right */
    {0xff666666, 1,-1, 1},{0xff666666, 1,-1,-1},{0xff888888, 1, 1,-1},
    {0xff666666, 1,-1, 1},{0xff888888, 1, 1,-1},{0xff888888, 1, 1, 1},
    /* top */
    {0xffeeeeee,-1, 1, 1},{0xffeeeeee, 1, 1, 1},{0xffeeeeee, 1, 1,-1},
    {0xffeeeeee,-1, 1, 1},{0xffeeeeee, 1, 1,-1},{0xffeeeeee,-1, 1,-1},
    /* bottom */
    {0xff444444,-1,-1,-1},{0xff444444, 1,-1,-1},{0xff444444, 1,-1, 1},
    {0xff444444,-1,-1,-1},{0xff444444, 1,-1, 1},{0xff444444,-1,-1, 1}
};

static float carX = 0.0f;
static float carZ = 0.0f;
static float heading = 0.0f;
static float speed = 0.0f;

static void drawBox(float x, float y, float z,
                    float sx, float sy, float sz, unsigned int color) {
    ScePspFVector3 pos = {x, y, z};
    ScePspFVector3 scale = {sx, sy, sz};
    Vertex tinted[sizeof(cube) / sizeof(cube[0])];
    unsigned int i;
    for (i = 0; i < sizeof(cube) / sizeof(cube[0]); ++i) {
        tinted[i] = cube[i];
        tinted[i].color = color;
    }
    sceGumPushMatrix();
    sceGumTranslate(&pos);
    sceGumScale(&scale);
    sceGumDrawArray(GU_TRIANGLES, VERTEX_FLAGS,
                    sizeof(tinted) / sizeof(tinted[0]), 0, tinted);
    sceGumPopMatrix();
}

static void drawTaxi(void) {
    /* Yellow taxi body and roof, with dark blocky wheels. */
    drawBox(0.0f, 0.25f, 0.0f, 1.05f, 0.42f, 2.0f, 0xff20b8e8);
    drawBox(0.0f, 0.78f, -0.25f, 0.78f, 0.38f, 0.95f, 0xff20b8e8);
    drawBox(0.0f, 1.18f, -0.25f, 0.28f, 0.08f, 0.30f, 0xff202020);
    drawBox(-1.02f, -0.05f,  1.15f, 0.18f, 0.34f, 0.42f, 0xff151515);
    drawBox( 1.02f, -0.05f,  1.15f, 0.18f, 0.34f, 0.42f, 0xff151515);
    drawBox(-1.02f, -0.05f, -1.15f, 0.18f, 0.34f, 0.42f, 0xff151515);
    drawBox( 1.02f, -0.05f, -1.15f, 0.18f, 0.34f, 0.42f, 0xff151515);
}

static void drawCity(void) {
    int i;
    /* Sidewalks and broad ground plane. */
    drawBox(-27.0f, -0.42f, -45.0f, 9.0f, 0.18f, 65.0f, 0xff777777);
    drawBox( 27.0f, -0.42f, -45.0f, 9.0f, 0.18f, 65.0f, 0xff777777);
    drawBox(0.0f, -0.62f, -45.0f, 80.0f, 0.12f, 75.0f, 0xff397b38);

    /* Asphalt road, lane separators and curb strips. */
    drawBox(0.0f, -0.18f, -45.0f, 18.0f, 0.10f, 65.0f, 0xff303030);
    drawBox(-18.5f, -0.10f, -45.0f, 0.45f, 0.16f, 65.0f, 0xffaaaaaa);
    drawBox( 18.5f, -0.10f, -45.0f, 0.45f, 0.16f, 65.0f, 0xffaaaaaa);
    for (i = -9; i >= -89; i -= 9) {
        drawBox(0.0f, -0.055f, (float)i, 0.16f, 0.025f, 2.2f, 0xffeeeecc);
    }

    /* Repeating low-poly buildings make a first city block. */
    for (i = 0; i < 7; ++i) {
        float z = -8.0f - (float)i * 12.0f;
        float h1 = 4.5f + (float)(i % 3) * 2.0f;
        float h2 = 5.0f + (float)((i + 1) % 3) * 2.2f;
        drawBox(-25.0f, h1, z, 5.0f, h1, 4.5f, 0xff8a7770);
        drawBox( 25.0f, h2, z - 4.0f, 5.0f, h2, 4.5f, 0xff777f99);

        /* Simple bright window bands on the street-facing sides. */
        drawBox(-19.85f, h1 + 0.4f, z, 0.08f, 0.35f, 3.2f, 0xff55b9d8);
        drawBox( 19.85f, h2 + 0.4f, z - 4.0f, 0.08f, 0.35f, 3.2f, 0xff55b9d8);
    }
}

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
    sceGuShadeModel(GU_SMOOTH);
    /* Keep both sides visible while the prototype geometry is being tuned. */
    sceGuDisable(GU_CULL_FACE);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

static void updateDriving(void) {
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

    /* Keep the prototype car inside the test street. */
    if (carX > 14.0f) carX = 14.0f;
    if (carX < -14.0f) carX = -14.0f;
}

static void drawScene(void) {
    ScePspFVector3 eye, center, up = {0.0f, 1.0f, 0.0f};
    ScePspFVector3 carPos = {carX, 0.0f, carZ};
    ScePspFVector3 carRot = {0.0f, heading, 0.0f};

    eye.x = carX - sinf(heading) * 9.0f;
    eye.y = 5.5f;
    eye.z = carZ + cosf(heading) * 9.0f;
    center.x = carX;
    center.y = 0.2f;
    center.z = carZ - 3.0f;

    sceGuStart(GU_DIRECT, display_list);
    sceGuClearColor(0xff9b7048);
    sceGuClearDepth(0);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);

    sceGumMatrixMode(GU_PROJECTION);
    sceGumLoadIdentity();
    sceGumPerspective(55.0f, 16.0f / 9.0f, 0.5f, 220.0f);

    sceGumMatrixMode(GU_VIEW);
    sceGumLoadIdentity();
    sceGumLookAt(&eye, &center, &up);

    sceGumMatrixMode(GU_MODEL);
    sceGumLoadIdentity();
    drawCity();

    sceGumPushMatrix();
    sceGumTranslate(&carPos);
    sceGumRotateXYZ(&carRot);
    drawTaxi();
    sceGumPopMatrix();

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
        updateDriving();
        drawScene();
    }

    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
