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
 011152,055655,044447,057755,057775,025552,065644,025573,065655,034216,072222,055557,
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
{"###############","#H....#....,,,#","#.....#....,,,#","#..........,,,#","...~~..........",
 "...~~..........","#.........,,,,#","#....M....,,,,#","#.........,,,,#","###############"},
{"###############","#,,,,##....,,S#","#,,,,##....,,,#","#,,,,.........#","...............",
 "...............","#..##,,,,,..###","#..##,,,,,..~~#","#....,,,,,..~~#","###############"},
{"###############","#T....#,,,,,,,#","#.....#,,,,,,,#","#,,,,.........#",".......##..####",
 ".......##....B#","#,,,,..##..####","#,,,,.........#","#H..........,,#","###############"}};

static int area=0, px=2, py=2, lv=1, xp=0, cur=0, won=0;
static int cx=0, cy=0, gold=0, pot=0, q1=0, q2=0, got=0;

/* ---------- Sprite (nua trai, tu lat guong) ---------- */
static const char*HEAD[4][9]={
{"...k..k.","..khk.kh","..khhkhh",".khhhhhh",".khhhhhh",".khhkhkh",".khkssss","..kkskas","...kssss"},
{"........","....kkkk","..kkhhhh",".khhhhhh",".khhhhhk","khhhkkss","khhkskas","khhkssss","khhkksss"},
{"a.......","ka...kkk",".kakkhhh","..khhhhh",".khhhhhh",".kaaaaaa",".khkskas","..kkssss","...kksss"},
{".......k",".....kka","...kkccc","..kccccc",".kccchhh",".kcchhhh",".kckskas",".kckkddd","..kckddd"}};
static const char*BODY[13]={"...kkdda",".kkacdda","kaaakcda","kaakccca",".kckcccd",".kskkaaa","..kcccck",
 "..kccdk.",".kcccdk.",".kcdkkdk",".kk.kddk","....kddk","...kkkk."};
