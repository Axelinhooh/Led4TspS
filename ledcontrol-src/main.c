#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <sys/select.h>

#define SCREEN_W 1280
#define SCREEN_H 720
#define LED_PATH "/sys/class/led_anim"
#define CONFIG_FILE "/mnt/SDCARD/System/etc/led_config.sh"
#define SAVE_FILE "/mnt/SDCARD/System/etc/led_state.txt"
#define INPUT_DEV "/dev/input/event4"

#define BTN_A_CODE   0x0131
#define BTN_B_CODE   0x0130
#define BTN_L1_CODE  0x0136
#define BTN_R1_CODE  0x0137
#define ABS_HAT0Y    0x11
#define ABS_Y        0x01

typedef struct { int up,down,ok,back; } Input;
static int input_fd=-1, axis_cd=0;

void input_init() { input_fd=open(INPUT_DEV,O_RDONLY|O_NONBLOCK); }

Input input_poll() {
    Input inp={0,0,0,0};
    if(input_fd<0) return inp;
    struct input_event ev;
    fd_set fds; struct timeval tv={0,0};
    FD_ZERO(&fds); FD_SET(input_fd,&fds);
    while(select(input_fd+1,&fds,NULL,NULL,&tv)>0){
        if(read(input_fd,&ev,sizeof(ev))<(int)sizeof(ev)) break;
        FD_ZERO(&fds); FD_SET(input_fd,&fds); tv.tv_sec=0; tv.tv_usec=0;
        if(ev.type==EV_KEY&&ev.value==1){
            if(ev.code==BTN_A_CODE)  inp.ok=1;
            if(ev.code==BTN_B_CODE)  inp.back=1;
        }
        if(ev.type==EV_ABS){
            if(axis_cd>0){axis_cd--;continue;}
            if(ev.code==ABS_HAT0Y){
                if(ev.value==-1){inp.up=1;axis_cd=1;}
                if(ev.value== 1){inp.down=1;axis_cd=1;}
            }
            if(ev.code==ABS_Y){
                if(ev.value<-20000){inp.up=1;axis_cd=3;}
                if(ev.value> 20000){inp.down=1;axis_cd=3;}
            }
        }
    }
    return inp;
}

// ── Colores ───────────────────────────────────────────────

typedef struct { const char *name_es,*name_en,*hex; Uint8 r,g,b; int rainbow; } Color;
Color colors[]={
    {"Rojo",       "Red",       "FF0000", 255,  0,  0, 0},
    {"Verde",      "Green",     "00FF00",   0,255,  0, 0},
    {"Azul",       "Blue",      "0000FF",   0,  0,255, 0},
    {"Blanco",     "White",     "FFFFFF", 255,255,255, 0},
    {"Cian",       "Cyan",      "00FFFF",   0,255,255, 0},
    {"Magenta",    "Magenta",   "FF00FF", 255,  0,255, 0},
    {"Amarillo",   "Yellow",    "FFFF00", 255,255,  0, 0},
    {"Naranja",    "Orange",    "FF8000", 255,128,  0, 0},
    {"Morado",     "Purple",    "8000FF", 128,  0,255, 0},
    {"Rosa",       "Pink",      "FF0080", 255,  0,128, 0},
    {"Dorado",     "Gold",      "FFD700", 255,215,  0, 0},
    {"Turquesa",   "Turquoise", "00FF80",   0,255,128, 0},
    {"Verde Lima", "Lime",      "80FF00", 128,255,  0, 0},
    {"Apagado",    "Off",       "000000",  20, 20, 20, 0},
};
#define NC (int)(sizeof(colors)/sizeof(colors[0]))

static int lang=1; // Ingles por defecto
const char *cname(int i){return lang?colors[i].name_en:colors[i].name_es;}

const char *targets_es[]={"Joystick IZQ","Joystick DER","Logo Central","TODOS"};
const char *targets_en[]={"Left Joystick","Right Joystick","Center Logo","ALL"};
const char *tname(int i){return lang?targets_en[i]:targets_es[i];}

