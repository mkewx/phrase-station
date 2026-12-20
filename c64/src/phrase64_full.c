/* ============================================================
   JASON LEE'S PHRASE MACHINE - BUILD 1
   C64 + C64 Ultimate (UCI) + SID   -   cc65
   Sibling of Phrase Station v13.6 (styles compiled from it)
   ============================================================ */
#include <c64.h>
#include <conio.h>
#include <string.h>
#include <stdlib.h>
#include "styles_meta.h"
#include "ultimate_lib.h"

/* ---------- colors (C64 hw codes) ---------- */
#define C_BLK 0
#define C_WHT 1
#define C_RED 2
#define C_CYN 3
#define C_PUR 4
#define C_GRN 5
#define C_BLU 6
#define C_YEL 7
#define C_ORG 8
#define C_BRN 9
#define C_LRD 10
#define C_DGY 11
#define C_GRY 12
#define C_LGN 13
#define C_LBL 14
#define C_LGY 15

#define SCRN ((unsigned char*)0x0400)
#define CRAM ((unsigned char*)0xD800)
#define JIFFY (*(volatile unsigned char*)0x00A2)

/* ---------- parts ---------- */
#define P_DR 0
#define P_BS 1
#define P_CH 2
#define P_PD 3
#define P_LD 4
#define P_SB 5
#define P_RG 6
#define P_AR 7
#define P_CM 8
#define P_AX 9
static const char part_tag[10][3]={"DR","BS","CH","PD","LD","SB","RG","AR","CM","AX"};
static const unsigned char part_midi_ch[10]={9,1,2,3,0,4,5,6,7,9};

/* ---------- chord model ---------- */
#define T_MAJ 0
#define T_MIN 1
#define T_DOM7 2
#define T_M7 3
#define T_MAJ7 4
#define T_SUS4 5
#define T_SUS2 6
#define T_DIM 7
#define NOROOT 0xFF
static const char root_nm[12][3]={"C ","C#","D ","EB","E ","F ","F#","G ","AB","A ","BB","B "};
static const char type_nm[8][5]={"MAJ","MIN","7","M7","MAJ7","SUS4","SUS2","DIM"};
/* degree token semitones per chord type; tokens R 2 b3 3 4 5 b6 6 b7 7 9 */
static const unsigned char tok_semi[8][11]={
 /* maj  */ {0,2,3,4,5,7,8,9,10,11,14},
 /* min  */ {0,2,3,3,5,7,8,9,10,10,14},
 /* dom7 */ {0,2,3,4,5,7,8,9,10,10,14},
 /* m7   */ {0,2,3,3,5,7,8,9,10,10,14},
 /* maj7 */ {0,2,3,4,5,7,8,9,11,11,14},
 /* sus4 */ {0,2,5,5,5,7,8,9,10,10,14},
 /* sus2 */ {0,2,2,2,5,7,8,9,10,10,14},
 /* dim  */ {0,2,3,3,5,6,8,9,9,9,14}
};
/* triad intervals for chord voicing per type (3 notes + optional 7th, 0xFF none) */

typedef struct { unsigned char root, type, bass; } Chd; /* bass=NOROOT none */
typedef struct { Chd b[4]; unsigned char used; /* bitmask beats */ } Bar;

#define MAXBARS 32
static Bar track[MAXBARS];
static unsigned char nbars=8;
static Bar undo_bar; static unsigned char undo_idx=0xFF;


/* ============================================================
   REU  (RAM Expansion Unit - built into the C64 Ultimate)
   Registers live at $DF00-$DF0A: clear of the Command Interface
   ($DF1C) and of the ARM2SID FM window ($DF40).
   Pattern bar-data is parked here so it costs no C64 RAM.
   ============================================================ */
#define REU_CMD    (*(volatile unsigned char*)0xDF01)
#define REU_C64LO  (*(volatile unsigned char*)0xDF02)
#define REU_C64HI  (*(volatile unsigned char*)0xDF03)
#define REU_RLO    (*(volatile unsigned char*)0xDF04)
#define REU_RMID   (*(volatile unsigned char*)0xDF05)
#define REU_RHI    (*(volatile unsigned char*)0xDF06)
#define REU_LENLO  (*(volatile unsigned char*)0xDF07)
#define REU_LENHI  (*(volatile unsigned char*)0xDF08)
#define REU_IRQ    (*(volatile unsigned char*)0xDF09)
#define REU_CTRL   (*(volatile unsigned char*)0xDF0A)
#define REU_STASH  0x90    /* C64 -> REU */
#define REU_FETCH  0x91    /* REU -> C64 */
static unsigned char reu_ok=0;
static void reu_xfer(void*addr,unsigned long r,unsigned int len,unsigned char cmd){
  unsigned int a=(unsigned int)addr;
  REU_C64LO=(unsigned char)(a&0xFF);   REU_C64HI=(unsigned char)(a>>8);
  REU_RLO=(unsigned char)(r&0xFF);     REU_RMID=(unsigned char)((r>>8)&0xFF);
  REU_RHI=(unsigned char)((r>>16)&0xFF);
  REU_LENLO=(unsigned char)(len&0xFF); REU_LENHI=(unsigned char)(len>>8);
  REU_IRQ=0; REU_CTRL=0;
  REU_CMD=cmd;
}
static unsigned char reu_detect(void){
  static unsigned char probe[4]={0xA5,0x5A,0x3C,0xC3};
  static unsigned char back[4];
  back[0]=back[1]=back[2]=back[3]=0;
  reu_xfer(probe,0x000100UL,4,REU_STASH);
  reu_xfer(back ,0x000100UL,4,REU_FETCH);
  return (back[0]==0xA5&&back[1]==0x5A&&back[2]==0x3C&&back[3]==0xC3)?1:0;
}


/* ---------- SID instrument presets ---------- */
typedef struct { unsigned char wave,ad,sr,pw,cat; char nm[10]; } Preset;
static const Preset PRESETS[]={
 {0x80,0x08,0x00,8,0,"TIGHT KIT"},{0x80,0x18,0x10,8,0,"ROOM KIT"},
 {0x80,0x38,0x30,8,0,"SOFT KIT"},{0x80,0x04,0x00,8,0,"CLICK KIT"},
 {0x40,0x08,0xA6,6,1,"PULSE BAS"},{0x20,0x08,0xA7,8,1,"SAW BASS"},
 {0x10,0x18,0xC9,8,1,"SUB ROUND"},{0x40,0x06,0x95,2,1,"ACID BASS"},
 {0x20,0x04,0x86,8,1,"PLUCK BAS"},
 {0x20,0x48,0xB9,8,2,"WARM PAD"},{0x10,0x78,0xCB,8,2,"GLASS PAD"},
 {0x40,0x09,0xA8,10,2,"STAB"},{0x20,0x28,0xB8,8,2,"STRINGS"},
 {0x10,0x88,0xDB,8,2,"AIR PAD"},
 {0x20,0x18,0xC9,8,3,"SAW LEAD"},{0x40,0x18,0xC9,6,3,"PULSE LD"},
 {0x10,0x28,0xB8,8,3,"SOFT TRI"},{0x40,0x05,0xA4,4,3,"PLUCK ARP"},
 {0x10,0x08,0xA6,8,3,"BELL TONE"},{0x20,0x38,0xC9,8,3,"SMOOTH"}
};
#define NPRESET 20
#define PWAVE_OF(i) (PRESETS[i].wave)
#define PAD_OF(i)   (PRESETS[i].ad)
#define PSR_OF(i)   (PRESETS[i].sr)
#define PPW_OF(i)   (PRESETS[i].pw)
#define PCAT_OF(i)  (PRESETS[i].cat)
#define PNAME_OF(i) (PRESETS[i].nm)
static const unsigned char part_cat[10]={0,1,2,2,3,1,3,3,3,0};
static unsigned char vov[10][4];
static unsigned int  vov_set=0;
static unsigned char vpick[10];
static unsigned char vsel=0;
/* ---------- patterns / song ---------- */
#define NLIB 5
#define NAMELEN 12
typedef struct {
  char name[NAMELEN+1];
  unsigned char used, sub, section, bpm, bars, fam;
} Pat;                       /* header only - 19 bytes */
static Pat lib[NLIB];
static unsigned char styfile[4050];
static Bar patbuf[MAXBARS];   /* pattern working buffer - its OWN memory, never aliased */
#define PAT_BYTES ((unsigned int)sizeof(Bar)*MAXBARS)

#define PAT_REU(i) (0x001000UL + (unsigned long)(i)*512UL)
static void pat_store(unsigned char slot){ reu_xfer(patbuf,PAT_REU(slot),PAT_BYTES,REU_STASH); }
static void pat_load(unsigned char slot){ reu_xfer(patbuf,PAT_REU(slot),PAT_BYTES,REU_FETCH); }
#define NSONG 20
static unsigned char song[NSONG]; static unsigned char nsong=0;
static char songname[NAMELEN+1]="TWTM TRACK";

/* ---------- state ---------- */
static unsigned char cur_sub=0, cur_sec=1 /*A*/, bpm=95;
static unsigned char mutes=0; /* bit per part 0..7 */ static unsigned char mutes2=0; /* parts 8,9 */
static unsigned char playing=0;
static unsigned char cx=0, cy=0;           /* cursor bar (0..31) via cy*4+cx, beat sel in entry */
static unsigned char step=0;               /* 16th within section-bar */
static unsigned char playbar=0;
static unsigned char queued_sec=0xFF, fill_return=0xFF;
static unsigned int tick_acc=0, tick_per_step=0;
static unsigned char scrn_mode=0; /* 0 pattern 1 song 2 settings */
static unsigned char song_cur=0;
/* per-part SID voice, carried in each style file: wave / attack-decay / sustain-release / pulse-width */
#define PWAVE(p) ((vov_set&(1U<<(p)))?vov[p][0]:styfile[70+(p)*4])
#define PAD(p)   ((vov_set&(1U<<(p)))?vov[p][1]:styfile[70+(p)*4+1])
#define PSR(p)   ((vov_set&(1U<<(p)))?vov[p][2]:styfile[70+(p)*4+2])
#define PPW(p)   ((vov_set&(1U<<(p)))?vov[p][3]:styfile[70+(p)*4+3])
static char basepath[26];
static unsigned char nfam=0, cur_fam=0, cur_fsub=0;
static unsigned char famdir[24][9];
static unsigned char famsubs[24];

static unsigned char sty_ok=0;
#define STYMETA (styfile)
#define STYTURN (styfile+110)
#define STYOFF  (styfile+211)
#define STYEV   (styfile+371)
static unsigned char usb_cd(void);
static void openf(unsigned char attr,const char*s);
static void cdir(const char*s);
static void delf(const char*s);
static unsigned char save_vox(void);
static void sid_voice(unsigned char v,unsigned char part);
extern unsigned char part_v[10][3];
static void sid_voice(unsigned char v,unsigned char part);
extern unsigned char part_v[10][3];
extern unsigned char part_nv[10];