static const char*MON[3][12]={
{"..k.....","..kk....","..kak..k","...kakka","...kaaaa","..kaaaaa",".kaawkaa",".kaawwaa","kaaaaaaa","kaaaakkk",".kaaaawk","..kkkkkk"},
{".....kkk","...kkaaa","..kaawaa",".kaawwaa","kaaaaaad","kddddddd",".kkkkkkk","....kwkw","...kwwww","...kwkkk","..kddwwk","..kkkkkk"},
{".k......",".kk.....",".kak....",".kadk.kk",".kaaddaa","..kaaaaa",".kawkkaa",".kaaarka","kaaaaaaa",".kkaawkk","...kawdk","....kkkk"}};
static const char*DRAGON[24]={
"..k.............","..kwk...........","...kwk........kk","...kwwk......kwk","....kwwk....kwwk",".k...kwwkkkkwwkk",
"kak..kddaaaaaaad","kaak.kdaaaaaaaaa","kaaakkaakkaaaaaa","kaadakaaawwkaaaa","kadaakaaaakkaaad","kaaaadkaaaaaaadk",
".kaaaadkaaaaadkw",".kdaaaadkkkkkkkk","..kddaaakdwdwdwd","...kkddaakdkkkkk",".....kkdakdddddd","....kaakkaawwwww",
"...kaaaakaawwwww","..kaakaakadddddd","..kwkkwkkaawwwww","..........kaaadd",".........kaakkkk","........kwkwk..."};
static const u16 HAIR[4]={RGB(31,8,3),RGB(5,12,29),RGB(29,29,31),RGB(20,30,31)};
static const u16 COAT[4]={RGB(9,5,8),RGB(7,9,18),RGB(13,4,18),RGB(5,13,16)};
static void spr(const char*const*r,int n,int W,int x,int y,int s,u16 h,u16 c,u16 a){
  for(int j=0;j<n;j++) for(int i=0;r[j][i];i++){
    char p=r[j][i]; if(p=='.') continue;
    u16 col = p=='k'?RGB(2,1,3) : p=='s'?RGB(31,23,17) : p=='h'?h : p=='c'?c :
              p=='d'?(u16)((c>>1)&0x3DEF) : p=='a'?a : WHITE;
    rect(x+i*s,y+j*s,s,s,col); rect(x+(2*W-1-i)*s,y+j*s,s,s,col);
  }
}
static void hero(int id,int x,int y){   // 32x44 + kiem
  u16 a=ECOL[H[id].el];
  spr(HEAD[id],9,8,x,y,2,HAIR[id],COAT[id],a);
  spr(BODY,13,8,x,y+18,2,HAIR[id],COAT[id],a);
  for(int i=0;i<11;i++){ rect(x+4-i*2,y+28-i*2,2,2,WHITE); rect(x+6-i*2,y+28-i*2,2,2,a); }
  rect(x+2,y+30,8,2,a);
}
static void chibiC(int hd,u16 h,u16 c,u16 a,int x,int y){
  const char*r[16]; int n=0;
  for(int i=0;i<9;i++) r[n++]=HEAD[hd][i];
  r[n++]=BODY[0]; r[n++]=BODY[1]; r[n++]=BODY[3]; r[n++]=BODY[5];
  r[n++]=BODY[10]; r[n++]=BODY[11]; r[n++]=BODY[12];
  spr(r,16,8,x,y,1,h,c,a);
}
static void chibi(int id,int x,int y){ chibiC(id,HAIR[id],COAT[id],ECOL[H[id].el],x,y); }
static const char*VIL[20]={
"##############################",
"#............................#",
"#..RRRR..........RRRR........#",
"#..WWWW..........WWWW........#",
"#....F=...........K=.........#",
"#.....=............=.........#",
"#.....=............=....###..#",
"#.....=............=.........#",
"#.....=............=.........#",
"#.....========================",
"#............=................",
"#............=...............#",
"#....~~~~....=......RRRR.....#",
"#....~~~~....=......WWWW.....#",
"#....~~~~....=.......N.......#",
"#............=...P...=.......#",
"#..###.......=========.......#",
"#............................#",
"#............................#",
"##############################"};
static const signed char FLW[8][2]={{2,8},{9,2},{12,6},{25,4},{3,17},{10,12},{27,15},{16,18}};
static char tile(int x,int y){
  if(area==3){
    for(int i=0;i<8;i++) if(FLW[i][0]==x&&FLW[i][1]==y&&!(got>>i&1)) return '*';
    return VIL[y][x];
  }
  char t=MAP[area][y][x];
  if((t=='M'&&H[1].on)||(t=='S'&&H[2].on)||(t=='T'&&H[3].on)||(t=='B'&&won)) t='.';
  return t;
}
static const u16 GND[4]={RGB(12,23,8),RGB(6,16,10),RGB(13,15,20),RGB(13,24,9)};
static const u16 LIT[4]={RGB(19,28,10),RGB(10,21,12),RGB(20,23,29),RGB(21,29,11)};
static void drawTile(int x,int y){
  int sx=(x-cx)*16, sy=(y-cy)*16, v=(x*7+y*13)%11; char t=tile(x,y);
  rect(sx,sy,16,16,GND[area]);
  rect(sx+v,sy+3,2,1,LIT[area]); rect(sx+(v*5)%13,sy+11,2,1,LIT[area]);
  if(t=='.'&&v==4&&area<3){ rect(sx+6,sy+7,4,2,WHITE); rect(sx+7,sy+6,2,4,WHITE); rect(sx+7,sy+7,2,2,RGB(31,24,4)); }
  if(t=='#'){
    rect(sx+6,sy+10,4,6,RGB(11,6,3));
    rect(sx+1,sy+4,14,7,RGB(1,8,5)); rect(sx+3,sy+1,10,12,RGB(1,8,5));
    rect(sx+3,sy+3,9,7,RGB(3,13,6)); rect(sx+4,sy+3,4,3,LIT[area]);
  }
  if(t==',') for(int i=0;i<4;i++){ rect(sx+1+i*4,sy+5+(i&1)*5,1,6,LIT[area]); rect(sx+2+i*4,sy+7+(i&1)*5,1,4,RGB(2,10,4)); }
  if(t=='~'){ rect(sx,sy,16,16,RGB(4,13,25)); rect(sx+2,sy+4,7,1,RGB(16,27,31)); rect(sx+7,sy+11,7,1,RGB(16,27,31)); }
  if(t=='H'){ rect(sx+2,sy+13,12,3,GREY); rect(sx+5,sy+5,6,8,RGB(23,24,27)); rect(sx+6,sy+1,4,4,RGB(12,31,31)); }
  if(t=='='){ rect(sx,sy,16,16,RGB(24,19,11)); rect(sx+v,sy+5,3,2,RGB(19,14,8)); }
  if(t=='R'){ rect(sx,sy,16,16,RGB(23,6,5)); for(int i=3;i<16;i+=5) rect(sx,sy+i,16,2,RGB(16,3,3)); }
  if(t=='W'){ rect(sx,sy,16,16,RGB(29,25,17)); rect(sx+4,sy+4,8,8,RGB(9,5,3)); rect(sx+5,sy+5,6,6,RGB(14,27,31)); }
  if(t=='P'){ rect(sx+1,sy+8,14,8,RGB(15,9,4)); for(int i=0;i<4;i++) rect(sx+i*4,sy+1,4,6,i&1?WHITE:RGB(25,7,22)); rect(sx+6,sy+9,4,5,RGB(8,28,20)); }
  if(t=='*'){ rect(sx+7,sy+8,2,6,RGB(3,14,4)); rect(sx+4,sy+5,8,4,RGB(31,9,19)); rect(sx+6,sy+3,4,8,RGB(31,9,19)); rect(sx+7,sy+6,2,2,RGB(31,28,6)); }
  if(t=='F') chibiC(1,RGB(31,11,20),RGB(6,17,9),RGB(31,20,26),sx,sy);
  if(t=='K') chibiC(2,RGB(14,8,3),RGB(27,27,29),RGB(31,15,4),sx,sy);
  if(t=='N') chibiC(0,RGB(22,22,23),RGB(8,11,17),RGB(31,26,10),sx,sy);
  if(t=='M') chibi(1,sx,sy);
  if(t=='S') chibi(2,sx,sy);
  if(t=='T') chibi(3,sx,sy);
  if(t=='B') spr(MON[0],12,8,sx,sy+2,1,0,0,ECOL[1]);
}
static int follow(void){
  int ox=cx, oy=cy;
  if(area!=3){ cx=0; cy=0; }
  else{
    if(px-cx<3||px-cx>11) cx=px-7;
    if(py-cy<2||py-cy>7) cy=py-5;
    cx = cx<0?0:cx>15?15:cx; cy = cy<0?0:cy>10?10:cy;
  }
  return cx!=ox||cy!=oy;
}
static void drawMap(void){
  follow();
  for(int y=0;y<10;y++) for(int x=0;x<15;x++) drawTile(cx+x,cy+y);
  chibi(cur,(px-cx)*16,(py-cy)*16);
}
static void frame(int y,int h){
  rect(0,y,240,h,RGB(2,3,9)); rect(0,y,240,2,RGB(16,22,31)); rect(0,y+h-2,240,2,RGB(16,22,31));
}
static void say(const char*a,const char*b,int n){
  frame(106,54);
  text(8,118,a,WHITE);
  int x=text(8,138,b,RGB(31,28,8));
  if(n>=0) num(x+8,138,n,WHITE);
  waitA();
}
static void healAll(void){ for(int i=0;i<4;i++){ H[i].hp=H[i].max; H[i].cd=0; } }