int sel_color[3]={2,2,2}; // Azul por defecto

// ── LED ───────────────────────────────────────────────────

const char *rainbow_hex[23]={
    "FF0000","FF4000","FF8000","FFBF00","FFFF00","80FF00",
    "00FF00","00FF80","00FFFF","0080FF","0000FF","4000FF",
    "8000FF","BF00FF","FF00FF","FF0080","FF0000","FF8000",
    "00FF00","0000FF","FF00FF","FFFF00","FF4000"
};

void wled(const char *f,const char *v){
    char p[256]; snprintf(p,sizeof(p),"%s/%s",LED_PATH,f);
    FILE *fp=fopen(p,"w"); if(fp){fputs(v,fp);fclose(fp);}
}

// Convierte RRGGBB a GGRRBB para el logo (GRB)
void to_grb(const char *hex,char *out){
    char rr[3]={hex[0],hex[1],0};
    char gg[3]={hex[2],hex[3],0};
    char bb[3]={hex[4],hex[5],0};
    snprintf(out,8,"%s%s%s",gg,rr,bb);
}

void apply_target(int target,int cidx){
    int is_rb=colors[cidx].rainbow;
    char cs[512]="";
    if(is_rb){
        for(int i=0;i<23;i++){strcat(cs,rainbow_hex[i]);strcat(cs," ");}
    } else {
        for(int i=0;i<23;i++){strcat(cs,colors[cidx].hex);strcat(cs," ");}
    }
    char grb[8];
    to_grb(is_rb?rainbow_hex[0]:colors[cidx].hex,grb);
    char mcs[32]; snprintf(mcs,sizeof(mcs),"%s ",grb);
    const char *eff=is_rb?"3":"4";

    // Escribir color primero, luego efecto, luego activar
    wled("effect_enable","0");
    if(target==0||target==3){wled("effect_rgb_hex_l",cs);wled("effect_cycles_l","-1");wled("effect_l",eff);}
    if(target==1||target==3){wled("effect_rgb_hex_r",cs);wled("effect_cycles_r","-1");wled("effect_r",eff);}
    if(target==2||target==3){wled("effect_rgb_hex_m",mcs);wled("effect_cycles_m","-1");wled("effect_m",eff);}
    wled("effect_enable","1");
    // Segunda aplicacion para asegurar que el driver lo recoge
    if(target==0||target==3){wled("effect_rgb_hex_l",cs);wled("effect_l",eff);}
    if(target==1||target==3){wled("effect_rgb_hex_r",cs);wled("effect_r",eff);}
    if(target==2||target==3){wled("effect_rgb_hex_m",mcs);wled("effect_m",eff);}
    wled("effect_enable","1");
}

void apply_all(){
    apply_target(0,sel_color[0]);
    apply_target(1,sel_color[1]);
    apply_target(2,sel_color[2]);
}

void save_state(){
    FILE *f=fopen(SAVE_FILE,"w"); if(!f) return;
    fprintf(f,"%d %d %d\n",sel_color[0],sel_color[1],sel_color[2]);
    fclose(f);
}

void load_state(){
    FILE *f=fopen(SAVE_FILE,"r"); if(!f) return;
    fscanf(f,"%d %d %d",&sel_color[0],&sel_color[1],&sel_color[2]);
    fclose(f);
    for(int i=0;i<3;i++) if(sel_color[i]<0||sel_color[i]>=NC) sel_color[i]=2;
    // lang always defaults to English (1), user can change in app
}