static unsigned char uci_ok=0;
static unsigned char voice_part[6];    /* which part sounds on this voice (0xFF=idle) */
static unsigned char part_voice[10];   /* which voice a part owns   (0xFF=silent)   */
static unsigned char lastj=0;   /* jiffy stamp for the transport clock */
static unsigned char lock_chords=0;
static unsigned char nvoices=6;   /* 6 = dual SID, 3 = single SID */
static unsigned char sid2_seen=0;  /* 1 = keep chords+tempo when style changes */

static const char sec_names[8][6]={"INTRO","A","B","C","D","FILLA","FILLB","END"};

/* ============================================================
   screen helpers (direct VRAM)
   ============================================================ */
static unsigned char a2s(unsigned char c){
  if(c>=0xC1&&c<=0xDA) return c-0xC0; /* petscii shifted letters */
  if(c>=0x41&&c<=0x5A) return c-0x40; /* ascii/petscii letters   */
  if(c>=0x61&&c<=0x7A) return c-0x60;
  return c&0x7F;
}
static void detrans(char*p,unsigned int n){
  while(n--){ unsigned char c=(unsigned char)*p;
    if(c>=0xC1&&c<=0xDA) *p=c-0x80; ++p; }
}
static void normalize_tables(void){
  detrans((char*)root_nm,sizeof(root_nm));
  detrans((char*)type_nm,sizeof(type_nm));
  detrans((char*)sec_names,sizeof(sec_names));
}
static unsigned char getkey(void){
  unsigned char k=cgetc();
  if(k>=0xC1&&k<=0xDA) k-=0x80; /* shifted letters -> plain */
  return k;
}
static void sput(unsigned char x,unsigned char y,const char*s,unsigned char col){
  unsigned int o=(unsigned int)y*40+x;
  while(*s){ SCRN[o]=a2s(*s); CRAM[o]=col; ++o; ++s; }
}
static void sputr(unsigned char x,unsigned char y,const char*s,unsigned char col){
  unsigned int o=(unsigned int)y*40+x;
  while(*s){ SCRN[o]=a2s(*s)|0x80; CRAM[o]=col; ++o; ++s; }
}
static void sfill(unsigned char x,unsigned char y,unsigned char w,unsigned char code,unsigned char col){
  unsigned int o=(unsigned int)y*40+x; unsigned char i;
  for(i=0;i<w;++i){ SCRN[o]=code; CRAM[o]=col; ++o; }
}
static void num2(char*d,unsigned char v){ d[0]='0'+v/10; d[1]='0'+v%10; d[2]=0; }
static void num3(char*d,unsigned char v){ d[0]='0'+v/100; d[1]='0'+(v/10)%10; d[2]='0'+v%10; d[3]=0; }

/* panel face: cream w/ wood trim, badge, buttons */
static void draw_lock(void){
  /* LOK button: green when chords+tempo are locked across style changes */
  unsigned char col = lock_chords? C_GRN : C_DGY;
  sputr(36,22,"LOK",col);
  sputr(36,23," L ",col);
}
static void draw_face(void){
  unsigned char x,y;
  VIC.bordercolor=C_BLK; VIC.bgcolor0=C_BLK;
  /* wood trim rows 0,24: checker dither */
  for(x=0;x<40;++x){
    SCRN[x]=0x66; CRAM[x]=(x&1)?C_ORG:C_BRN;
    SCRN[24*40+x]=0x66; CRAM[24*40+x]=(x&2)?C_ORG:C_BRN;
  }
  /* badge row 1 */
  sfill(0,1,40,0xA0,C_DGY);
  sput(9,1,"THE JASON LEE QY64",C_YEL);
  SCRN[40+1]=0x51; CRAM[40+1]=C_GRY; SCRN[40+38]=0x51; CRAM[40+38]=C_GRY;
  /* cream stripes rows 2,19 */
  sfill(0,2,40,0xA0,C_LGY); sfill(0,19,40,0xA0,C_LGY);
  /* screen area rows 3-18 black w/ cream side columns */
  for(y=3;y<19;++y){
    sfill(0,y,1,0xA0,C_LGY); sfill(39,y,1,0xA0,C_LGY);
    sfill(1,y,38,0x20,C_LGN);
  }
  /* LED strip rows 20-21 */
  sfill(0,20,40,0x20,C_BLK); sfill(0,21,40,0x20,C_BLK);
  sfill(0,20,1,0xA0,C_LGY); sfill(39,20,1,0xA0,C_LGY);
  sfill(0,21,1,0xA0,C_LGY); sfill(39,21,1,0xA0,C_LGY);
  /* buttons rows 22-23 */
  sfill(0,22,40,0xA0,C_LGY); sfill(0,23,40,0xA0,C_LGY);
  sputr(1,22,"START",C_RED);  sputr(1,23," SPC ",C_RED);
  sputr(7,22,"CAT",C_ORG);    sputr(7,23," Y ",C_ORG);
  sputr(13,22,"STYLE",C_YEL); sputr(13,23,"  U  ",C_YEL);
  sputr(17,22,"SAVE",C_GRN);  sputr(17,23," W  ",C_GRN);
  sputr(22,22,"MIDI",C_LBL);  sputr(22,23," M  ",C_LBL);
  sputr(27,22,"UNDO",C_CYN);  sputr(27,23," Z  ",C_CYN);
  sputr(32,22,"ROL",C_PUR);   sputr(32,23," D ",C_PUR);
  draw_lock();
}
static void draw_leds(void){
  unsigned char i,mut,col;
  for(i=0;i<10;++i){
    mut = (i<8)? (mutes>>i)&1 : (mutes2>>(i-8))&1;
    col = mut? C_DGY : ((part_voice[i]==0xFF)? C_DGY : C_RED);
    SCRN[20*40+2+i*4]=0x51; CRAM[20*40+2+i*4]=col;
    sput(1+i*4,21,part_tag[i],(part_voice[i]==0xFF)?C_DGY:C_LGY);
  }
}
static unsigned char led_ct[10];
static void led_hit(unsigned char part){
  CRAM[20*40+2+part*4]=C_LRD;   /* bright red flash on the note */
  led_ct[part]=3;
}
static void led_decay(void){      /* called each 16th: flash fades back */
  unsigned char i;
  for(i=0;i<10;++i){
    if(led_ct[i] && !--led_ct[i]){
      unsigned char mut=(i<8)?((mutes>>i)&1):((mutes2>>(i-8))&1);
      CRAM[20*40+2+i*4]= mut? C_DGY : ((part_voice[i]==0xFF)? C_DGY : C_RED);
    }
  }
}
static void clr_screenarea(void){
  unsigned char y;
  for(y=3;y<19;++y) sfill(1,y,38,0x20,C_LGN);
}
static void draw_tabs(void){
  sput(2,3,"PATTERN",C_GRN); sput(12,3,"SONG",C_GRN); sput(18,3,"SETTINGS",C_GRN);
  if(scrn_mode==0) sputr(2,3,"PATTERN",C_GRN);
  else if(scrn_mode==1) sputr(12,3,"SONG",C_GRN);
  else sputr(18,3,"SETTINGS",C_GRN);
}

/* ---------- chord helpers ---------- */
static Chd* bar_at(unsigned char bar,unsigned char beat){
  Bar*b=&track[bar]; unsigned char i;
  for(i=beat+1;i;--i){
    if(b->used&(1<<(i-1))) return &b->b[i-1];
  }
  return &b->b[0];
}
static unsigned char type_col(unsigned char t){
  if(t==T_MAJ) return C_LGN;
  if(t==T_MIN) return C_GRN;
  return C_WHT;
}
static void chord_label(char*d,Chd*c){
  unsigned char n=0;
  d[0]=root_nm[c->root][0]; n=1;
  if(root_nm[c->root][1]!=' '){ d[1]=root_nm[c->root][1]; n=2; }
  if(c->type!=T_MAJ){ strcpy(d+n, type_nm[c->type]); n+=strlen(type_nm[c->type]); }
  if(c->bass!=NOROOT){
    d[n++]='/';
    d[n++]=root_nm[c->bass][0];
    if(root_nm[c->bass][1]!=' ') d[n++]=root_nm[c->bass][1];
  }
  d[n]=0;
}