/* ---------- Chien dau theo luot ---------- */
static void nextHero(void){
  for(int i=1;i<=4;i++){ int j=(cur+i)%4; if(H[j].on&&H[j].hp>0){ cur=j; return; } }
}
static void scene(void){
  static const u16 sky[3]={RGB(9,18,28),RGB(12,7,18),RGB(3,6,16)};
  static const u16 far[3]={RGB(7,13,21),RGB(8,4,13),RGB(14,21,29)};
  for(int y=0;y<56;y+=4) rect(0,y,240,4,sky[area]+RGB(y/6,y/7,y/20));
  for(int x=0;x<240;x+=4){
    int a=(x+area*30)%96, h=a<48?a:96-a;
    if(area==2) h = (x/4)%5==0 ? 34+(x%23) : 8;   // tinh the bang
    rect(x,56-h,4,h,far[area]);
  }
  rect(0,56,240,50,GND[area]);
  for(int y=60;y<106;y+=4+(y-56)/5) rect(0,y,240,1,LIT[area]);
  for(int i=0;i<30;i++) rect((i*53)%236,60+(i*29)%42,3,2,LIT[area]);
}
static void drawBattle(const Foe*f,int hp,int aura){
  Hero*h=&H[cur];
  scene();
  int id=f-FOE;
  rect(id==3?20:32,98,id==3?80:60,5,RGB(2,4,5));
  if(id==3) spr(DRAGON,24,16,12,30,3,0,0,ECOL[1]);
  else spr(MON[id],12,8,30,52,4,0,ECOL[f->el],ECOL[f->el]);
  static const int PX[3]={170,202,186}, PY[3]={36,46,60};
  int n=0;
  for(int i=0;i<4;i++) if(i!=cur&&H[i].on&&H[i].hp>0){ hero(i,PX[n],PY[n]); n++; }
  rect(128,97,36,5,ECOL[h->el]);
  hero(cur,130,56);
  int x=text(4,3,f->name,WHITE); text(x+8,3,EL[f->el],ECOL[f->el]);
  rect(3,15,124,7,RGB(2,1,3)); rect(5,17,hp*120/f->hp,3,RGB(31,6,6)); num(132,13,hp,WHITE);
  if(aura){ x=text(4,25,"DINH:",WHITE); text(x+8,25,EL[aura],ECOL[aura]); }
  x=text(168,3,"THUOC:",WHITE); num(x,3,pot,WHITE);
  frame(106,54);
  spr(HEAD[cur],9,8,4,118,3,HAIR[cur],COAT[cur],ECOL[h->el]);
  text(58,110,h->name,ECOL[h->el]);
  for(int i=0;i<4;i++) rect(110+i*10,113,7,7,i<h->nl?ECOL[h->el]:GREY);
  x=num(154,110,h->hp,WHITE); x=text(x,110,"/",WHITE); num(x,110,h->max,WHITE);
  rect(58,122,176,4,GREY); rect(58,122,h->hp*176/h->max,4,RGB(8,29,10));
  x=text(58,130,"A:CHEM",WHITE); text(x+16,130,"B:KY NANG",h->cd?GREY:ECOL[h->el]);
  x=text(58,144,"R:SIEU",h->nl>=4?ECOL[h->el]:GREY); text(x+8,144,"L:DOI SEL:CHAY",WHITE);
}
static void slash(int big,u16 c){
  int cx=big?60:62, cy=big?64:76;
  for(int i=0;i<48;i++){
    rect(cx+22-i,cy-26+i,5,4,c); rect(cx+24-i,cy-25+i,2,2,WHITE);
    if(!(i&7)) vsync();
  }
  for(int i=0;i<12;i++) vsync();
}
static void cutin(void){
  static const char*ULT[4]={"HOA LONG TRAM","THUY NGUYET","LOI PHA","BANG DIEM"};
  u16 a=ECOL[H[cur].el];
  frame(36,68); rect(0,36,240,4,a); rect(0,100,240,4,a);
  for(int i=0;i<18;i++) rect(rnd(190),42+rnd(56),20+rnd(30),1,a);
  spr(HEAD[cur],9,8,12,43,6,HAIR[cur],COAT[cur],a);
  text(122,62,ULT[cur],WHITE); rect(122,76,100,2,a);
  for(int i=0;i<60;i++) vsync();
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
    if(k&KSTART){ if(pot&&h->hp<h->max){ pot--; h->hp+=h->max/2; if(h->hp>h->max) h->hp=h->max; say("DUNG THUOC","HP HOI LAI",-1); } continue; }
    if(k&KSEL){ if(id==3){ say("TRAN TRUM!","KHONG THE CHAY",-1); continue; } return 0; }
    int d=h->atk+rnd(4), el=0;
    if(k&KA){ h->nl++; }
    else if((k&KB)&&!h->cd){ el=h->el; d=d*3/2; h->nl+=2; h->cd=2; }
    else if((k&KR)&&h->nl>=4){ el=h->el; d*=3; h->nl=0; cutin(); drawBattle(f,hp,aura); }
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
    slash(id==3,ECOL[el]); hp-=d; if(hp<0) hp=0;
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
  if(r<0){ say("CA DOI GUC NGA...","VE LANG",-1); healAll(); area=3; px=7; py=9; }
  if(r>0&&id==3){ won=1; say("RONG LUA DA BAI!","BAN DA PHA DAO",-1); }
  drawMap();
}

