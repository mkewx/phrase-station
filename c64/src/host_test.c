#include <stdio.h>
#include <string.h>
#include <stdlib.h>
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
static const unsigned char voice_iv[8][4]={
 {0,4,7,0xFF},{0,3,7,0xFF},{0,4,7,10},{0,3,7,10},
 {0,4,7,11},{0,5,7,0xFF},{0,2,7,0xFF},{0,3,6,9}
};

typedef struct { unsigned char root, type, bass; } Chd; /* bass=NOROOT none */
typedef struct { Chd b[4]; unsigned char used; } Bar;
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
/* parse full entry line: up to 4 beat tokens sep by spaces; '.'=carry */
static unsigned char parse_entry(const char*line, Bar*out){
  char tokbuf[12]; unsigned char ti=0, beat=0, any=0;
  Bar nb; unsigned char i;
  memset(&nb,0,sizeof(nb));
  for(i=0;i<4;++i){ nb.b[i].root=0; nb.b[i].type=T_MAJ; nb.b[i].bass=NOROOT; }
  for(;;){
    unsigned char c=(unsigned char)*line;
    if(c==0x20||c==0){
      if(ti){
        tokbuf[ti]=0;
        if(beat>=4) return 1;
        if(!(tokbuf[0]==0x2E&&ti==1)){
          if(parse_chord(tokbuf,&nb.b[beat])) return 1;
          nb.used|=(1<<beat); any=1;
        }
        ++beat; ti=0;
      }
      if(c==0) break;
    } else {
      if(ti<11) tokbuf[ti++]=c;
    }
    ++line;
  }
  if(!any) return 1;
  if(!(nb.used&1)) return 1; /* beat 1 required */
  *out=nb;
  return 0;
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


static unsigned char trkbuf[512]; static unsigned int trklen; static unsigned char midi_err=0;
static void tw(unsigned char b){ if(trklen<512) trkbuf[trklen++]=b; else midi_err=1; }
static void twvlq(unsigned long v){
  unsigned char st[4]; unsigned char n=0;
  do { st[n++]=v&0x7F; v>>=7; } while(v);
  while(n>1){ tw(st[--n]|0x80); }
  tw(st[0]);
}

static int fails=0;
#define CHK(c,m) do{ if(!(c)){printf("FAIL: %s\n",m);fails++;} }while(0)
int main(void){
  Chd c; Bar b;
  CHK(!parse_chord("C",&c)&&c.root==0&&c.type==T_MAJ,"C");
  CHK(!parse_chord("AM",&c)&&c.root==9&&c.type==T_MIN,"AM");
  CHK(!parse_chord("C7",&c)&&c.type==T_DOM7,"C7");
  CHK(!parse_chord("CMAJ7",&c)&&c.type==T_MAJ7,"CMAJ7");
  CHK(!parse_chord("CM7",&c)&&c.type==T_M7,"CM7");
  CHK(!parse_chord("ABM",&c)&&c.root==8&&c.type==T_MIN,"ABM");
  CHK(!parse_chord("BB",&c)&&c.root==10,"BB");
  CHK(!parse_chord("B",&c)&&c.root==11,"B");
  CHK(!parse_chord("F#M7",&c)&&c.root==6&&c.type==T_M7,"F#M7");
  CHK(!parse_chord("DDIM",&c)&&c.type==T_DIM,"DDIM");
  CHK(!parse_chord("CSUS2",&c)&&c.type==T_SUS2,"CSUS2");
  CHK(!parse_chord("CSUS",&c)&&c.type==T_SUS4,"CSUS");
  CHK(!parse_chord("C/B",&c)&&c.bass==11,"C/B");
  CHK(!parse_chord("EBM7/BB",&c)&&c.root==3&&c.type==T_M7&&c.bass==10,"EBM7/BB");
  CHK(parse_chord("H",&c),"H reject");
  CHK(parse_chord("CXX",&c),"CXX reject");
  CHK(!parse_entry("C . C/B .",&b)&&b.used==0x05&&b.b[2].bass==11,"split");
  CHK(!parse_entry("C AM F G7",&b)&&b.used==0x0F,"four");
  CHK(parse_entry(". C",&b),"beat1 req");
  { Chd cc; cc.root=0;cc.type=T_MAJ;cc.bass=NOROOT;
    CHK(resolve_bass(&cc,2)==36,"bassC");
    cc.root=7; CHK(resolve_bass(&cc,2)==31,"bassG");
    cc.root=0;cc.bass=11; CHK(resolve_bass(&cc,2)==35,"C/Bbass");
    cc.bass=NOROOT;cc.type=T_MIN; CHK(resolve_note(&cc,(3<<3)|2)==51,"Cm3");
  }
  trklen=0;twvlq(384); CHK(trklen==2&&trkbuf[0]==0x83&&trkbuf[1]==0,"vlq384");
  printf(fails?"%d FAIL\n":"ALL %d PASS\n", fails?fails:24);
  return fails?1:0;
}