/* ---------- BiaB parser ---------- */
/* returns 0 ok. token uppercase, no spaces */
static const unsigned char SFX_MAJ7[4]={0x4D,0x41,0x4A,0x37};
static const unsigned char SFX_MIN7[4]={0x4D,0x49,0x4E,0x37};
static const unsigned char SFX_MIN[3]={0x4D,0x49,0x4E};
static const unsigned char SFX_M7[2]={0x4D,0x37};
static const unsigned char SFX_DIM[3]={0x44,0x49,0x4D};
static const unsigned char SFX_SUS2[4]={0x53,0x55,0x53,0x32};
static const unsigned char SFX_SUS4[4]={0x53,0x55,0x53,0x34};
static const unsigned char SFX_SUS[3]={0x53,0x55,0x53};
static unsigned char m_at(const char*s,const unsigned char*t,unsigned char n){
  unsigned char i; for(i=0;i<n;++i) if((unsigned char)s[i]!=t[i]) return 0; return 1;
}
static unsigned char parse_chord(const char*s, Chd*out){
  static const unsigned char base_pc[7]={9,11,0,2,4,5,7}; /* A..G */
  unsigned char pc, type=T_MAJ, bass=NOROOT, c0;
  c0=(unsigned char)*s;
  if(c0<0x41||c0>0x47) return 1;
  pc=base_pc[c0-0x41]; ++s;
  if((unsigned char)*s==0x23){ pc=(pc+1)%12; ++s; }
  else if((unsigned char)*s==0x42){ pc=(pc+11)%12; ++s; }
  if(m_at(s,SFX_MAJ7,4)){ type=T_MAJ7; s+=4; }
  else if(m_at(s,SFX_MIN7,4)){ type=T_M7; s+=4; }
  else if(m_at(s,SFX_MIN,3)){ type=T_MIN; s+=3; }
  else if(m_at(s,SFX_M7,2)){ type=T_M7; s+=2; }
  else if(m_at(s,SFX_DIM,3)){ type=T_DIM; s+=3; }
  else if(m_at(s,SFX_SUS2,4)){ type=T_SUS2; s+=4; }
  else if(m_at(s,SFX_SUS4,4)){ type=T_SUS4; s+=4; }
  else if(m_at(s,SFX_SUS,3)){ type=T_SUS4; s+=3; }
  else if((unsigned char)*s==0x4D){ type=T_MIN; ++s; }
  else if((unsigned char)*s==0x37){ type=T_DOM7; ++s; }
  if((unsigned char)*s==0x2F){
    ++s; c0=(unsigned char)*s;
    if(c0<0x41||c0>0x47) return 1;
    bass=base_pc[c0-0x41]; ++s;
    if((unsigned char)*s==0x23){ bass=(bass+1)%12; ++s; }
    else if((unsigned char)*s==0x42){ bass=(bass+11)%12; ++s; }
  }
  if(*s) return 1;
  out->root=pc; out->type=type; out->bass=bass;
  return 0;
}
/* ---------- grid ---------- */
static void draw_status(void){
  char b[8];
  sfill(2,5,36,0x20,C_LGN);
  sput(2,5,"BPM",C_GRN); num3(b,bpm); sput(6,5,b,C_LGN);
  sput(11,5,"SEC",C_GRN); sput(15,5,sec_names[cur_sec],C_LGN);
  sput(22,5,"BAR",C_GRN);
  num2(b,(playing?playbar:(cy*4+cx))+1); sput(26,5,b,C_LGN);
  sput(30,5,playing?">PLAY":" STOP",playing?C_LGN:C_GRY);
}
static void draw_grid(void){
  unsigned char r,bi,bt; unsigned int o; char nm[3];
  { char nb[15]; unsigned char q;
    for(q=0;q<14;++q) nb[q]=STYMETA[56+q]; nb[14]=0;
    sput(2,4,nb,C_GRN);
    for(q=0;q<14;++q) nb[q]=STYMETA[42+q]; nb[14]=0;
    sput(17,4,nb,C_GRN);
    /* sub-style position, so it is obvious that U is advancing */
    { char sb[4]; sput(32,4,"S",C_GRY); num2(sb,cur_fsub+1); sput(33,4,sb,C_YEL);
      sput(35,4,"/",C_GRY); num2(sb,famsubs[cur_fam]); sput(36,4,sb,C_GRY); }
    if(!sty_ok) sput(2,5,"STYLE LOAD FAILED",C_LRD); }
  draw_status();
  sfill(1,6,38,0x40,C_DGY);
  for(r=0;r<8;++r){
    unsigned char y=7+r; unsigned char x=1;
    char lb[3]; num2(lb,r*4+1); sput(1,y,lb,C_GRY);
    x=4;
    for(bi=0;bi<4;++bi){
      unsigned char bar=r*4+bi;
      Bar*B=&track[bar];
      for(bt=0;bt<4;++bt){
        o=(unsigned int)y*40+x;
        if(bar>=nbars){
          SCRN[o]=0x20; SCRN[o+1]=0x20; CRAM[o]=C_DGY; CRAM[o+1]=C_DGY;
        } else if(B->used&(1<<bt)){
          Chd*c=&B->b[bt];
          unsigned char rv=(c->type==T_MIN)?0x80:0;  /* minor = reversed block for instant ID */
          nm[0]=root_nm[c->root][0]; nm[1]=root_nm[c->root][1]; nm[2]=0;
          SCRN[o]=a2s(nm[0])|rv;
          SCRN[o+1]=((nm[1]==' ')?0x20:a2s(nm[1]))|rv;
          CRAM[o]=CRAM[o+1]=type_col(c->type);
          if(c->bass!=NOROOT){ SCRN[o+1]=a2s('/')|rv; }
        } else {
          SCRN[o]=0x2E; SCRN[o+1]=0x20; CRAM[o]=C_DGY; CRAM[o+1]=C_DGY;
        }
        if(!playing && bar==(unsigned char)(cy*4+cx) && bt==0 && (B->used||bar<nbars)){
          /* cursor: reverse the 2 cells of beat1 of selected bar */
        }
        x+=2;
      }
      ++x;
    }
  }
  /* cursor highlight */
  if(!playing){
    unsigned char bar=cy*4+cx;
    unsigned char y=7+bar/4, xx=4+(bar%4)*9;
    o=(unsigned int)y*40+xx;
    CRAM[o]=CRAM[o+1]=C_YEL;   /* cursor = yellow, distinct from minor's reversed block */
  }
  sfill(1,15,38,0x40,C_DGY);
  /* detail line for cursor bar */
  {
    unsigned char bar=cy*4+cx; char lab[20]; char b2[4]; unsigned char x=2, bt;
    sfill(2,16,36,0x20,C_LGN);
    num2(b2,bar+1);
    sput(2,16,"BAR",C_GRN); sput(6,16,b2,C_GRN); sput(8,16,":",C_GRN);
    x=10;
    for(bt=0;bt<4;++bt){
      if(track[bar].used&(1<<bt)){
        chord_label(lab,&track[bar].b[bt]);
        sput(x,16,lab,type_col(track[bar].b[bt].type));
        x+=strlen(lab)+1;
      }
    }
  }
  sfill(2,17,36,0x20,C_LGN);
  sput(2,17,"RETURN=EDIT CRSR=MOVE",C_GRY);
  sfill(2,18,36,0x20,C_LGN);
  sput(2,18,"?=KEYS V=VOICE Y=CAT U=STY",C_GRY);
}



/* ---------- INSTRUMENTS screen (key V) ---------- */
static void draw_voice(void){
  unsigned char i;
  clr_screenarea(); draw_tabs();
  sput(2,4,"VOICES",C_LGN);
  sfill(1,5,38,0x40,C_DGY);
  for(i=0;i<10;++i){
    unsigned char y=(unsigned char)(6+i);
    sfill(2,y,30,0x20,C_LGN);
    if(i==vsel) sputr(2,y,part_tag[i],C_LGN); else sput(2,y,part_tag[i],C_GRN);
    sput(6,y,(vpick[i]==0xFF)?"DEFAULT":PNAME_OF(vpick[i]),C_LGN);
  }
  sfill(1,16,38,0x40,C_DGY);
  sput(2,17,"CRSR=PART L/R=SOUND",C_GRY);
  sput(2,18,"S=SAVE DEL=DEF STOP=BACK",C_GRY);
}
static void voice_keys(unsigned char k){
  unsigned char cat=part_cat[vsel],i,cur;
  if(k==0x53){                                  /* S = save to this style */
    sfill(2,18,34,0x20,C_LGN);
    if(save_vox()) sput(2,18,"SAVED",C_LGN);
    else           sput(2,18,"FAILED",C_LRD);
    return;
  }
  if(k==0x11){ if(vsel<9)++vsel; draw_voice(); return; }
  if(k==0x91){ if(vsel)--vsel; draw_voice(); return; }
  if(k==0x14){
    vpick[vsel]=0xFF; vov_set&=~(1U<<vsel);
    if(part_voice[vsel]!=0xFF) sid_voice(part_v[vsel][0],vsel);
    draw_voice(); return;
  }
  if(k!=0x1D && k!=0x9D) return;
  cur=vpick[vsel];
  if(cur==0xFF){ for(i=0;i<NPRESET;++i) if(PCAT_OF(i)==cat){ cur=i; break; } }
  else {
    i=cur;
    do{ if(k==0x1D) i=(unsigned char)((i+1)%NPRESET); else i=(unsigned char)(i?i-1:NPRESET-1); }
    while(PCAT_OF(i)!=cat && i!=cur);
    cur=i;
  }
  if(cur>=NPRESET) return;
  vpick[vsel]=cur;
  vov[vsel][0]=PWAVE_OF(cur); vov[vsel][1]=PAD_OF(cur);
  vov[vsel][2]=PSR_OF(cur);   vov[vsel][3]=PPW_OF(cur);
  vov_set|=(1U<<vsel);
  if(part_voice[vsel]!=0xFF) sid_voice(part_v[vsel][0],vsel);
  draw_voice();
}

/* ---------- KEY REFERENCE (key ?) ---------- */
static const char HLP[7][25]={
 "SPACE PLAY  1-0 MUTE",
 "F1 F3 F5 F7 SEC ABCD",
 "I INTRO E END ,. FILL",
 "Y CAT  U STYLE  V VOICE",
 "L LOCK D DICE B BPM",
 "W SAVE M MIDI Z UNDO",
 "P PAT S SONG G SETUP"};
static void draw_help(void){
  unsigned char i;
  clr_screenarea();
  sput(2,3,"KEY REFERENCE",C_LGN);
  sfill(1,4,38,0x40,C_DGY);
  for(i=0;i<7;++i) sput(2,(unsigned char)(5+i),HLP[i],C_LGN);
  sput(2,13,"ANY KEY=BACK",C_GRY);
}
/* ---------- entry line editor ---------- */
static unsigned char input_line(unsigned char x,unsigned char y,char*buf,unsigned char maxlen,unsigned char digitsonly){
  unsigned char len=strlen(buf); unsigned char k;
  for(;;){
    sfill(x,y,maxlen+1,0x20,C_LGN);
    sput(x,y,buf,C_LGN);
    SCRN[(unsigned int)y*40+x+len]=0xA0; CRAM[(unsigned int)y*40+x+len]=C_LGN;
    k=getkey();
    if(k==0x0D) return 0;
    if(k==0x03||k==0x5F) return 1; /* RUN/STOP cancel */
    if(k==0x14){ if(len) buf[--len]=0; continue; } /* DEL */
    if(len<maxlen){
      if(digitsonly){ if(k<0x30||k>0x39) continue; }
      else if(!((k>=0x41&&k<=0x5A)||(k>=0x30&&k<=0x39)||k==0x20||k==0x23||k==0x2F||k==0x2E||k==0x2D)) continue;
      buf[len++]=k; buf[len]=0;
    }
  }
}
static void edit_bar(void){
  unsigned char bar=cy*4+cx; unsigned char beat=0; unsigned char k;
  char buf[10]; Chd tmp; Bar work;
  memcpy(&work,&track[bar],sizeof(Bar));
  /* per-beat editor: cursor L/R across the 4 beats, type to set, DEL clears */
  for(;;){
    /* redraw detail line showing all 4 beats, active one reversed */
    unsigned char x=2, i; char lab[10];
    sfill(2,16,36,0x20,C_LGN);
    sput(2,16,"EDIT:",C_GRN); x=8;
    for(i=0;i<4;++i){
      if(work.used&(1<<i)){ chord_label(lab,&work.b[i]); }
      else { lab[0]='-'; lab[1]=0; }
      if(i==beat) sputr(x,16,lab,type_col( (work.used&(1<<i))?work.b[i].type:0 ));
      else sput(x,16,lab,(work.used&(1<<i))?type_col(work.b[i].type):C_DGY);
      x+=strlen(lab)+1;
    }
    sfill(2,17,36,0x20,C_LGN);
    sput(2,17,"CRSR=BEAT  TYPE+RET=SET",C_GRY);
    sfill(2,18,36,0x20,C_LGN);
    sput(2,18,"DEL=CLR BEAT  RUN/STOP=DONE",C_GRY);
    k=getkey();
    if(k==0x03){ break; }                 /* RUN/STOP: finish */
    else if(k==0x1D){ if(beat<3)++beat; } /* right */
    else if(k==0x9D){ if(beat)--beat; }   /* left */
    else if(k==0x14){                     /* DEL: clear this beat (beat1 stays) */
      if(beat>0){ work.used&=~(1<<beat); }
    }
    else if((k>=0x41&&k<=0x47)){          /* A-G: start typing a chord for this beat */
      buf[0]=k; buf[1]=0;
      sfill(2,17,36,0x20,C_LGN);
      sput(2,17,"CHORD>",C_GRN);
      if(!input_line(9,17,buf,9,0)){
        if(!parse_chord(buf,&tmp)){
          work.b[beat]=tmp; work.used|=(1<<beat);
        } else {
          sput(2,18,"?BIAB SYNTAX",C_LRD); k=getkey();
        }
      }
    }
  }
  if(!(work.used&1)){ work.used|=1; work.b[0].root=0; work.b[0].type=T_MAJ; work.b[0].bass=NOROOT; }
  undo_bar=track[bar]; undo_idx=bar;
  track[bar]=work;
  if(bar>=nbars) nbars=bar+1;
  draw_grid();
}
/* ============================================================
   engine: event stream reading + resolution
   ============================================================ */