/* ---------- Luu game ---------- */
#define SRAM ((volatile unsigned char*)0x0E000000)
__attribute__((used,aligned(4))) static const char SAVETAG[]="SRAM_V113";
static int hassave(void){ return SRAM[0]=='N'&&SRAM[1]=='T'&&SRAM[2]=='K'&&SRAM[3]=='2'; }
static void save(void){
  int v[12]={area,px,py,lv,xp,won,H[1].on|H[2].on<<1|H[3].on<<2,gold,pot,q1,q2,got};
  for(int i=0;i<12;i++){ SRAM[4+i*2]=v[i]; SRAM[5+i*2]=v[i]>>8; }
  SRAM[0]='N'; SRAM[1]='T'; SRAM[2]='K'; SRAM[3]='2';
}
static void load(void){
  int v[12]; for(int i=0;i<12;i++) v[i]=SRAM[4+i*2]|SRAM[5+i*2]<<8;
  area=v[0]; px=v[1]; py=v[2]; lv=v[3]; xp=v[4]; won=v[5];
  for(int i=1;i<4;i++) H[i].on=v[6]>>(i-1)&1;
  gold=v[7]; pot=v[8]; q1=v[9]; q2=v[10]; got=v[11];
  for(int i=0;i<4;i++){ H[i].max+=6*(lv-1); H[i].atk+=2*(lv-1); }
  healAll();
}