void write_config(){
    FILE *f=fopen(CONFIG_FILE,"w"); if(!f) return;
    fprintf(f,"#!/bin/sh\nwhile true; do\n");

    for(int t=0;t<2;t++){
        int ci=sel_color[t];
        int is_rb=colors[ci].rainbow;
        const char *eff=is_rb?"3":"4";
        const char *side=(t==0)?"l":"r";
        if(is_rb){
            char cs[512]="";
            for(int i=0;i<23;i++){strcat(cs,rainbow_hex[i]);strcat(cs," ");}
            fprintf(f,"  echo \"%s\" > %s/effect_rgb_hex_%s\n",cs,LED_PATH,side);
        } else {
            char cs[512]="";
            for(int i=0;i<23;i++){strcat(cs,colors[ci].hex);strcat(cs," ");}
            fprintf(f,"  echo \"%s\" > %s/effect_rgb_hex_%s\n",cs,LED_PATH,side);
        }
        fprintf(f,"  echo %s > %s/effect_%s\n",eff,LED_PATH,side);
        fprintf(f,"  echo -1 > %s/effect_cycles_%s\n",LED_PATH,side);
    }
    // Logo con GRB
    {
        int ci=sel_color[2];
        int is_rb=colors[ci].rainbow;
        char grb[8]; to_grb(is_rb?rainbow_hex[0]:colors[ci].hex,grb);
        const char *eff=is_rb?"3":"4";
        fprintf(f,"  echo \"%s \" > %s/effect_rgb_hex_m\n",grb,LED_PATH);
        fprintf(f,"  echo %s > %s/effect_m\n",eff,LED_PATH);
        fprintf(f,"  echo -1 > %s/effect_cycles_m\n",LED_PATH);
    }
    fprintf(f,"  echo 1 > %s/effect_enable\n",LED_PATH);
    fprintf(f,"  sleep 0.05\ndone\n");
    fclose(f);
    system("chmod +x " CONFIG_FILE);
}

void save_and_exit(){
    write_config();
    save_state();
    system("pkill -f led_config.sh 2>/dev/null");
    SDL_Delay(400);
    apply_all();
    SDL_Delay(100);
    apply_all();
    system(CONFIG_FILE " &");
}

// ── Render ────────────────────────────────────────────────

void drect(SDL_Renderer *r,int x,int y,int w,int h,Uint8 rv,Uint8 gv,Uint8 bv){
    SDL_SetRenderDrawColor(r,rv,gv,bv,255);
    SDL_Rect rc={x,y,w,h}; SDL_RenderFillRect(r,&rc);
}

void dtxt(SDL_Renderer *r,TTF_Font *f,const char *t,int x,int y,Uint8 rv,Uint8 gv,Uint8 bv,int center){
    if(!f||!t||!t[0]) return;
    SDL_Color c={rv,gv,bv,255};
    SDL_Surface *s=TTF_RenderUTF8_Blended(f,t,c); if(!s) return;
    SDL_Texture *tx=SDL_CreateTextureFromSurface(r,s);
    int tw=s->w,th=s->h; SDL_FreeSurface(s);
    SDL_Rect d={center?x-tw/2:x,y,tw,th};
    SDL_RenderCopy(r,tx,NULL,&d); SDL_DestroyTexture(tx);
}

typedef enum {SCR_MAIN,SCR_COLOR} Screen;