/* ============================================================
   STYLE LOADER - one file per style on the USB drive
   Uses only operations already proven on this machine: change dir,
   open, read, close. No seeking, no banking.
   ============================================================ */

static void read_into(unsigned char*dst,unsigned int cap,unsigned int*outlen){
  unsigned int got=0; int n,q;
  uii_read_file(0);
  while(uii_isdataavailable()){
    n=uii_readdata(); uii_accept();
    for(q=0;q<n;++q){ if(got<cap) dst[got++]=uii_data[q]; }
  }
  uii_close_file();
  *outlen=got;
}
/* Find <usb>/QY64/STYLES and read the family index once at boot. */
static unsigned char set_base(const char*root){
  unsigned char i=0;
  while(root[i] && i<12){ basepath[i]=root[i]; ++i; }
  basepath[i++]='/'; basepath[i++]='Q'; basepath[i++]='Y'; basepath[i++]='6'; basepath[i++]='4';
  basepath[i++]='/'; basepath[i++]='S'; basepath[i++]='T'; basepath[i++]='Y';
  basepath[i++]='L'; basepath[i++]='E'; basepath[i++]='S'; basepath[i]=0;
  cdir(basepath);
  return uii_success();
}
static unsigned char load_index(void){
  unsigned char*buf=styfile;
  unsigned int len=0,o; unsigned char i,j;
  if(!uci_ok) return 0;
  if(!set_base("/USB2") && !set_base("/USB1") && !set_base("/USB0") && !set_base("/SD")) return 0;
  openf(0x01,"INDEX.DAT");
  if(!uii_success()) return 0;
  read_into(buf,600,&len);
  if(len<24) return 0;
  nfam=buf[0]; if(nfam>24) nfam=24;
  for(i=0;i<nfam;++i){
    o=1+(unsigned int)i*23;
    for(j=0;j<8;++j) famdir[i][j]=buf[o+j];
    famdir[i][8]=0;
    for(j=7;j&&famdir[i][j]==0x20;--j) famdir[i][j]=0;
    famsubs[i]=buf[o+8];
  }
  return 1;
}
static void load_style(unsigned char fam,unsigned char sub){
  char path[36]; char fn[8]; unsigned int len=0,i=0,j,q;
  sty_ok=0;
  if(!uci_ok||!nfam) return;
  while(basepath[i]){ path[i]=basepath[i]; ++i; }
  path[i++]='/';
  for(j=0;famdir[fam][j];++j) path[i++]=famdir[fam][j];
  path[i]=0;
  cdir(path);
  if(!uii_success()) return;
  fn[0]='0'+(sub/10); fn[1]='0'+(sub%10);
  fn[2]='.'; fn[3]='D'; fn[4]='A'; fn[5]='T'; fn[6]=0;
  openf(0x01,fn);
  if(!uii_success()) return;
  read_into(styfile,sizeof(styfile),&len);
  if(len>371) sty_ok=1;
  /* If this style has a saved sound set (nn.VOX beside nn.DAT), overlay it on
     top of the factory voices. 40 bytes: wave/ad/sr/pw for each of ten parts. */
  if(!uci_ok||!nfam) return;
  q=0; while(basepath[q]){ path[q]=basepath[q]; ++q; }
  path[q++]='/';
  for(j=0;famdir[fam][j];++j) path[q++]=famdir[fam][j];
  path[q]=0;
  cdir(path);
  fn[0]='0'+(sub/10); fn[1]='0'+(sub%10);
  fn[2]='.'; fn[3]='V'; fn[4]='O'; fn[5]='X'; fn[6]=0;
  openf(0x01,fn);
  if(uii_success()){
    unsigned char*vb=(unsigned char*)patbuf;   /* scratch - no pattern in flight here */
    unsigned int vl=0;
    read_into(vb,48,&vl);
    if(vl>=40){ unsigned char q; for(q=0;q<40;++q) styfile[70+q]=vb[q]; }
  }
}
/* Write the sounds you are hearing now into this style's .VOX file. */
static unsigned char save_vox(void){
  unsigned char*vb=(unsigned char*)patbuf;      /* scratch */
  char path[36]; char fn[8]; unsigned char p2,i=0,j;
  if(!uci_ok||!nfam) return 0;
  for(p2=0;p2<10;++p2){
    vb[p2*4+0]=PWAVE(p2); vb[p2*4+1]=PAD(p2);
    vb[p2*4+2]=PSR(p2);   vb[p2*4+3]=PPW(p2);
  }
  while(basepath[i]){ path[i]=basepath[i]; ++i; }
  path[i++]='/';
  for(j=0;famdir[cur_fam][j];++j) path[i++]=famdir[cur_fam][j];
  path[i]=0;
  cdir(path);
  if(!uii_success()) return 0;
  fn[0]='0'+(cur_fsub/10); fn[1]='0'+(cur_fsub%10);
  fn[2]='.'; fn[3]='V'; fn[4]='O'; fn[5]='X'; fn[6]=0;
  delf(fn);
  openf(0x06,fn);
  if(!uii_success()) return 0;
  uii_write_file(vb,40);
  uii_close_file();
  { unsigned char q; for(q=0;q<40;++q) styfile[70+q]=vb[q]; }
  vov_set=0; memset(vpick,0xFF,sizeof(vpick));   /* they are the style's own sounds now */
  return 1;
}
/* accessors */
static const unsigned char* sec_events(unsigned char sub,unsigned char sec,unsigned char part){
  unsigned int i;
  (void)sub;
  i=((unsigned int)sec*10+part)*2;
  return STYEV + ((unsigned int)STYOFF[i] | ((unsigned int)STYOFF[i+1]<<8));
}
static unsigned char sec_nbars(unsigned char sub,unsigned char sec){
  (void)sub; return STYMETA[34+sec];
}
static unsigned char resolve_note(Chd*c,unsigned char packed){
  unsigned char tk=packed>>3; signed char oc=(signed char)(packed&7)-2;
  unsigned char semi=tok_semi[c->type][tk];
  int n=48+c->root+semi+oc*12;
  if(c->root>6) n-=12; /* high-key rule */
  if(n<24) n+=12; if(n>96) n-=12;
  return (unsigned char)n;
}
static unsigned char resolve_bass(Chd*c,unsigned char packed){
  unsigned char tk=packed>>3; signed char oc=(signed char)(packed&7)-2;
  unsigned char pc = (c->bass!=NOROOT && tk==0)? c->bass : (c->root+tok_semi[c->type][tk])%12;
  int n=36+pc+oc*12;
  if(pc>6) n-=12;
  if(n<24) n+=12;
  return (unsigned char)n;
}