/* ---------- Nhiem vu ---------- */
static int nflw(void){ int n=0; for(int i=0;i<8;i++) n+=got>>i&1; return n; }
static void reward(int g){ gold+=g; pot++; say("THUONG 1 THUOC VA","VANG:",g); }
static void talk(char t){
  if(t=='F'){
    if(!q1){ q1=1; got=0; say("CO HOA: HAI GIUP CO","SO HOA CAN:",5); }
    else if(nflw()>=5){ q1=0; got=0; say("CO HOA:","DEP QUA! CAM ON",-1); reward(20); }
    else say("CO HOA: CHUA DU","DA HAI:",nflw());
  } else if(t=='K'){
    if(!q2){ q2=1; say("CHU BANH: GIAO BANH","CHO BAC TU PHIA NAM",-1); }
    else if(q2==2){ q2=0; say("CHU BANH:","GIOI LAM!",-1); reward(30); }
    else say("CHU BANH:","BAC TU DANG DOI!",-1);
  } else if(t=='N'){
    if(q2==1){ q2=2; say("BAC TU: BANH NGON!","VE BAO CHU BANH",-1); }
    else say("BAC TU:","TROI DEP NHI",-1);
  } else {
    frame(106,54); text(8,118,"THUOC GIA 25 VANG",WHITE); text(8,138,"A:MUA  B:THOI",WHITE);
    int k; do k=key(); while(!(k&(KA|KB)));
    if(k&KA){
      if(gold>=25){ gold-=25; pot++; say("DA MUA!","THUOC:",pot); }
      else say("KHONG DU VANG","BAN CO:",gold);
    }
  }
}

