#include <pspkernel.h>
#include <pspdebug.h>
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspgum.h>
#include <pspctrl.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

PSP_MODULE_INFO("War of the Knights", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);

#define W 480
#define H 272
#define MAX_ENEMIES 5
#define PI 3.14159265f

typedef struct {
    float x, y;
    int hp, alive, attackTimer, hitFlash;
} Enemy;

typedef struct {
    float x, y;
    int hp, kills, attackTimer, invuln, facing;
} Player;

static unsigned int __attribute__((aligned(16))) list[262144];
static Player player;
static Enemy enemies[MAX_ENEMIES];
static int flagOwner = 0; /* 0 neutral, 1 player */
static int capture = 0;
static int gameOver = 0;
static int frame = 0;

typedef struct { unsigned short color; short x, y, z; } Vertex;

static void drawRect(int x, int y, int w, int h, unsigned int color) {
    Vertex *v = (Vertex *)sceGuGetMemory(2 * sizeof(Vertex));
    v[0].color = (unsigned short)color; v[0].x = x; v[0].y = y; v[0].z = 0;
    v[1].color = (unsigned short)color; v[1].x = x+w; v[1].y = y+h; v[1].z = 0;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_5650 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   2, 0, v);
}
static void drawLine(int x1,int y1,int x2,int y2,unsigned int color) {
    Vertex *v = (Vertex *)sceGuGetMemory(2 * sizeof(Vertex));
    v[0].color=(unsigned short)color; v[0].x=x1; v[0].y=y1; v[0].z=0;
    v[1].color=(unsigned short)color; v[1].x=x2; v[1].y=y2; v[1].z=0;
    sceGuDrawArray(GU_LINES, GU_COLOR_5650 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   2, 0, v);
}
static void drawCircle(int cx,int cy,int r,unsigned int color) {
    int i;
    for(i=0;i<12;i++){
        float a=i*(2.0f*PI/12.0f), b=(i+1)*(2.0f*PI/12.0f);
        drawLine(cx+(int)(cosf(a)*r),cy+(int)(sinf(a)*r),
                 cx+(int)(cosf(b)*r),cy+(int)(sinf(b)*r),color);
    }
}
static void text(int x,int y,const char *s,unsigned int color) {
    pspDebugScreenSetXY(x/8,y/8);
    pspDebugScreenSetTextColor(color);
    pspDebugScreenPuts(s);
}
static int clampi(int v,int lo,int hi){ return v<lo?lo:(v>hi?hi:v); }

static void initGame(void) {
    int i;
    player.x=240; player.y=190; player.hp=100; player.kills=0;
    player.attackTimer=0; player.invuln=0; player.facing=1;
    for(i=0;i<MAX_ENEMIES;i++){
        enemies[i].x=90+(i%3)*145;
        enemies[i].y=75+(i/3)*40;
        enemies[i].hp=2; enemies[i].alive=1;
        enemies[i].attackTimer=0; enemies[i].hitFlash=0;
    }
    flagOwner=0; capture=0; gameOver=0; frame=0;
}

static void updateGame(void) {
    SceCtrlData pad;
    int i;
    sceCtrlPeekBufferPositive(&pad,1);
    if(gameOver){
        if(pad.Buttons & PSP_CTRL_START) initGame();
        return;
    }
    if(player.invuln>0) player.invuln--;
    if(player.attackTimer>0) player.attackTimer--;

    float speed=(pad.Buttons & PSP_CTRL_RTRIGGER)?2.7f:1.8f;
    if(pad.Buttons & PSP_CTRL_LEFT){ player.x-=speed; player.facing=-1; }
    if(pad.Buttons & PSP_CTRL_RIGHT){ player.x+=speed; player.facing=1; }
    if(pad.Buttons & PSP_CTRL_UP) player.y-=speed;
    if(pad.Buttons & PSP_CTRL_DOWN) player.y+=speed;
    player.x=fmaxf(24,fminf(456,player.x));
    player.y=fmaxf(82,fminf(248,player.y));

    if((pad.Buttons & PSP_CTRL_CROSS) && player.attackTimer==0){
        player.attackTimer=24;
        for(i=0;i<MAX_ENEMIES;i++){
            if(enemies[i].alive){
                float dx=enemies[i].x-player.x, dy=enemies[i].y-player.y;
                if(fabsf(dx)<48 && fabsf(dy)<30 && dx*player.facing>-12){
                    enemies[i].hp--;
                    enemies[i].hitFlash=10;
                    if(enemies[i].hp<=0){ enemies[i].alive=0; player.kills++; }
                }
            }
        }
    }

    for(i=0;i<MAX_ENEMIES;i++){
        Enemy *e=&enemies[i];
        if(!e->alive) continue;
        if(e->hitFlash>0) e->hitFlash--;
        float dx=player.x-e->x, dy=player.y-e->y;
        float dist=sqrtf(dx*dx+dy*dy);
        if(dist>23){
            if(dist>0.1f){ e->x+=(dx/dist)*0.65f; e->y+=(dy/dist)*0.65f; }
        } else if(e->attackTimer==0 && player.invuln==0){
            player.hp-=8; player.invuln=35; e->attackTimer=55;
            if(player.hp<=0){ player.hp=0; gameOver=1; }
        }
        if(e->attackTimer>0) e->attackTimer--;
    }

    /* Stand near the central flag to capture it. */
    if(fabsf(player.x-240)<25 && fabsf(player.y-125)<30){
        if(capture<100) capture++;
        if(capture>=100) flagOwner=1;
    } else if(capture>0 && flagOwner==0) capture--;
    frame++;
}