void render_main(SDL_Renderer *r,TTF_Font *lg,TTF_Font *md,TTF_Font *sm,int sel){
    drect(r,0,0,SCREEN_W,SCREEN_H,15,15,25);
    drect(r,0,0,SCREEN_W,80,25,30,65);
    drect(r,0,78,SCREEN_W,2,55,55,110);
    dtxt(r,lg,"Led4TspS",SCREEN_W/2,15,100,150,255,1);
    dtxt(r,sm,lang?"[EN]":"[ES]",SCREEN_W-80,22,100,150,255,0);

    int ih=90,sy=90,total=6;
    for(int i=0;i<total;i++){
        int y=sy+i*ih,s2=(i==sel);
        if(s2) drect(r,8,y,SCREEN_W-16,ih-6,45,75,165);
        if(i<4){
            int ci=sel_color[i==3?0:i];
            if(colors[ci].rainbow){
                // Mostrar gradiente pequeño para arcoiris
                int sw=62/7;
                const char *rc[7]={"FF0000","FF8000","FFFF00","00FF00","0000FF","8000FF","FF00FF"};
                Uint8 rc_r[]={255,255,255,0,0,128,255};
                Uint8 rc_g[]={0,128,255,255,0,0,0};
                Uint8 rc_b[]={0,0,0,0,255,255,255};
                for(int j=0;j<7;j++)
                    drect(r,55+j*sw,y+10,sw,62,rc_r[j],rc_g[j],rc_b[j]);
            } else {
                drect(r,55,y+10,62,62,colors[ci].r,colors[ci].g,colors[ci].b);
            }
            drect(r,55,y+10,62,2,160,160,160);
            drect(r,55,y+70,62,2,160,160,160);
            drect(r,55,y+10,2,62,160,160,160);
            drect(r,115,y+10,2,62,160,160,160);
            dtxt(r,md,tname(i),135,y+22,s2?255:210,s2?255:210,s2?255:210,0);
            dtxt(r,sm,cname(ci),900,y+28,100,150,255,0);
        } else if(i==4){
            dtxt(r,md,lang?"Language":"Idioma",135,y+22,s2?255:210,s2?255:210,s2?255:210,0);
            dtxt(r,sm,lang?"English":"Espanol",900,y+28,100,150,255,0);
        } else {
            dtxt(r,md,lang?"Save & Exit":"Guardar y Salir",135,y+22,s2?100:180,s2?200:180,s2?100:180,0);
        }
    }

    drect(r,0,SCREEN_H-50,SCREEN_W,50,25,30,65);
    drect(r,0,SCREEN_H-50,SCREEN_W,2,55,55,110);
    dtxt(r,sm,"by Axelinho-Oh",15,SCREEN_H-34,60,60,90,0);
    dtxt(r,sm,lang?"A:Select  B:Save & Exit":"A:Seleccionar  B:Guardar y Salir",SCREEN_W/2,SCREEN_H-34,100,100,100,1);
}

void render_color(SDL_Renderer *r,TTF_Font *lg,TTF_Font *md,TTF_Font *sm,
                  int target,int sel){
    drect(r,0,0,SCREEN_W,SCREEN_H,15,15,25);
    drect(r,0,0,SCREEN_W,80,25,30,65);
    drect(r,0,78,SCREEN_W,2,55,55,110);
    char title[64]; snprintf(title,sizeof(title),"%s: %s",lang?"Configure":"Configurar",tname(target));
    dtxt(r,lg,title,SCREEN_W/2,15,100,150,255,1);

    int ih=66,sy=88,visible=9;
    int scroll=sel-4; if(scroll<0)scroll=0; if(scroll>NC-visible)scroll=NC-visible; if(scroll<0)scroll=0;

    for(int i=0;i<visible&&(i+scroll)<NC;i++){
        int idx=i+scroll,y=sy+i*ih,s2=(idx==sel);
        if(s2) drect(r,8,y,SCREEN_W-16,ih-4,45,75,165);
        if(colors[idx].rainbow){
            int sw=52/7;
            Uint8 rc_r[]={255,255,255,0,0,128,255};
            Uint8 rc_g[]={0,128,255,255,0,0,0};
            Uint8 rc_b[]={0,0,0,0,255,255,255};
            for(int j=0;j<7;j++)
                drect(r,55+j*sw,y+5,sw,52,rc_r[j],rc_g[j],rc_b[j]);
        } else {
            drect(r,55,y+5,52,52,colors[idx].r,colors[idx].g,colors[idx].b);
        }
        drect(r,55,y+5,52,2,160,160,160);drect(r,55,y+55,52,2,160,160,160);
        drect(r,55,y+5,2,52,160,160,160);drect(r,105,y+5,2,52,160,160,160);
        dtxt(r,md,cname(idx),120,y+14,s2?255:210,s2?255:210,s2?255:210,0);
    }

    drect(r,0,SCREEN_H-50,SCREEN_W,50,25,30,65);
    drect(r,0,SCREEN_H-50,SCREEN_W,2,55,55,110);
    dtxt(r,sm,"by Axelinho-Oh",15,SCREEN_H-34,60,60,90,0);
    dtxt(r,sm,lang?"A:Apply  B:Cancel":"A:Aplicar  B:Cancelar",SCREEN_W/2,SCREEN_H-34,100,100,100,1);
}

