// NGUYEN TO KY - RPG theo luot cho GBA (Mode 3)
// Build (devkitARM):
//   arm-none-eabi-gcc -mthumb -mthumb-interwork -O2 -specs=gba.specs nguyen_to_ky.c -o game.elf
//   arm-none-eabi-objcopy -O binary game.elf game.gba
//   gbafix game.gba
typedef unsigned short u16;
typedef unsigned int u32;
#define REG_DISPCNT (*(volatile u16*)0x04000000)
#define REG_VCOUNT  (*(volatile u16*)0x04000006)
#define REG_KEYS    (*(volatile u16*)0x04000130)
#define VRAM        ((volatile u16*)0x06000000)
#define RGB(r,g,b)  ((r)|((g)<<5)|((b)<<10))
enum {KA=1,KB=2,KSEL=4,KSTART=8,KRIGHT=16,KLEFT=32,KUP=64,KDOWN=128,KR=256,KL=512};
#define WHITE RGB(31,31,31)
#define GREY  RGB(14,14,14)
#define BOX   RGB(3,3,8)

static u32 seed = 1;
static int rnd(int n){ seed = seed*1103515245u + 12345u; return (seed>>16) % n; }
static void vsync(void){ while(REG_VCOUNT>=160); while(REG_VCOUNT<160); }
static int key(void){
  static int prev=0, hold=0;
  for(;;){
    vsync(); seed++;
    int now = ~REG_KEYS & 0x3FF, hit = now & ~prev;
    if(now && now==prev){ if(++hold>12){ hold=6; hit = now & 0xF0; } } else hold=0;
    prev = now;
    if(hit) return hit;
  }
}
static void waitA(void){ while(!(key()&(KA|KSTART))); }

/* ---------- Do hoa ---------- */
static void rect(int x,int y,int w,int h,u16 c){
  for(int j=y;j<y+h;j++) for(int i=x;i<x+w;i++) VRAM[j*240+i]=c;
}
static const u16 AZ[26]={025755,065656,034443,065556,074647,074644,034553,055755,072227,
 011152,055655,044447,057755,065555,025552,065644,025573,065655,034216,072222,055557,
 055552,055775,055255,055222,071247};
static const u16 NUM[10]={075557,026227,061247,061216,055711,074616,034757,071222,075757,075717};
static int text(int x,int y,const char*s,u16 c){
  for(;*s;s++,x+=8){
    int ch=*s, g=0;
    if(ch>='A'&&ch<='Z') g=AZ[ch-'A'];
    else if(ch>='0'&&ch<='9') g=NUM[ch-'0'];
    else if(ch=='!') g=022202; else if(ch=='/') g=011244;
    else if(ch==':') g=002020; else if(ch=='-') g=000700;
    for(int i=0;i<15;i++) if(g&(1<<(14-i))) rect(x+(i%3)*2, y+(i/3)*2, 2,2,c);
  }
  return x;
}
static int num(int x,int y,int n,u16 c){
  char b[8]; int i=7; b[7]=0;
  do{ b[--i]='0'+n%10; n/=10; }while(n);
  return text(x,y,b+i,c);
}

/* ---------- Du lieu ---------- */
static const char*EL[5]={"THUONG","HOA","THUY","LOI","BANG"};
static const u16 ECOL[5]={WHITE,RGB(31,10,4),RGB(6,16,31),RGB(22,8,31),RGB(18,29,31)};
typedef struct { const char*name; int el,hp,max,atk,on,nl,cd; } Hero;
static Hero H[4]={
 {"LUA",1,40,40,8,1,0,0}, {"MAI",2,45,45,7,0,0,0},
 {"SAM",3,36,36,10,0,0,0}, {"TUYET",4,42,42,8,0,0,0}};
typedef struct { const char*name; int el,hp,atk; } Foe;
static const Foe FOE[4]={
 {"TINH NUOC",2,28,4}, {"NAM SET",3,45,7}, {"SOI BANG",4,60,9}, {"RONG LUA",1,220,12}};

static const char*MAP[3][10]={
{"###############","#H....#....,,,#","#.....#....,,,#","#..........,,,#","#..~~..........",
 "#..~~..........","#.........,,,,#","#....M....,,,,#","#.........,,,,#","###############"},
{"###############","#,,,,##....,,S#","#,,,,##....,,,#","#,,,,.........#","...............",
 "...............","#..##,,,,,..###","#..##,,,,,..~~#","#....,,,,,..~~#","###############"},
{"###############","#T....#,,,,,,,#","#.....#,,,,,,,#","#,,,,.........#",".......##..####",
 ".......##....B#","#,,,,..##..####","#,,,,.........#","#H..........,,#","###############"}};