static void renderGame(void) {
    int i;
    sceGuStart(GU_DIRECT,list);
    sceGuClearColor(0xFF263B2B);
    sceGuClear(GU_COLOR_BUFFER_BIT|GU_DEPTH_BUFFER_BIT);

    /* grass field and stone castle */
    drawRect(0,0,W,H,0xFF263B2B);
    drawRect(0,0,W,66,0xFF555D68);
    drawRect(42,20,396,47,0xFF777D83);
    drawRect(58,8,56,60,0xFF92989D);
    drawRect(366,8,56,60,0xFF92989D);
    drawRect(204,32,72,35,0xFF343A43);
    drawRect(192,15,96,18,0xFF858B91);
    /* battlements */
    for(i=0;i<9;i++) drawRect(48+i*48,0,20,15,0xFF92989D);
    /* flag pole and banner */
    drawLine(240,67,240,122,0xFFE0D7B5);
    drawRect(241,70,flagOwner?30:24,18,flagOwner?0xFF2244DD:0xFF22AAAA);
    drawRect(0,67,W,3,0xFFB4A58A);

    /* capture zone */
    drawCircle(240,126,28,0xFFE4D46A);
    drawCircle(240,126,27,0xFFE4D46A);

    /* player */
    if(player.invuln==0 || (frame/4)%2==0){
        drawCircle((int)player.x,(int)player.y,9,0xFFFFFFFF);
        drawRect((int)player.x-5,(int)player.y-5,10,13,0xFF3388DD);
        drawLine((int)player.x,(int)player.y,(int)player.x+player.facing*18,(int)player.y-3,0xFFE8E8E8);
        if(player.attackTimer>12)
            drawLine((int)player.x+player.facing*9,(int)player.y-10,
                     (int)player.x+player.facing*34,(int)player.y-20,0xFFFFFFAA);
    }

    /* enemies */
    for(i=0;i<MAX_ENEMIES;i++){
        Enemy *e=&enemies[i];
        if(!e->alive) continue;
        drawCircle((int)e->x,(int)e->y,9,e->hitFlash?0xFFFFFFFF:0xFF2222AA);
        drawRect((int)e->x-5,(int)e->y-5,10,13,e->hitFlash?0xFFFFFFFF:0xFF2222AA);
        drawLine((int)e->x,(int)e->y,(int)e->x-13,(int)e->y+8,0xFFCCCCCC);
        /* two-hit health indicator */
        drawRect((int)e->x-9,(int)e->y-17,18,3,0xFF333333);
        drawRect((int)e->x-9,(int)e->y-17,e->hp*9,3,0xFF33CC55);
    }

    sceGuFinish();
    sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();

    pspDebugScreenSetXY(0,0);
    pspDebugScreenSetTextColor(0xFFFFFFFF);
    pspDebugScreenPrintf(" WAR OF THE KNIGHTS  |  HP: %d  |  KILLS: %d   \n",player.hp,player.kills);
    pspDebugScreenPrintf(" MOVE: D-PAD   ATTACK: X   RUN: R   CAPTURE: stand by flag\n");
    pspDebugScreenPrintf(" FLAG: %s  CAPTURE: %d%%\n",flagOwner?"BLUE":"NEUTRAL",capture);
    if(gameOver){
        pspDebugScreenSetXY(13,15);
        pspDebugScreenSetTextColor(0xFFFFFFFF);
        pspDebugScreenPrintf("YOU WERE DEFEATED!\nPress START to try again");
    }
}

int main(void) {
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_DIGITAL);
    pspDebugScreenInit();

    sceGuInit();
    sceGuStart(GU_DIRECT,list);
    sceGuDrawBuffer(GU_PSM_5650,(void*)0,512);
    sceGuDispBuffer(W,H,(void*)0x88000,512);
    sceGuDepthBuffer((void*)0x110000,512);
    sceGuOffset(2048-W/2,2048-H/2);
    sceGuViewport(2048,2048,W,H);
    sceGuDepthRange(0xC350,0x2710);
    sceGuScissor(0,0,W,H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuFrontFace(GU_CW);
    sceGuShadeModel(GU_FLAT);
    sceGuFinish();
    sceGuSync(0,0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);

    initGame();
    while(1){
        updateGame();
        renderGame();
    }
    sceGuTerm();
    sceKernelExitGame();
    return 0;
}