/* ---------- Kham pha ---------- */
int main(void){
  REG_DISPCNT=0x0403;
  area=2; scene();
  rect(0,106,240,54,BOX);
  for(int i=0;i<4;i++) hero(i,52+i*42,58);
  text(72,14,"NGUYEN TO KY",RGB(31,28,8));
  int has=hassave();
  text(40,130,has?"START:TIEP  SELECT:MOI":"      BAM START",WHITE);
  int k; do k=key(); while(!(k&KSTART) && !(has&&(k&KSEL)));
  area=3; px=7; py=9;
  if(has&&(k&KSTART)) load();
  drawMap();
  say("LANG GIO: HOI DAN LANG","PHIA DONG CO QUAI",-1);
  drawMap();
  for(;;){
    int k=key(), dx=0, dy=0;
    if(k&KL){ nextHero(); drawMap(); continue; }
    if(k&KSTART){
      frame(106,54);
      int x=text(8,118,"VANG:",WHITE); x=num(x,118,gold,WHITE);
      x=text(x+16,118,"THUOC:",WHITE); num(x,118,pot,WHITE);
      text(8,138, q2==1?"GIAO BANH CHO BAC TU" : q2==2?"VE BAO CHU BANH" : q1?"HAI 5 HOA CHO CO HOA" : "HOI DAN LANG NHAN VIEC", RGB(31,28,8));
      waitA(); drawMap(); continue;
    }
    if(k&KLEFT) dx=-1; else if(k&KRIGHT) dx=1;
    else if(k&KUP) dy=-1; else if(k&KDOWN) dy=1; else continue;
    int nx=px+dx, ny=py+dy, go=0;
    if(area==3){ if(nx>29){ area=0; px=0; py=ny-5; go=1; } }
    else if(nx<0){ if(area==0){ area=3; px=29; py=ny+5; healAll(); } else { area--; px=14; } go=1; }
    else if(nx>14){ area++; px=0; go=1; }
    if(go){ drawMap(); save(); continue; }
    char t=tile(nx,ny);
    if(t=='#'||t=='~'||t=='R'||t=='W') continue;
    if(t=='B'){ fight(3); save(); continue; }
    if(t=='F'||t=='K'||t=='N'||t=='P'){ talk(t); drawMap(); save(); continue; }
    drawTile(px,py); px=nx; py=ny;
    if(follow()) drawMap(); else chibi(cur,(px-cx)*16,(py-cy)*16);
    int who = t=='M'?1 : t=='S'?2 : t=='T'?3 : 0;
    if(who){ H[who].on=1; H[who].hp=H[who].max; say("DONG DOI MOI!",H[who].name,-1); drawMap(); }
    if(t=='H'){ healAll(); say("TUONG THAN","DA HOI MAU",-1); drawMap(); }
    if(t=='*'&&q1){
      for(int i=0;i<8;i++) if(FLW[i][0]==px&&FLW[i][1]==py) got|=1<<i;
      say("HAI HOA!","DA CO:",nflw()); drawMap();
    }
    if(t==',' && !rnd(7)) fight(area);
    save();
  }
}