// ── Main ──────────────────────────────────────────────────

int main(int argc,char *argv[]){
    SDL_Init(SDL_INIT_VIDEO); TTF_Init(); input_init();
    load_state();
    system("pkill -f led_config.sh 2>/dev/null");
    SDL_Delay(400);

    SDL_Window *win=SDL_CreateWindow("LED Control",
        SDL_WINDOWPOS_UNDEFINED,SDL_WINDOWPOS_UNDEFINED,
        SCREEN_W,SCREEN_H,SDL_WINDOW_FULLSCREEN);
    SDL_Renderer *ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED);

    const char *fp=NULL;
    const char *fps[]={"/usr/trimui/res/regular.ttf",
                       "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",NULL};
    for(int i=0;fps[i];i++){FILE *t=fopen(fps[i],"r");if(t){fclose(t);fp=fps[i];break;}}
    TTF_Font *fLG=fp?TTF_OpenFont(fp,46):NULL;
    TTF_Font *fMD=fp?TTF_OpenFont(fp,32):NULL;
    TTF_Font *fSM=fp?TTF_OpenFont(fp,22):NULL;

    apply_all();

    Screen screen=SCR_MAIN;
    int main_sel=0,cfg_target=0,cfg_sel=0,prev_confirmed=-1;
    int running=1;

    while(running){
        SDL_Event e;
        while(SDL_PollEvent(&e)) if(e.type==SDL_QUIT) running=0;
        Input inp=input_poll();

        if(screen==SCR_MAIN){
            if(inp.up)   main_sel=(main_sel-1+6)%6;
            if(inp.down) main_sel=(main_sel+1)%6;
            if(inp.ok){
                if(main_sel<4){
                    cfg_target=main_sel;
                    int ti=(main_sel==3)?0:main_sel;
                    cfg_sel=sel_color[ti];
                    prev_confirmed=cfg_sel;
                    screen=SCR_COLOR;
                } else if(main_sel==4){
                    lang=!lang;
                } else {
                    save_and_exit(); running=0;
                }
            }
            if(inp.back){ save_and_exit(); running=0; }

        } else if(screen==SCR_COLOR){
            if(inp.up)   cfg_sel=(cfg_sel-1+NC)%NC;
            if(inp.down) cfg_sel=(cfg_sel+1)%NC;
            if(inp.ok){
                // Aplicar y confirmar
                if(cfg_target==3){
                    for(int i=0;i<3;i++) sel_color[i]=cfg_sel;
                    apply_all();
                } else {
                    sel_color[cfg_target]=cfg_sel;
                    apply_target(cfg_target,cfg_sel);
                }
                prev_confirmed=cfg_sel;
                screen=SCR_MAIN;
            }
            if(inp.back){
                // Restaurar color anterior
                if(cfg_target==3){
                    for(int i=0;i<3;i++) sel_color[i]=prev_confirmed;
                    apply_all();
                } else {
                    sel_color[cfg_target]=prev_confirmed;
                    apply_target(cfg_target,prev_confirmed);
                }
                screen=SCR_MAIN;
            }
        }

        SDL_SetRenderDrawColor(ren,0,0,0,255); SDL_RenderClear(ren);
        if(screen==SCR_MAIN) render_main(ren,fLG,fMD,fSM,main_sel);
        else render_color(ren,fLG,fMD,fSM,cfg_target,cfg_sel);
        SDL_RenderPresent(ren);
        SDL_Delay(16);
    }

    if(input_fd>=0) close(input_fd);
    if(fLG) TTF_CloseFont(fLG);
    if(fMD) TTF_CloseFont(fMD);
    if(fSM) TTF_CloseFont(fSM);
    TTF_Quit(); SDL_DestroyRenderer(ren); SDL_DestroyWindow(win); SDL_Quit();
    return 0;
}