/* ---------- variation engine (ported from Phrase Station) ---------- */
static unsigned long vseed=1;
static unsigned long h32(unsigned long a){
  a=a&0xFFFFFFFF;
  a=(a^(a>>16)); a=(a*2246822507UL)&0xFFFFFFFF;
  a=(a^(a>>13)); a=(a*3266489909UL)&0xFFFFFFFF;
  a=(a^(a>>16))&0xFFFFFFFF;
  return a;
}
static unsigned long hn4(unsigned long a,unsigned long b,unsigned long c,unsigned long d){
  unsigned long x=2166136261UL;
  x=h32(x^(((a+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  x=h32(x^(((b+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  x=h32(x^(((c+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  x=h32(x^(((d+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  return x;
}
/* FNV-ish combine of up to 5 args (enough for our uses) */
static unsigned long hn5(unsigned long a,unsigned long b,unsigned long c,unsigned long d,unsigned long e){
  unsigned long x=2166136261UL;
  x=h32(x^(((a+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  x=h32(x^(((b+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  x=h32(x^(((c+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  x=h32(x^(((d+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  x=h32(x^(((e+0x9e3779b9UL)*0x85ebca6bUL)&0xFFFFFFFF));
  return x;
}
/* velocity humanization: +/- up to 6/140, deterministic per (seed,sub,sec,part,t,bar) */
static unsigned char humV(unsigned char v,unsigned char sub,unsigned char sec,unsigned char part,unsigned char t,unsigned char bar){
  long j=(long)(hn4(vseed,(unsigned long)cur_fam*16+cur_fsub,(unsigned long)sec*512+part*32+t,bar)%13)-6;  /* -6..+6 */
  int vv=(int)v + (int)((j*127L)/140L);
  if(vv<8)vv=8; if(vv>127)vv=127;
  return (unsigned char)vv;
}
/* pick a drum turn for this style/sub at this bar-group; NULL if none */
/* Turn pointers for bars 3,7,11,...,31 are resolved ONCE (at play/dice/style change)
   so playback never runs the 32-bit hash. This is what removes the stutter: the C64
   does all the "thinking" before a note sounds. */
static const unsigned char* turn_cache[8];
static const unsigned char* pickTurn(unsigned char sub,unsigned char bar){
  unsigned char cnt=STYTURN[0];
  if(!cnt) return 0;
  { unsigned char idx=(unsigned char)(hn4(vseed,(unsigned long)cur_fam*16+cur_fsub,97,bar/4)%cnt);
    return STYTURN+1+(unsigned int)idx*25; }
}
static void rebuild_turns(void){
  unsigned char g;
  for(g=0;g<8;++g) turn_cache[g]=pickTurn(cur_sub,(unsigned char)(g*4+3));
}
/* ---------- SID live driver: DUAL CHIP, SIX VOICES ---------- */
/* ARM2SID gives us SID1 at $D400 and SID2 at $D420 = 6 independent voices. */
#define SIDA ((unsigned char*)0xD400)
#define SIDB ((unsigned char*)0xD420)
static unsigned char v_ctrl[6], v_off[6];

/* per-part voice character: waveform, attack/decay, sustain/release */
static const unsigned char pt_wave[10]={0x80,0x20,0x40,0x40,0x20,0x20,0x40,0x40,0x40,0x80};
static const unsigned char pt_ad[10]  ={0x02,0x08,0x00,0x00,0x09,0x08,0x00,0x00,0x00,0x02};
static const unsigned char pt_sr[10]  ={0x00,0x40,0xA0,0xC0,0x80,0x40,0xA0,0x80,0x90,0x00};

static unsigned char* vreg(unsigned char v){
  return (v<3)? (SIDA+(unsigned int)v*7) : (SIDB+(unsigned int)(v-3)*7);
}
static void sid_env(unsigned char v,unsigned char ad,unsigned char sr){
  unsigned char*r=vreg(v); r[5]=ad; r[6]=sr;
}
static void sid_voice(unsigned char v,unsigned char part){   /* apply this part's tone */
  unsigned char*r=vreg(v);
  r[5]=PAD(part); r[6]=PSR(part); r[2]=0x00; r[3]=PPW(part)&0x0F;
}
/* Probe for a second SID at $D420. Voice 3's noise output is readable; with no
   chip present the read floats. Not infallible - Settings key 5 lets you force it. */
static unsigned char detect_sid2(void){
  /* Voice 3 of the second SID: freq at $D42E/$D42F, control at $D432,
     oscillator output readable at $D43B. The old code wrote the wrong
     registers so the oscillator never ran and this always said "no". */
  unsigned char i,hits=0;
  *(unsigned char*)0xD42E=0xFF;
  *(unsigned char*)0xD42F=0xFF;
  *(unsigned char*)0xD432=0x80;      /* noise waveform */
  for(i=0;i<200;++i){ if(*(unsigned char*)0xD43B) ++hits; }
  *(unsigned char*)0xD432=0x00;
  return (hits>8)?1:0;
}
static void sid_init(void){
  unsigned char i;
  memset((void*)0xD400,0,25);
  memset((void*)0xD420,0,25);
  *(SIDA+24)=0x0F; *(SIDB+24)=0x0F;
  for(i=0;i<6;++i){ v_ctrl[i]=0; v_off[i]=0; }
}
static void sid_note(unsigned char v,unsigned char note,unsigned char wave){
  unsigned int f; unsigned char*r;
  if(note<24) note=24;
  if(note>96) note=96;
  f=sid_freq[note-24]; r=vreg(v);
  r[0]=(unsigned char)(f&255); r[1]=(unsigned char)(f>>8);
  r[2]=0x00; r[3]=0x08;                 /* ~50%% pulse width */
  v_ctrl[v]=wave|1; r[4]=v_ctrl[v];
}
static void sid_gateoff(unsigned char v){
  unsigned char*r=vreg(v);
  v_ctrl[v]&=0xFE; r[4]=v_ctrl[v];
}
static void sid_drum_v(unsigned char v,unsigned char cls){
  if(cls==0){ sid_env(v,0x02,0x00); sid_note(v,31,0x10); v_off[v]=2; }
  else if(cls==1){ sid_env(v,0x04,0x00); sid_note(v,70,0x80); v_off[v]=2; }
  else { sid_env(v,0x01,0x00); sid_note(v,90,0x80); v_off[v]=1; }
}
/* How much is this part actually doing in this section? */
static unsigned int part_activity(unsigned char sub,unsigned char sec,unsigned char part){
  const unsigned char*p=sec_events(sub,sec,part);
  unsigned int n=0; unsigned char t;
  while((t=*p)!=0xFF){ ++n; p += (part==P_DR||part==P_AX)? 3 : 4+p[3]; }
  return n;
}
/* Widest chord this part plays here - tells us how many voices it could use. */
static unsigned char part_maxnotes(unsigned char sub,unsigned char sec,unsigned char part){
  const unsigned char*p=sec_events(sub,sec,part);
  unsigned char t,mx=1;
  if(part==P_DR||part==P_AX) return 1;
  while((t=*p)!=0xFF){ if(p[3]>mx)mx=p[3]; p+=4+p[3]; }
  if(mx>3)mx=3;
  return mx;
}
/* Musical role weight. Raw event count alone is a poor guide: a generic 16th-note
   filler has the MOST events but the least character, while a 2-event pad carries the
   entire harmony. Role decides first, activity breaks ties - and a part with zero
   events still never takes a voice, so percussion-free styles hand those voices to
   whatever is actually playing. */
/*                                     DR BS CH PD LD SB RG AR CM AX */
unsigned char part_v[10][3];    /* voices owned by each part */
unsigned char part_nv[10];      /* how many it owns */

static void allocate_voices(void){
  unsigned int act[10],score[10]; unsigned char poly[10]; unsigned char i,v;
  for(i=0;i<10;++i){
    act[i]=part_activity(cur_sub,cur_sec,i);
    poly[i]=act[i]?part_maxnotes(cur_sub,cur_sec,i):1;
    part_nv[i]=0;
    part_voice[i]=0xFF;      /* nothing owns a voice until it is handed one */
  }
  /* ACTIVITY DECIDES. What a style actually foregrounds is what gets heard - an
     arp-heavy style should surface its arp; a chord-heavy style should surface
     its chords. Two genuine exceptions, both requested explicitly and kept as
     small nudges rather than a dominant bias:
       - the low end is guaranteed a voice whenever it plays anything at all
         (sub-bass inherits bass priority when the dedicated bass part is silent)
       - aux percussion rides alongside the main kit whenever both are active,
         since it is always sparse in raw event count but is meant to be heard
     Everything else is pure "whoever is busiest wins". */
  for(i=0;i<10;++i){
    unsigned int bonus=0;
    if(i==P_BS || (i==P_SB && act[P_BS]==0)) bonus=2000;   /* low end: always in if active */
    if(i==P_AX && act[P_DR]) bonus=1500;                    /* rides with the kit */
    score[i]= act[i]? (act[i]+bonus) : 0;
  }
  for(v=0;v<6;++v) voice_part[v]=0xFF;
  v=0;
  /* pass 1 - one voice each, most musically important first. Capped at five so a
     chordal part can always claim a second voice below and sound like a chord. */
  while(v<nvoices){          /* BREADTH FIRST: fill every voice with a different part */
    unsigned int best=0; unsigned char bi=0xFF;
    for(i=0;i<10;++i){ if(part_nv[i]||!score[i])continue; if(score[i]>best){best=score[i];bi=i;} }
    if(bi==0xFF) break;
    part_v[bi][0]=v; part_nv[bi]=1; voice_part[v]=bi; part_voice[bi]=v;
    sid_voice(v,bi); ++v;
  }
  /* pass 2 - spare voices go to chordal parts so a chord sounds like a chord */
  while(v<nvoices){
    unsigned int best=0; unsigned char bi=0xFF;
    for(i=0;i<10;++i){
      if(!part_nv[i]) continue;
      if(part_nv[i]>=poly[i]) continue;
      if(score[i]>best){ best=score[i]; bi=i; }
    }
    if(bi==0xFF) break;
    part_v[bi][part_nv[bi]++]=v; voice_part[v]=bi;
    sid_voice(v,bi); ++v;
  }
  /* pass 3 - anything still spare goes to the next part with no voice at all */
  while(v<nvoices){
    unsigned int best=0; unsigned char bi=0xFF;
    for(i=0;i<10;++i){ if(part_nv[i]||!score[i])continue; if(score[i]>best){best=score[i];bi=i;} }
    if(bi==0xFF) break;
    part_v[bi][0]=v; part_nv[bi]=1; voice_part[v]=bi; part_voice[bi]=v;
    sid_voice(v,bi); ++v;
  }
}
static unsigned char last_hl_bar=0xFF, last_hl_beat=0;
/* Beat-accurate playback cursor: highlights ONE beat cell at a time.
   Minor chords are already reverse-video, so we use two blue shades:
   light blue washes the plain cells, and the reversed (minor) cells get
   the darker blue so their black glyphs stay readable. */
static void hl_cell(unsigned char bar,unsigned char beat,unsigned char on){
  unsigned int oo;
  if(bar>=32||beat>=4) return;
  oo=(unsigned int)(7+bar/4)*40 + 4+(bar%4)*9 + beat*2;
  if(on){
    unsigned char isrev=(bar<nbars)&&(track[bar].used&(1<<beat))&&(track[bar].b[beat].type==T_MIN);
    unsigned char col=isrev?C_BLU:C_LBL;
    CRAM[oo]=col; CRAM[oo+1]=col;
  } else {
    Bar*B=&track[bar];
    if(bar>=nbars){ CRAM[oo]=C_DGY; CRAM[oo+1]=C_DGY; }
    else if(B->used&(1<<beat)){ unsigned char c2=type_col(B->b[beat].type); CRAM[oo]=c2; CRAM[oo+1]=c2; }
    else { CRAM[oo]=C_DGY; CRAM[oo+1]=C_DGY; }
  }
}
/* one 16th step of live playback (pattern mode) */
static void engine_step(void){
  unsigned char sbars=sec_nbars(cur_sub,cur_sec);
  unsigned char lstep=(playbar%sbars)*16 + step;
  const unsigned char*p; unsigned char t;
  Chd*ch=bar_at(playbar, step/4);
  /* move the cursor to the beat we are ABOUT to play (no lag) */
  if(scrn_mode==0 && (step&3)==0){
    hl_cell(last_hl_bar,last_hl_beat,0);
    hl_cell(playbar,step>>2,1);
    last_hl_bar=playbar; last_hl_beat=step>>2;
  }
  led_decay();
  /* per-voice note-off countdowns */
  { unsigned char v;
    for(v=0;v<6;++v){ if(v_off[v] && !--v_off[v]) sid_gateoff(v); } }
  /* play every part that owns a voice */
  { unsigned char pi,v,muted;
  for(pi=0;pi<10;++pi){
    v=part_voice[pi];
    if(v==0xFF) continue;                       /* no voice - silent this section */
    muted = (pi<8)? ((mutes>>pi)&1) : ((mutes2>>(pi-8))&1);
    if(muted) continue;
    if(pi==P_DR||pi==P_AX){
      p=sec_events(cur_sub,cur_sec,pi);
      while((t=*p)!=0xFF){
        if(t==lstep){ sid_drum_v(v,drum_cls[p[1]]); led_hit(pi); }
        p+=3;
      }
      /* fills layer ON TOP of the groove (web behaviour), from the precomputed cache */
      if(pi==P_DR && (cur_sec==1||cur_sec==2||cur_sec==3) && (playbar&3)==3){
        const unsigned char*trn=turn_cache[playbar>>2];
        if(trn && *trn!=0xFF){
          while((t=*trn)!=0xFF){
            if(t==step){ sid_drum_v(v,drum_cls[trn[1]]); led_hit(pi); }
            trn+=3;
          }
        }
      }
    } else {
      p=sec_events(cur_sub,cur_sec,pi);
      while((t=*p)!=0xFF){
        if(t==lstep){
          unsigned char n=p[3],i2,nv=part_nv[pi],vv;
          if(n>nv) n=nv;               /* play as much of the chord as we have voices for */
          for(i2=0;i2<n;++i2){
            vv=part_v[pi][i2];
            sid_voice(vv,pi);
            sid_note(vv,(pi==P_BS||pi==P_SB)?resolve_bass(ch,p[4+i2]):resolve_note(ch,p[4+i2]),PWAVE(pi));
            v_off[vv]=p[1];
          }
          led_hit(pi);
        }
        p+=4+p[3];
      }
    }
  } }
  /* advance */
  ++step;
  if(step==16){
    step=0;
    ++playbar;
    if(playbar>=nbars) playbar=0;
    if(fill_return!=0xFF){
      cur_sec=fill_return; fill_return=0xFF;
      allocate_voices(); if(scrn_mode==0) draw_leds();
    }
    if(queued_sec!=0xFF){
      if(queued_sec==5||queued_sec==6){ fill_return=cur_sec; }
      cur_sec=queued_sec; queued_sec=0xFF;
      allocate_voices();                        /* the six may differ per section */
      if(scrn_mode==0) draw_leds();             /* ...so refresh the labels too */
    }
    draw_status();
  }
}
static void set_tempo(unsigned char b){
  bpm=b;
  /* ticks(60Hz) per 16th, 8.8 fixed: 60*60*256/(bpm*4) */
  tick_per_step=(unsigned int)(921600UL/((unsigned int)bpm*4));
}
static void start_stop(void){
  if(playing){
    playing=0; sid_init();
    if(last_hl_bar!=0xFF && scrn_mode==0){ hl_cell(last_hl_bar,last_hl_beat,0); last_hl_bar=0xFF; }
  } else {
    playing=1; playbar=0; step=0;
    last_hl_bar=0xFF;
    rebuild_turns();          /* all turn decisions made BEFORE the first note */
    allocate_voices(); draw_leds();
    sid_init(); set_tempo(bpm);
    /* Start the clock only AFTER the setup work above. Otherwise the time spent
       preparing gets treated as elapsed musical time and the engine fires a burst
       of catch-up steps - that "two beats at once" moment on the first play. */
    /* Give the machine one silent beat to settle. Loading a style, choosing the
       fills and allocating voices all happen before this point; without the pause
       any leftover work lands on top of the first notes. */
    { unsigned char j0=JIFFY, want=(unsigned char)(3600UL/(bpm?bpm:120));
      if(want<12) want=12; if(want>60) want=60;
      while((unsigned char)(JIFFY-j0)<want) ; }
    tick_acc=tick_per_step;   /* downbeat lands on the very next tick */
    lastj=JIFFY;
  }
  draw_status();
}


/* try the three USB mount names the Ultimate may use */


/* cc65 stores our string literals as PETSCII-shifted bytes (A-Z = 0xC1-0xDA).
   The Ultimate's DOS expects plain ASCII (A-Z = 0x41-0x5A). Convert on the way out. */
static char pathbuf[40];
static char* asc(const char*s){
  unsigned char i=0;
  while(s[i] && i<39){
    unsigned char c=(unsigned char)s[i];
    if(c>=0xC1&&c<=0xDA) c-=0x80;        /* shifted letter -> ascii */
    else if(c>=0x61&&c<=0x7A) c-=0x20;   /* lower -> upper (just in case) */
    pathbuf[i]=c; ++i;
  }
  pathbuf[i]=0;
  return pathbuf;
}
static void cdir(const char*s){ uii_change_dir(asc(s)); }
static void openf(unsigned char attr,const char*s){ uii_open_file(attr,asc(s)); }
static void delf(const char*s){ uii_delete_file(asc(s)); }
static unsigned char usb_cd(void){
  /* KNOWN good on Jason's machine: uppercase /USB2 (from the Ultimate's own browser). */
  cdir("/USB2"); if(uii_success()) return 1;
  cdir("/USB1"); if(uii_success()) return 1;
  cdir("/USB0"); if(uii_success()) return 1;
  cdir("/USB3"); if(uii_success()) return 1;
  cdir("/SD");   if(uii_success()) return 1;
  cdir("/Usb2"); if(uii_success()) return 1;
  uii_get_path();          if(uii_success()) return 1;
  return 0;
}
/* ============================================================
   MIDI export
   ============================================================ */
#define TRKBUF_SZ 1600
static unsigned char trkbuf[TRKBUF_SZ]; static unsigned int trklen;
#define EVMAX 420
static unsigned int ev_tick[EVMAX]; static unsigned char ev_note[EVMAX],ev_vel[EVMAX];
static unsigned int nev;
static unsigned char midi_err=0;

static void tw(unsigned char b){ if(trklen<TRKBUF_SZ) trkbuf[trklen++]=b; else midi_err=1; }
static void twvlq(unsigned long v){
  unsigned char st[4]; unsigned char n=0;
  do { st[n++]=v&0x7F; v>>=7; } while(v);
  while(n>1){ tw(st[--n]|0x80); }
  tw(st[0]);
}
static void ev_add(unsigned int tick,unsigned char note,unsigned char vel){
  unsigned int i,j;
  if(nev>=EVMAX){ midi_err=1; return; }
  for(i=0;i<nev && ev_tick[i]<=tick;++i);
  for(j=nev;j>i;--j){ ev_tick[j]=ev_tick[j-1]; ev_note[j]=ev_note[j-1]; ev_vel[j]=ev_vel[j-1]; }
  ev_tick[i]=tick; ev_note[i]=note; ev_vel[i]=vel; ++nev;
}
/* render one part of one pattern-slot into ev list; base=start tick */
static void render_part(Pat*pt,unsigned char part,unsigned long base,unsigned char do_fill){
  unsigned char bar,bt; const unsigned char*p; unsigned char t;
  unsigned char sec, sbars;
  for(bar=0;bar<pt->bars;++bar){
    sec = (do_fill && bar==pt->bars-1)? 6 /*fillB*/ : pt->section;
    sbars=sec_nbars(pt->sub,sec);
    /* turn injection: on DR, in sections A/B/C, at bar%4==3, replace the drum
       line for that bar with the chosen turn fill (matches web engine) */
    if(part==P_DR && (sec==1||sec==2||sec==3) && (bar%4)==3){
      const unsigned char*trn=pickTurn(pt->sub,bar);
      if(trn && *trn!=0xFF){
        unsigned int tbase=(unsigned int)bar*384;
        while((t=*trn)!=0xFF){
          ev_add(tbase+(unsigned int)t*24, drum_gm[trn[1]], humV(trn[2],pt->sub,sec,part,t,bar));
          ev_add(tbase+(unsigned int)t*24+12, drum_gm[trn[1]], 0);
          trn+=3;
        }
      }
    }
    p=sec_events(pt->sub,sec,part);
    while((t=*p)!=0xFF){
      unsigned char ebar=t/16, estep=t%16;
      if(ebar==(bar%sbars)){
        unsigned int tick=(unsigned int)bar*384 + (unsigned int)estep*24;
        Chd*c;
        Bar*B=&patbuf[bar]; unsigned char bi2; Chd*cc=&B->b[0];
        for(bi2=estep/4+1;bi2;--bi2){ if(B->used&(1<<(bi2-1))){ cc=&B->b[bi2-1]; break; } }
        c=cc;
        if(part==P_DR||part==P_AX){
          ev_add(tick,drum_gm[p[1]],humV(p[2],pt->sub,sec,part,estep,bar));
          ev_add(tick+12,drum_gm[p[1]],0);
          p+=3; continue;
        } else {
          unsigned char n=p[3],i2; unsigned int off=tick+(unsigned int)p[1]*24;
          unsigned char hv=humV(p[2],pt->sub,sec,part,estep,bar);
          for(i2=0;i2<n;++i2){
            unsigned char note=(part==P_BS||part==P_SB)?resolve_bass(c,p[4+i2]):resolve_note(c,p[4+i2]);
            ev_add(tick,note,hv);
            ev_add(off,note,0);
          }
          p+=4+n; continue;
        }
      }
      p+= (part==P_DR||part==P_AX)? 3 : 4+p[3];
    }
  }
  (void)base;
}
/* write one track: meta channel events from ev list */
static const char* const trk_name[10]={
  "DRUMS","BASS","CHORD","PAD","LEAD","SUBBASS","RHYTHM","ARP","COUNTER","AUXPERC"};
static void tw_trackname(unsigned char part){
  const char*s=trk_name[part]; unsigned char n=0,i;
  while(s[n]) ++n;
  twvlq(0); tw(0xFF); tw(0x03); tw(n);   /* meta: sequence/track name */
  for(i=0;i<n;++i){
    unsigned char c=(unsigned char)s[i];
    if(c>=0xC1&&c<=0xDA) c-=0x80;        /* PETSCII literal -> ASCII */
    tw(c);
  }
}
static void write_track_events(unsigned char chan){
  unsigned int i; unsigned long last=0;
  for(i=0;i<nev;++i){
    twvlq(ev_tick[i]-last); last=ev_tick[i];
    tw(0x90|chan); tw(ev_note[i]); tw(ev_vel[i]);
  }
  twvlq(0); tw(0xFF); tw(0x2F); tw(0x00);
}
static void file_w(const unsigned char*d,unsigned int n){
  unsigned int i=0;
  while(i<n){
    unsigned int c=n-i; if(c>128)c=128;
    uii_write_file((unsigned char*)(d+i),c);
    i+=c;
  }
}
static unsigned char export_midi(unsigned char whole_song,unsigned char via_uci,const char*outname,unsigned char ebars){
  static const unsigned char hdr[14]={0x4D,0x54,0x68,0x64,0,0,0,6,0,1,0,11,0,96};
  unsigned char part,si; unsigned long base;
  unsigned char nslots; unsigned char slots_local[NSONG];
  static Pat cur;
  char fname[24];
  midi_err=0;
  if(whole_song){
    if(!nsong) return 1;
    nslots=nsong; memcpy(slots_local,song,nsong);
  } else {
    /* wrap current workspace as a temp pattern */
    cur.bars=ebars?ebars:nbars; cur.sub=cur_sub; cur.section=cur_sec; cur.bpm=bpm; cur.used=1;
    nslots=1;
  }
  { unsigned char i=0,c;
    /* CRITICAL: the typed name arrives as PETSCII; convert each char to ASCII
       or the filename on disk is garbage and FTP hides it (invalid UTF-8). */
    while(outname[i]&&i<16){
      c=(unsigned char)outname[i];
      if(c>=0xC1&&c<=0xDA) c-=0x80;      /* shifted letter -> ascii upper */
      else if(c>=0x61&&c<=0x7A) c-=0x20; /* lower -> upper */
      fname[i]=c; ++i;
    }
    /* .MID suffix as raw ASCII bytes, not compiler literals */
    fname[i++]=0x2E; fname[i++]=0x4D; fname[i++]=0x49; fname[i++]=0x44;
    fname[i]=0; }
  if(via_uci){
    usb_cd();
    delf(fname);            /* remove old file so re-export never collides */
    openf(0x06,fname);
    if(!uii_success()) return 2;
    file_w(hdr,14);
  } else {
    /* KERNAL fallback: drive 8 SEQ - Build 1 minimal: unsupported msg */
    return 3;
  }
  /* track 0: tempo map */
  trklen=0;
  {
    unsigned long us; unsigned char i;
    for(i=0;i<nslots;++i){
      Pat*pt= whole_song? &lib[slots_local[i]] : &cur;
      us=60000000UL/pt->bpm;
      twvlq(i? ( (unsigned long)lib[slots_local[i-1]].bars*384 ):0);
      tw(0xFF); tw(0x51); tw(3); tw((us>>16)&255); tw((us>>8)&255); tw(us&255);
    }
    twvlq(0); tw(0xFF); tw(0x2F); tw(0);
  }
  {
    unsigned char lh[8]={0x4D,0x54,0x72,0x6B,0,0,0,0};
    lh[6]=(trklen>>8)&255; lh[7]=trklen&255;
    file_w(lh,8); file_w(trkbuf,trklen);
  }
  /* 10 part tracks */
  for(part=0;part<10;++part){
    nev=0; base=0;
    for(si=0;si<nslots;++si){
      Pat*pt= whole_song? &lib[slots_local[si]] : &cur;
      unsigned char dof = whole_song && (si<nslots-1);
      unsigned int startn=nev;
      if(whole_song) pat_load(slots_local[si]); else memcpy(patbuf,track,sizeof(track));
      render_part(pt,part,0,dof);
      { unsigned int k; for(k=startn;k<nev;++k) ev_tick[k]+= (unsigned int)base; }
      base+= (unsigned long)pt->bars*384;
      if(midi_err) break;
    }
    trklen=0;
    tw_trackname(part);
    write_track_events(part_midi_ch[part]);
    {
      unsigned char lh[8]={0x4D,0x54,0x72,0x6B,0,0,0,0};
      lh[6]=(trklen>>8)&255; lh[7]=trklen&255;
      file_w(lh,8); file_w(trkbuf,trklen);
    }
    /* progress dot */
    SCRN[13*40+4+part*3]=0x51; CRAM[13*40+4+part*3]=C_LGN;
  }
  uii_close_file();
  return midi_err? 4:0;
}

/* ============================================================
   library / song persistence (UCI)
   ============================================================ */
static void lib_save(void){
  if(!uci_ok) return;
  usb_cd();
  delf("PHRASE64.LIB");
  openf(0x06,"PHRASE64.LIB");
  if(!uii_success()) return;
  file_w((unsigned char*)lib,sizeof(lib));
  file_w((unsigned char*)song,sizeof(song));
  file_w(&nsong,1);
  uii_close_file();
}
static void lib_load(void){
  unsigned int got=0; unsigned int want=sizeof(lib)+sizeof(song)+1;
  unsigned char*dst=(unsigned char*)lib;
  if(!uci_ok) return;
  usb_cd();
  openf(0x01,"PHRASE64.LIB");
  if(!uii_success()) return;
  while(got<want){
    uii_read_file(128);
    if(!uii_success()) break;
    /* uii_data holds the bytes read; length is in uii_data? use success chunks of 128 */
    memcpy(dst+got,uii_data+4,128);
    got+=128;
  }
  uii_close_file();
  memcpy((unsigned char*)song,(unsigned char*)lib+sizeof(lib),sizeof(song));
  nsong=*((unsigned char*)lib+sizeof(lib)+sizeof(song));
  if(nsong>NSONG) nsong=0;
}

/* ---------- save dialog ---------- */
static void save_dialog(void){
  char nm[NAMELEN+1]; char bb[4]; unsigned char slot,i;
  if(!reu_ok){
    sfill(2,18,36,0x20,C_LGN);
    sput(2,18,"NO REU - NO SAVE",C_LRD);
    return;
  }
  clr_screenarea(); draw_tabs();
  sput(4,6,"SAVE PATTERN",C_LGN);
  sput(4,8,"NAME>",C_GRN);
  nm[0]=0;
  if(input_line(10,8,nm,NAMELEN,0)) { draw_grid(); return; }
  if(!nm[0]) { draw_grid(); return; }
  sput(4,10,"BARS>",C_GRN);
  num2(bb,nbars); 
  if(input_line(10,10,bb,2,1)) { draw_grid(); return; }
  i=atoi(bb); if(i<1)i=1; if(i>MAXBARS)i=MAXBARS;
  slot=0xFF;
  { unsigned char k;
    for(k=0;k<NLIB;++k) if(lib[k].used && !strcmp(lib[k].name,nm)) { slot=k; break; }
    if(slot==0xFF) for(k=0;k<NLIB;++k) if(!lib[k].used){ slot=k; break; }
  }
  if(slot==0xFF){ sput(4,12,"LIBRARY FULL (10)",C_LRD); cgetc(); draw_grid(); return; }
  strcpy(lib[slot].name,nm);
  lib[slot].used=1; lib[slot].sub=cur_sub; lib[slot].section=cur_sec;
  lib[slot].bpm=bpm; lib[slot].bars=i; lib[slot].fam=cur_fam;
  memcpy(patbuf,track,sizeof(track));
  pat_store(slot);
  lib_save();
  sput(4,12,"SAVED SLOT",C_LGN); num2(bb,slot+1); sput(15,12,bb,C_LGN);
  cgetc(); draw_grid();
}

/* ---------- song screen ---------- */
static void draw_song(void){
  unsigned char i; char b2[4];
  clr_screenarea(); draw_tabs();
  sput(2,4,"SONG:",C_GRN); sput(8,4,songname,C_LGN);
  num2(b2,nsong); sput(30,4,b2,C_LGN); sput(33,4,"SLOTS",C_GRN);
  sfill(1,5,38,0x40,C_DGY);
  for(i=0;i<nsong && i<10;++i){
    unsigned char y=6+i; Pat*p=&lib[song[i]];
    char ln[32]; unsigned char n2;
    num2(ln,i+1); ln[2]=' '; strcpy(ln+3,p->name);
    n2=strlen(ln); ln[n2]=' ';
    num2(ln+n2+1,p->bars); strcpy(ln+n2+3,"BR");
    if(i==song_cur) sputr(2,y,ln,C_LGN); else sput(2,y,ln,C_LGN);
    { char sb[4]; num2(sb,p->sub+1); sput(28,y,"ST",C_GRN); sput(31,y,sb,C_GRN); }
  }
  sput(2,6+ (nsong<10?nsong:10),"-END-",C_GRY);
  sput(2,17,"A=ADD X=DEL J/K=MOVE SPC=PLAY",C_GRY);
  sput(2,18,"M=EXPORT SONG  P=PATTERN TAB",C_GRY);
}
static unsigned char pick_pattern(void){
  unsigned char i,n=0,map[NLIB],cur=0,k;
  clr_screenarea(); draw_tabs();
  sput(2,4,"PICK PATTERN:",C_LGN);
  for(i=0;i<NLIB;++i) if(lib[i].used){ map[n++]=i; }
  if(!n){ sput(2,6,"LIBRARY EMPTY - SAVE FIRST",C_LRD); cgetc(); return 0xFF; }
  for(;;){
    for(i=0;i<n;++i){
      if(i==cur) sputr(2,6+i,lib[map[i]].name,C_LGN);
      else { sfill(2,6+i,14,0x20,C_LGN); sput(2,6+i,lib[map[i]].name,C_LGN); }
    }
    k=getkey();
    if(k==0x11&&cur<n-1)++cur;            /* down */
    else if(k==0x91&&cur)--cur;           /* up */
    else if(k==0x0D) return map[cur];
    else if(k==0x03) return 0xFF;
  }
}
static void song_keys(unsigned char k){
  if(k==0x41){
    if(nsong<NSONG){ unsigned char p=pick_pattern(); if(p!=0xFF){ song[nsong++]=p; } }
    draw_song();
  } else if(k==0x58){
    if(nsong){ unsigned char i; for(i=song_cur;i<nsong-1;++i) song[i]=song[i+1]; --nsong; if(song_cur>=nsong&&song_cur)--song_cur; }
    draw_song();
  } else if(k==0x4A){
    if(song_cur<nsong-1){ unsigned char t=song[song_cur]; song[song_cur]=song[song_cur+1]; song[song_cur+1]=t; ++song_cur; draw_song(); }
  } else if(k==0x4B){
    if(song_cur){ unsigned char t=song[song_cur]; song[song_cur]=song[song_cur-1]; song[song_cur-1]=t; --song_cur; draw_song(); }
  } else if(k==0x11){ if(song_cur<nsong-1){++song_cur; draw_song();} }
  else if(k==0x91){ if(song_cur){--song_cur; draw_song();} }
}

/* ---------- export screen ---------- */
static char last_export_name[NAMELEN+1]="";
static void export_screen(unsigned char whole_song){
  unsigned char r; char nm[NAMELEN+1]; char bb[4]; unsigned char eb;
  clr_screenarea(); draw_tabs();
  sput(2,4,"EXPORT MIDI",C_LGN);
  if(!uci_ok){
    sput(2,6,"NO COMMAND INTERFACE (SEE G).",C_LRD);
    sput(2,8,"ANY KEY = BACK",C_GRY); getkey();
    if(scrn_mode==1) draw_song(); else draw_grid();
    return;
  }
  sput(2,6,whole_song?"SONG (ALL SLOTS)":"CURRENT PATTERN",C_GRN);
  /* filename */
  sput(2,8,"NAME>",C_GRN);
  if(last_export_name[0]) strcpy(nm,last_export_name);
  else strcpy(nm, whole_song?"MYSONG":"MYPAT");
  if(input_line(8,8,nm,NAMELEN,0)){ if(scrn_mode==1)draw_song(); else draw_grid(); return; }
  if(!nm[0]){ if(scrn_mode==1)draw_song(); else draw_grid(); return; }
  strcpy(last_export_name,nm);
  /* bar count (pattern only; song uses its slots) */
  eb=0;
  if(!whole_song){
    sput(2,10,"BARS>",C_GRN);
    num2(bb,nbars);
    if(input_line(8,10,bb,2,1)){ if(scrn_mode==1)draw_song(); else draw_grid(); return; }
    eb=atoi(bb); if(eb<1)eb=1; if(eb>nbars)eb=nbars;
  }
  sput(2,12,"DEST: /USB2/",C_GRN); sput(14,12,nm,C_LGN); sput(14+strlen(nm),12,".MID",C_LGN);
  sput(2,13,"RETURN=WRITE  RUN/STOP=CANCEL",C_GRY);
  { unsigned char k=getkey(); if(k!=0x0D){ if(scrn_mode==1)draw_song(); else draw_grid(); return; } }
  sput(2,15,"WRITING 10 TRACKS...",C_GRN);
  r=export_midi(whole_song,1,nm,eb);
  sfill(2,17,36,0x20,C_LGN);
  if(r==0){ sput(2,17,"SAVED /USB2/",C_LGN); sput(14,17,nm,C_LGN); sput(14+strlen(nm),17,".MID",C_LGN);
            sput(2,18,"IN FILEZILLA: REFRESH /USB2",C_YEL); }
  else if(r==1) sput(2,17,"SONG IS EMPTY.",C_LRD);
  else if(r==2) sput(2,17,"OPEN FAILED - TELL CLAUDE",C_LRD);
  else sput(2,17,"TOO LONG - FEWER BARS.",C_LRD);
  if(r!=0) sput(2,19,"ANY KEY = BACK",C_GRY);
  getkey();
  clr_screenarea(); draw_tabs();
  if(scrn_mode==1) draw_song(); else draw_grid();
}

/* ---------- settings / diagnostics ---------- */
static void draw_settings(void){
  clr_screenarea(); draw_tabs();
  sput(2,4,"SETTINGS",C_LGN);
  sput(2,6,"1 SID TEST",C_LGN);
  sput(2,7,"2 UCI ID",C_LGN);
  sput(2,8,"3 USB WRITE",C_LGN);
  sput(2,9,"4 FM POKE",C_LGN);
  sput(2,10,"5 VOICES",C_LGN);
  sput(12,10,(nvoices>3)?"6 (DUAL SID)":"3 (ONE SID)",C_YEL);
  sput(26,10,sid2_seen?"SID2 OK":"SID2 ?",sid2_seen?C_LGN:C_GRY);
  sput(2,11,"UCI:",C_GRN); sput(7,11,uci_ok?"DETECTED":"NOT FOUND",uci_ok?C_LGN:C_LRD);
  sput(2,12,"REU:",C_GRN); sput(7,12,reu_ok?"DETECTED":"NONE",reu_ok?C_LGN:C_LRD);
  sput(2,17,"P=PATTERN  S=SONG",C_GRY);
}
static void show_petscii(unsigned char x,unsigned char y,const char*s,unsigned char col){
  /* print raw bytes as-is (path may contain lowercase petscii) */
  unsigned int o=(unsigned int)y*40+x;
  while(*s){ SCRN[o]=a2s((unsigned char)*s); CRAM[o]=col; ++o; ++s; }
}
static void diag_keys(unsigned char k){
  if(k==0x31){                        /* 1: SID test - three DISTINCT chords */
    unsigned char n,ch;
    sid_init();
    for(ch=0;ch<3;++ch){
      unsigned char root=(ch==0)?48:(ch==1)?53:55;
      sid_note(0,root,0x20);
      sid_note(1,root+4,0x40);
      sid_note(2,root+7,0x10);
      { unsigned char j=JIFFY; while((unsigned char)(JIFFY-j)<35); }
      sid_gateoff(0); sid_gateoff(1); sid_gateoff(2);
      { unsigned char j=JIFFY; while((unsigned char)(JIFFY-j)<10); }
    }
    sid_init();
    sfill(2,13,36,0x20,C_LGN);
    sput(2,13,"3 CHORDS",C_LGN);
  } else if(k==0x32){                 /* 2: UCI identify + PATH */
    sfill(2,13,36,0x20,C_LGN);
    uii_identify();
    if(uii_success()){ uci_ok=1; sput(2,13,"PATH:",C_LGN); }
    else { sput(2,13,"UCI NOT FOUND",C_LRD); return; }
    uii_get_path();
    sfill(2,14,36,0x20,C_LGN);
    if(uii_success()) show_petscii(2,14,uii_data,C_YEL);
    else sput(2,14,"(NO PATH)",C_LRD);
  } else if(k==0x33){                 /* 3: direct write to /USB2 */
    sfill(2,13,36,0x20,C_LGN); sfill(2,14,36,0x20,C_LGN); sfill(2,15,36,0x20,C_LGN);
    cdir("/USB2");
    if(!uii_success()){ sput(2,13,"CHDIR FAILED",C_LRD); return; }
    sput(2,13,"CHDIR OK",C_LGN);
    cdir("/USB2/APPS");
    openf(0x06,"PHRTEST.TXT");
    if(uii_success()){
      uii_write_file((unsigned char*)"PHRASE MACHINE OK",17);
      uii_close_file();
      sput(2,14,"WROTE OK",C_LGN);
    } else {
      sput(2,14,"OPEN FAILED",C_LRD);

      cdir("/USB2");
      openf(0x06,"PHRTEST.TXT");
      if(uii_success()){ uii_write_file((unsigned char*)"OK",2); uii_close_file();
        sput(2,16,"WROTE OK",C_LGN); }
      else sput(2,16,"FAILED",C_LRD);
    }
  } else if(k==0x35){                 /* 5: toggle voice count */
    nvoices=(nvoices>3)?3:6;
    allocate_voices(); draw_leds(); draw_settings();
  }
}
/* ============================================================
   main
   ============================================================ */
static void load_style_defaults(void){
  unsigned char i;
  const unsigned char*dc=STYMETA+2;
  unsigned char n=STYMETA[1];
  memset(track,0,sizeof(track));
  if(n>MAXBARS)n=MAXBARS;
  if(!n){ n=4; }
  for(i=0;i<MAXBARS;++i){
    track[i].b[0].root = (i<n)? dc[i*2]:0;
    track[i].b[0].type = (i<n)? dc[i*2+1]:0;
    track[i].b[0].bass = NOROOT;
    track[i].b[1].bass=NOROOT; track[i].b[2].bass=NOROOT; track[i].b[3].bass=NOROOT;
    track[i].used = (i<n)?1:1;   /* beat-1 always present; higher beats cleared via used mask */
  }
  nbars=n? n:8;
  set_tempo(STYMETA[0]);
}
void main(void){
  unsigned char k;
  *(unsigned char*)0xD018=0x15;   /* uppercase/gfx charset */
  *(unsigned char*)0x0291=0x80;   /* lock case switching   */
  normalize_tables();
  uii_settarget(TARGET_DOS1);
  uii_identify();
  uci_ok=uii_success()?1:0;
  memset(lib,0,sizeof(lib));
  memset(vpick,0xFF,sizeof(vpick));
  nvoices=6;                  /* ARM2SID target: assume dual SID */
  sid2_seen=detect_sid2();    /* advisory only - key 5 overrides */
  reu_ok=reu_detect();
  load_index();
  load_style(0,0);
  load_style_defaults();
  allocate_voices();          /* so the LED strip is truthful before you press play */
  lib_load();
  draw_face();
  draw_leds();
  draw_tabs();
  draw_grid();
  lastj=JIFFY;
  for(;;){
    /* timing */
    if(playing){
      unsigned char j=JIFFY;
      unsigned char d=(unsigned char)(j-lastj);
      if(d>4) d=4;   /* a hiccup must never replay as a flurry of notes */
      if(d){
        lastj=j;
        tick_acc+=(unsigned int)d<<8;
        while(tick_acc>=tick_per_step){
          tick_acc-=tick_per_step;
          engine_step();
        }
      }
    } else lastj=JIFFY;
    if(!kbhit()) continue;
    k=getkey();
    /* SETTINGS screen owns all keys except the P/S tab switches */
    if(scrn_mode==2 && k!=0x50 && k!=0x53){ diag_keys(k); continue; }
    if(scrn_mode==4){ scrn_mode=0; clr_screenarea(); draw_tabs(); draw_grid(); continue; }
    if(k==0x3F){ scrn_mode=4; draw_help(); continue; }        /* ? */
    if(scrn_mode==3){
      if(k==0x03){ scrn_mode=0;
        sfill(0,19,40,0xA0,C_LGY);        /* restore the panel stripe under the screen */
        clr_screenarea(); draw_tabs(); draw_grid(); continue; }
      voice_keys(k); continue;
    }
    if(k==0x56){ scrn_mode=3; vsel=0; draw_voice(); continue; }   /* V */
    /* global keys (numeric codes, encoding-proof) */
    if(k==0x20){
      if(scrn_mode==1 && !nsong){
        sfill(2,17,36,0x20,C_LGN);
        sput(2,17,"ADD PATTERN FIRST",C_LRD);
        continue;
      }
      if(!sty_ok){
        sfill(2,17,36,0x20,C_LGN);
        sput(2,17,"NO STYLE - SEE G",C_LRD);
        continue;
      }
      start_stop(); continue; }
    if(k>=0x31&&k<=0x39){ mutes^=(1<<(k-0x31)); draw_leds(); continue; }
    if(k==0x30){ mutes2^=2; draw_leds(); continue; } /* AX */
    if(k==0x85){ queued_sec=1; if(!playing){cur_sec=1;allocate_voices();draw_leds();draw_grid();} continue; } /* F1 A */
    if(k==0x86){ queued_sec=2; if(!playing){cur_sec=2;allocate_voices();draw_leds();draw_grid();} continue; } /* F3 B */
    if(k==0x87){ queued_sec=3; if(!playing){cur_sec=3;allocate_voices();draw_leds();draw_grid();} continue; } /* F5 C */
    if(k==0x88){ queued_sec=4; if(!playing){cur_sec=4;allocate_voices();draw_leds();draw_grid();} continue; } /* F7 D */
    if(k==0x49){ queued_sec=0; if(!playing){cur_sec=0;allocate_voices();draw_leds();draw_grid();} continue; }
    if(k==0x45){ queued_sec=7; if(!playing){cur_sec=7;allocate_voices();draw_leds();draw_grid();} continue; }
    if(k==0x2C){ queued_sec=5; if(!playing){cur_sec=5;allocate_voices();draw_leds();draw_grid();} continue; }
    if(k==0x2E){ queued_sec=6; if(!playing){cur_sec=6;allocate_voices();draw_leds();draw_grid();} continue; }
    if(k==0x59||k==0x55){          /* Y = next FAMILY, U = next SUB in family */
      if(k==0x59){ cur_fam=(cur_fam+1)%(nfam?nfam:1); cur_fsub=0; }
      else if(famsubs[cur_fam]) cur_fsub=(cur_fsub+1)%famsubs[cur_fam];
      load_style(cur_fam,cur_fsub);
      vov_set=0; memset(vpick,0xFF,sizeof(vpick));   /* each style starts on its own sounds */
      if(!lock_chords) load_style_defaults();   /* locked = keep your progression + tempo */
      rebuild_turns(); allocate_voices(); draw_leds();
      if(scrn_mode==0)draw_grid(); continue; }

    if(k==0x4D){ export_screen(scrn_mode==1); continue; }
    if(k==0x57){ if(scrn_mode==0) save_dialog(); continue; }
    if(k==0x5A){ if(undo_idx!=0xFF){ track[undo_idx]=undo_bar; undo_idx=0xFF; if(scrn_mode==0)draw_grid(); } continue; }
    if(k==0x44){ vseed=h32(vseed*2654435761UL+1013904223UL); rebuild_turns(); 
      sfill(2,18,36,0x20,C_LGN);
      { char sb[6]; sput(2,18,"DICE - SEED",C_LGN); num3(sb,(unsigned char)(vseed&255)); sput(21,18,sb,C_YEL); }
      continue; }
    if(k==0x42){
      char bb[4]; num3(bb,bpm);
      sfill(2,17,20,0x20,C_LGN); sput(2,17,"BPM>",C_GRN);
      if(!input_line(7,17,bb,3,1)){
        int v=atoi(bb); if(v>=40&&v<=220) set_tempo((unsigned char)v);
      }
      if(scrn_mode==0)draw_grid(); continue;
    }
    if(k==0x4C){ lock_chords^=1; draw_lock();
      sfill(2,18,36,0x20,C_LGN);
      sput(2,18, lock_chords?"CHORDS LOCKED":"CHORDS FREE", lock_chords?C_GRN:C_GRY);
      continue; }
    if(k==0x50){ scrn_mode=0; clr_screenarea(); draw_tabs(); draw_grid(); continue; }
    if(k==0x53){ scrn_mode=1; draw_song(); continue; }
    if(k==0x47){ scrn_mode=2; draw_settings(); continue; }
    /* per-screen keys */
    if(scrn_mode==0){
      unsigned char bar=cy*4+cx;
      if(k==0x1D){ if(bar<MAXBARS-1){ if(++cx>3){cx=0;++cy;} draw_grid(); } }
      else if(k==0x9D){ if(bar){ if(cx)--cx; else {cx=3;--cy;} draw_grid(); } }
      else if(k==0x11){ if(cy<7){++cy; draw_grid();} }
      else if(k==0x91){ if(cy){--cy; draw_grid();} }
      else if(k==0x0D){ edit_bar(); }
      else if(k==0x2B){ if(nbars<MAXBARS){++nbars; draw_grid();} }
      else if(k==0x2D){ if(nbars>1){--nbars; draw_grid();} }
    } else if(scrn_mode==1){
      song_keys(k);
    } else {
      diag_keys(k);
    }
  }
}