static int area=0, px=2, py=2, lv=1, xp=0, cur=0, won=0;

static void person(int x,int y,u16 c,int s){
  rect(x+5*s,y+1*s,6*s,5*s,RGB(31,24,18));
  rect(x+4*s,y+6*s,8*s,6*s,c);
  rect(x+5*s,y+12*s,2*s,3*s,BOX); rect(x+9*s,y+12*s,2*s,3*s,BOX);
}
static char tile(int x,int y){
  char t=MAP[area][y][x];
  if((t=='M'&&H[1].on)||(t=='S'&&H[2].on)||(t=='T'&&H[3].on)||(t=='B'&&won)) t='.';
  return t;
}
static void drawTile(int x,int y){
  int sx=x*16, sy=y*16; char t=tile(x,y);
  u16 ground = area==2 ? RGB(17,15,11) : area==1 ? RGB(8,18,8) : RGB(14,24,9);
  rect(sx,sy,16,16,ground);
  if(t=='#'){ rect(sx+6,sy+9,4,7,RGB(14,8,3)); rect(sx+1,sy+1,14,10,RGB(2,11,4)); }
  if(t==',') for(int i=0;i<3;i++){ rect(sx+2+i*5,sy+6+(i&1)*4,2,6,RGB(3,15,3)); }
  if(t=='~'){ rect(sx,sy,16,16,RGB(5,14,27)); rect(sx+3,sy+7,8,2,RGB(18,26,31)); }
  if(t=='H'){ rect(sx+3,sy+12,10,4,GREY); rect(sx+6,sy+2,4,10,RGB(24,29,31)); }
  if(t=='M') person(sx,sy,ECOL[2],1);
  if(t=='S') person(sx,sy,ECOL[3],1);
  if(t=='T') person(sx,sy,ECOL[4],1);
  if(t=='B'){ rect(sx+1,sy+3,14,12,ECOL[1]); rect(sx+4,sy+6,2,2,WHITE); rect(sx+10,sy+6,2,2,WHITE); }
}
static void drawMap(void){
  for(int y=0;y<10;y++) for(int x=0;x<15;x++) drawTile(x,y);
  person(px*16,py*16,ECOL[H[cur].el],1);
}
static void say(const char*a,const char*b,int n){
  rect(0,92,240,28,BOX);
  text(4,94,a,WHITE);
  int x=text(4,108,b,RGB(31,28,8));
  if(n>=0) num(x+8,108,n,WHITE);
  waitA();
}
static void healAll(void){ for(int i=0;i<4;i++){ H[i].hp=H[i].max; H[i].cd=0; } }

/* ---------- Chien dau theo luot ---------- */
static void nextHero(void){
  for(int i=1;i<=4;i++){ int j=(cur+i)%4; if(H[j].on&&H[j].hp>0){ cur=j; return; } }
}
static void drawBattle(const Foe*f,int hp,int aura){
  Hero*h=&H[cur];
  rect(0,0,240,160,RGB(5,7,12));
  int x=text(4,4,f->name,WHITE); text(x+8,4,EL[f->el],ECOL[f->el]);
  rect(4,18,150,6,GREY); rect(4,18,hp*150/f->hp,6,RGB(8,28,8)); num(162,16,hp,WHITE);
  if(aura){ x=text(4,28,"DINH:",GREY); text(x+8,28,EL[aura],ECOL[aura]); }
  rect(170,44,44,40,ECOL[f->el]); rect(178,54,8,8,BOX); rect(198,54,8,8,BOX);
  person(30,40,ECOL[h->el],3);
  x=text(4,122,h->name,ECOL[h->el]); x=num(x+8,122,h->hp,WHITE);
  x=text(x,122,"/",WHITE); x=num(x,122,h->max,WHITE);
  x=text(x+16,122,"NL:",WHITE); x=num(x,122,h->nl,WHITE); text(x,122,"/4",WHITE);
  x=text(4,135,"A:DANH",WHITE); text(x+16,135,"B:KY NANG",h->cd?GREY:ECOL[h->el]);
  x=text(4,148,"R:NO",h->nl>=4?ECOL[h->el]:GREY); text(x+16,148,"L:DOI  SELECT:CHAY",WHITE);
}
// Tra ve 1 = thang, 0 = chay, -1 = thua
static int battle(int id){
  const Foe*f=&FOE[id];
  int hp=f->hp, aura=0, frozen=0;
  if(H[cur].hp<=0) nextHero();
  drawBattle(f,hp,aura); say("KE DICH XUAT HIEN!",f->name,-1);
  for(;;){
    drawBattle(f,hp,aura);
    int k=key(); Hero*h=&H[cur];
    if(k&KL){ nextHero(); continue; }
    if(k&KSEL){ if(id==3){ say("TRAN TRUM!","KHONG THE CHAY",-1); continue; } return 0; }
    int d=h->atk+rnd(4), el=0;
    if(k&KA){ h->nl++; }
    else if((k&KB)&&!h->cd){ el=h->el; d=d*3/2; h->nl+=2; h->cd=2; }
    else if((k&KR)&&h->nl>=4){ el=h->el; d*=3; h->nl=0; }
    else continue;
    if(h->nl>4) h->nl=4;
    if(el==f->el) d/=2;
    const char*re="SAT THUONG";
    if(el&&aura&&el!=aura){
      switch((1<<el)|(1<<aura)){
        case 6:  re="BOC HOI! X2";   d*=2; break;
        case 18: re="TAN CHAY! X2";  d*=2; break;
        case 20: re="DONG BANG!";    frozen=1; break;
        case 10: re="QUA TAI!";      d=d*3/2; break;
        case 12: re="DIEN CAM!";     d=d*3/2; break;
        case 24: re="SIEU DAN!";     d=d*3/2; break;
      }
      aura=0;
    } else if(el) aura=el;
    hp-=d; if(hp<0) hp=0;
    drawBattle(f,hp,aura); say(h->name,re,d);
    if(!hp){
      int gain=f->hp/3; xp+=gain;
      say("CHIEN THANG!","KINH NGHIEM",gain);
      while(xp>=lv*25){
        xp-=lv*25; lv++;
        for(int i=0;i<4;i++){ H[i].max+=6; H[i].atk+=2; }
        healAll(); say("LEN CAP!","CAP",lv);
      }
      return 1;
    }
    if(frozen){ frozen=0; say(f->name,"BI DONG BANG",-1); }
    else{
      int e=f->atk+rnd(4); h->hp-=e; if(h->hp<0) h->hp=0;
      drawBattle(f,hp,aura); say(f->name,"TAN CONG",e);
    }
    for(int i=0;i<4;i++) if(H[i].cd) H[i].cd--;
    if(!h->hp){
      nextHero();
      if(!H[cur].hp) return -1;
      say("DOI NGUOI!",H[cur].name,-1);
    }
  }
}
static void fight(int id){
  int r=battle(id);
  for(int i=0;i<4;i++){ H[i].cd=0; H[i].nl = r<0 ? 0 : H[i].nl; }
  if(r<0){ say("CA DOI GUC NGA...","VE LANG",-1); healAll(); area=0; px=2; py=2; }
  if(r>0&&id==3){ won=1; say("RONG LUA DA BAI!","BAN DA PHA DAO",-1); }
  drawMap();
}

/* ---------- Kham pha ---------- */
int main(void){
  REG_DISPCNT=0x0403;
  rect(0,0,240,160,BOX);
  text(72,50,"NGUYEN TO KY",RGB(31,28,8));
  text(84,90,"BAM START",WHITE);
  while(!(key()&KSTART));
  drawMap();
  say("TIM 3 DONG DOI","HA RONG LUA",-1);
  drawMap();
  for(;;){
    int k=key(), dx=0, dy=0;
    if(k&KL){ nextHero(); drawMap(); continue; }
    if(k&KLEFT) dx=-1; else if(k&KRIGHT) dx=1;
    else if(k&KUP) dy=-1; else if(k&KDOWN) dy=1; else continue;
    int nx=px+dx, ny=py+dy;
    if(nx<0){ area--; px=14; drawMap(); continue; }
    if(nx>14){ area++; px=0; drawMap(); continue; }
    char t=tile(nx,ny);
    if(t=='#'||t=='~') continue;
    if(t=='B'){ fight(3); continue; }
    drawTile(px,py); px=nx; py=ny; person(px*16,py*16,ECOL[H[cur].el],1);
    int who = t=='M'?1 : t=='S'?2 : t=='T'?3 : 0;
    if(who){
      H[who].on=1; H[who].hp=H[who].max;
      say("DONG DOI MOI!",H[who].name,-1); drawMap();
    }
    if(t=='H'){ healAll(); say("TUONG THAN","DA HOI MAU",-1); drawMap(); }
    if(t==',' && !rnd(7)) fight(area);
  }
}
