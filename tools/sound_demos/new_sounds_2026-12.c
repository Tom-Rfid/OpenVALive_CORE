/* SPDX-License-Identifier: MIT
 * Candidate sounds (11 Dec 2026), not in the firmware yet: each one's settings over INIT, and a WAV demo of it played by the
 * real engine. Build from the repo root:
 *   cc -std=gnu99 -O2 -I. -o /tmp/new_sounds tools/sound_demos/new_sounds_2026-12.c core/api/ols_synth.c \
 *      core/engines/va/*.c core/engines/drum/*.c core/live/*.c core/dsp/*.c -lm
 * (it writes /tmp/ks/new/<NAME>.wav: mkdir -p /tmp/ks/new first) */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "core/api/ols_synth.h"
#include "core/engines/va/engine_va.h"
#define SR 48000
static int16_t dram[48000]; static ols_synth_t s;
static float L[SR*20], R[SR*20];
static float T(float sec){ return logf(sec*1000.0f)/logf(8000.0f); }          /* envelope time */
static float DT(float sec){ return logf(sec/0.02f)/logf(16382.0f/48000.0f/0.02f); }   /* delay time (free) */
static float LR(float hz){ return logf(hz/0.05f)/logf(600.0f); }              /* LFO rate */
static float CH(int i,int n){ return ((float)i+0.5f)/(float)n; }               /* a discrete choice */
static float SEMI(int st){ return (24.0f+(float)st)/48.0f; }
static float SRCV(int x){ return CH(x,VA_SRC_COUNT); } static float DSTV(int x){ return CH(x,VA_DST_COUNT); }
#define SAW 0.0f
#define SQR 0.5f
#define TRI 0.85f
typedef struct { int p; float v; } pv;
typedef struct { float at, len; int note, vel; } ev;   /* in steps */
static void wav(const char *fn, const float *l, const float *r, int n){
  FILE *f=fopen(fn,"wb"); int bytes=n*4, v; short a;
  fwrite("RIFF",1,4,f); v=36+bytes; fwrite(&v,4,1,f); fwrite("WAVEfmt ",1,8,f); v=16; fwrite(&v,4,1,f);
  a=1; fwrite(&a,2,1,f); a=2; fwrite(&a,2,1,f); v=SR; fwrite(&v,4,1,f); v=SR*4; fwrite(&v,4,1,f); a=4; fwrite(&a,2,1,f); a=16; fwrite(&a,2,1,f);
  fwrite("data",1,4,f); fwrite(&bytes,4,1,f);
  for(int i=0;i<n;i++){ float y[2]={l[i],r[i]}; for(int c=0;c<2;c++){ float q=y[c]>1?1:(y[c]<-1?-1:y[c]); a=(short)(q*32000); fwrite(&a,2,1,f);} } fclose(f);
}
/* plays the events (steps of 1/16 at bpm), repeated, a tail after; peak normalised to -1.5 dB like the others' level check */
static void play(const char *name, const pv *ch, int nch, float bpm, const ev *e, int ne, float loop_steps, int reps, float tail){
  ols_synth_init(&s, SR, dram, 48000); ols_synth_load_preset(&s, VA_PRESET_INIT);
  for(int i=0;i<nch;i++) ols_synth_set_param(&s, ch[i].p, ch[i].v);
  float step = 60.0f/bpm/4.0f; int total = (int)((loop_steps*reps*step + tail)*SR), n = 0;
  /* a flat list of on / off times */
  typedef struct { int t, on, note, vel; } x_t; static x_t x[4096]; int nx = 0;
  for(int r=0;r<reps;r++) for(int i=0;i<ne;i++){
    float at=(r*loop_steps+e[i].at)*step;
    x[nx++] = (x_t){ (int)(at*SR), 1, e[i].note, e[i].vel };
    x[nx++] = (x_t){ (int)((at+e[i].len*step)*SR)-1, 0, e[i].note, 0 };
  }
  for(int i=1;i<nx;i++){ x_t k=x[i]; int j=i; while(j>0 && (x[j-1].t>k.t || (x[j-1].t==k.t && x[j-1].on && !k.on))){ x[j]=x[j-1]; j--; } x[j]=k; }
  for(int i=0;i<nx;i++){ if(x[i].t>n){ ols_synth_render_f32(&s,L+n,R+n,x[i].t-n); n=x[i].t; }
    if(x[i].on) ols_synth_note_on(&s,x[i].note,x[i].vel); else ols_synth_note_off(&s,x[i].note); }
  ols_synth_render_f32(&s,L+n,R+n,total-n); n=total;
  float pk=0, ss=0; for(int i=0;i<n;i++){ pk=fmaxf(pk,fmaxf(fabsf(L[i]),fabsf(R[i]))); ss+=L[i]*L[i]; }
  printf("%-14s peak %6.1f dB  rms %6.1f dB  (raw, before the file's normalising)\n", name, 20*log10f(pk), 10*log10f(ss/n));
  float g=0.84f/pk; for(int i=0;i<n;i++){ L[i]*=g; R[i]*=g; }
  char fn[128]; snprintf(fn,sizeof fn,"/tmp/ks/new/%s.wav",name); wav(fn,L,R,n);
}
#define N(a) (int)(sizeof(a)/sizeof(a[0]))
int main(void){
  /* ---- PSY PLUCK: a short resonant saw pluck, an echo on the dotted 1/8 (3/16) */
  pv pluck[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_OSC2_WAVE,SAW},{VA_P_MIX_OSC2,.7f},{VA_P_OSC2_FINE,.56f},{VA_P_CUTOFF,.40f},{VA_P_RESO,.6f},
    {VA_P_FENV_AMT,.82f},{VA_P_F_ATTACK,0},{VA_P_F_DECAY,T(.12f)},{VA_P_F_SUSTAIN,0},{VA_P_KEYTRACK,.5f},
    {VA_P_A_ATTACK,0},{VA_P_A_DECAY,T(.25f)},{VA_P_A_SUSTAIN,0},{VA_P_A_RELEASE,T(.2f)},
    {VA_P_DELAY_TIME,DT(60.f/145.f*.75f)},{VA_P_DELAY_FB,.55f},{VA_P_DELAY_MIX,.35f},{VA_P_VEL_SENS,.5f},{VA_P_VOLUME,.9f}};
  int riff[16]={57,57,69,57,64,57,65,57,57,57,69,57,67,65,64,62}; ev pe[16];
  for(int i=0;i<16;i++) pe[i]=(ev){i,.5f,riff[i],(i%4==0)?120:90};
  play("PSY_PLUCK",pluck,N(pluck),145,pe,16,16,4,1.5f);
  /* ---- SUPERSAW: two detuned saws and a sub through the chorus I+II, held chords */
  pv sup[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_OSC2_WAVE,SAW},{VA_P_MIX_OSC2,.9f},{VA_P_OSC2_FINE,.64f},{VA_P_MIX_SUB,.25f},{VA_P_CUTOFF,.80f},{VA_P_RESO,.1f},
    {VA_P_FENV_AMT,.5f},{VA_P_A_ATTACK,T(.01f)},{VA_P_A_DECAY,T(1.f)},{VA_P_A_SUSTAIN,.85f},{VA_P_A_RELEASE,T(.4f)},
    {VA_P_CHORUS_MODE,CH(3,4)},{VA_P_CHORUS_MIX,.65f},{VA_P_DELAY_TIME,DT(.3f)},{VA_P_DELAY_FB,.35f},{VA_P_DELAY_MIX,.2f},{VA_P_VOLUME,.8f}};
  int chords[4][3]={{57,60,64},{53,57,60},{55,60,64},{55,59,62}}; ev se[12+16]; int k=0;
  for(int c=0;c<4;c++) for(int v=0;v<3;v++) se[k++]=(ev){c*8.f,7.5f,chords[c][v],100};
  int lead[8]={69,72,76,72,69,67,65,64}; for(int i=0;i<8;i++) se[k++]=(ev){i*4.f,3.5f,lead[i]+12,110};
  play("SUPERSAW",sup,N(sup),140,se,k,32,2,1.5f);
  /* ---- ACID 303 DIST: a mono saw, high resonance, velocity opens the filter (accents), glide on tied notes, hard drive,
   *      an echo on 3/16 */
  pv acid[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_MIX_OSC2,0},{VA_P_CUTOFF,.24f},{VA_P_RESO,.84f},{VA_P_FENV_AMT,.76f},{VA_P_F_ATTACK,0},
    {VA_P_F_DECAY,T(.18f)},{VA_P_F_SUSTAIN,0},{VA_P_KEYTRACK,.3f},{VA_P_VEL_FILTER,.85f},{VA_P_VEL_SENS,.4f},
    {VA_P_A_ATTACK,0},{VA_P_A_DECAY,T(.4f)},{VA_P_A_SUSTAIN,.6f},{VA_P_A_RELEASE,T(.02f)},{VA_P_MONO,1},{VA_P_GLIDE,.3f},
    {VA_P_DRIVE,.85f},{VA_P_DRIVE_MODE,CH(1,3)},{VA_P_DELAY_TIME,DT(60.f/130.f*.75f)},{VA_P_DELAY_FB,.4f},{VA_P_DELAY_MIX,.22f},{VA_P_VOLUME,.75f}};
  ev ae[] = {{0,1,45,127},{1,1,45,70},{2,1.2f,57,100},{3,1,45,70},{4,1,48,127},{5,1,45,70},{6,1.2f,52,90},{7,1,55,127},
             {8,1,45,70},{9,1,45,127},{10,1.2f,57,80},{11,1,45,70},{12,1,50,127},{13,1.2f,52,90},{14,1,55,70},{15,1,45,127}};
  play("ACID_303_DIST",acid,N(acid),130,ae,N(ae),16,4,1.2f);
  /* ---- PSY FX: noise through a very resonant band-pass, a slow sweep (LFO2) and a random chirp (LFO1 S&H on the cutoff) */
  pv fx[] = {{VA_P_MIX_OSC1,0},{VA_P_MIX_NOISE,1},{VA_P_FILTER_MODE,CH(1,4)},{VA_P_CUTOFF,.55f},{VA_P_RESO,.92f},{VA_P_KEYTRACK,1},
    {VA_P_LFO2_RATE,LR(.4f)},{VA_P_LFO2_WAVE,CH(0,4)},{VA_P_LFO2_CUTOFF,.8f},{VA_P_LFO1_RATE,LR(9.f)},{VA_P_LFO1_WAVE,CH(3,4)},
    {VA_P_MOD1_SRC,SRCV(VA_SRC_LFO1)},{VA_P_MOD1_DST,DSTV(VA_DST_CUTOFF)},{VA_P_MOD1_AMT,.72f},
    {VA_P_A_ATTACK,T(.05f)},{VA_P_A_SUSTAIN,1},{VA_P_A_RELEASE,T(.8f)},{VA_P_DELAY_TIME,DT(.31f)},{VA_P_DELAY_FB,.6f},{VA_P_DELAY_MIX,.3f},
    {VA_P_DRIVE,.3f},{VA_P_VOLUME,.9f}};
  ev fe[] = {{0,14,60,100},{16,14,67,100},{32,6,72,100},{40,6,64,100}};
  play("PSY_FX",fx,N(fx),145,fe,N(fe),48,1,2.f);
  /* ---- ROLLING BASS: dry mono saw and sub, a tight filter snap, three 16ths after each beat (the kick's place) */
  pv roll[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_MIX_SUB,.45f},{VA_P_CUTOFF,.30f},{VA_P_RESO,.35f},{VA_P_FENV_AMT,.72f},{VA_P_F_ATTACK,0},
    {VA_P_F_DECAY,T(.06f)},{VA_P_F_SUSTAIN,0},{VA_P_A_ATTACK,0},{VA_P_A_DECAY,T(.09f)},{VA_P_A_SUSTAIN,0},{VA_P_A_RELEASE,T(.03f)},
    {VA_P_MONO,1},{VA_P_DRIVE,.45f},{VA_P_VEL_SENS,.3f},{VA_P_VOLUME,.9f}};
  ev re[24]; k=0; int rn[4]={45,45,45,48};
  for(int b=0;b<4;b++) for(int j=1;j<4;j++) re[k++]=(ev){b*4.f+j,.6f,(b==3&&j==3)?rn[3]:rn[b],j==1?110:90};
  play("ROLLING_BASS",roll,N(roll),145,re,k,16,4,.6f);
  /* ---- TALKING DRUM: a triangle whose pitch glides down at each hit */
  pv talk[] = {{VA_P_OSC1_WAVE,TRI},{VA_P_MIX_NOISE,.15f},{VA_P_CUTOFF,.6f},{VA_P_RESO,.2f},{VA_P_FENV_AMT,.6f},{VA_P_F_DECAY,T(.18f)},
    {VA_P_F_SUSTAIN,0},{VA_P_KEYTRACK,.5f},{VA_P_MOD1_SRC,SRCV(VA_SRC_FENV)},{VA_P_MOD1_DST,DSTV(VA_DST_PITCH)},{VA_P_MOD1_AMT,.7f},
    {VA_P_A_ATTACK,0},{VA_P_A_DECAY,T(.35f)},{VA_P_A_SUSTAIN,0},{VA_P_A_RELEASE,T(.35f)},{VA_P_DRIVE,.5f},{VA_P_VEL_SENS,.8f},
    {VA_P_DELAY_TIME,DT(.25f)},{VA_P_DELAY_FB,.25f},{VA_P_DELAY_MIX,.1f},{VA_P_VOLUME,1}};
  const char *pat="L.MML.H.LLM.H.MH"; ev te[16]; k=0;
  for(int i=0;i<16;i++) if(pat[i]!='.') te[k++]=(ev){i,1.f,pat[i]=='L'?50:(pat[i]=='M'?57:64),(i%4==0)?120:85};
  play("TALKING_DRUM",talk,N(talk),110,te,k,16,4,.8f);
  /* ---- the pads: Am9 - Fmaj7 - Cmaj7 - G6, a bar each at 80 BPM */
  int pc[4][4]={{57,60,64,71},{53,57,60,64},{55,60,64,71},{55,59,62,64}}; ev pde[16]; k=0;
  for(int c=0;c<4;c++) for(int v=0;v<4;v++) pde[k++]=(ev){c*16.f,15.f,pc[c][v],90};
  pv shim[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_OSC2_WAVE,SAW},{VA_P_OSC2_COARSE,SEMI(12)},{VA_P_OSC2_FINE,.53f},{VA_P_MIX_OSC2,.6f},
    {VA_P_CUTOFF,.56f},{VA_P_RESO,.2f},{VA_P_KEYTRACK,.5f},{VA_P_A_ATTACK,T(1.2f)},{VA_P_A_DECAY,T(2.f)},{VA_P_A_SUSTAIN,1},{VA_P_A_RELEASE,T(2.5f)},
    {VA_P_LFO2_RATE,LR(.15f)},{VA_P_LFO2_CUTOFF,.3f},{VA_P_CHORUS_MODE,CH(3,4)},{VA_P_CHORUS_MIX,.7f},
    {VA_P_DELAY_TIME,1.f},{VA_P_DELAY_FB,.78f},{VA_P_DELAY_MIX,.42f},{VA_P_VOLUME,.7f}};
  play("SHIMMER_PAD",shim,N(shim),80,pde,k,64,1,4.f);
  pv tape[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_OSC2_WAVE,SQR},{VA_P_OSC2_FINE,.54f},{VA_P_MIX_OSC2,.5f},{VA_P_CUTOFF,.46f},{VA_P_RESO,.15f},
    {VA_P_A_ATTACK,T(.6f)},{VA_P_A_DECAY,T(2.f)},{VA_P_A_SUSTAIN,.9f},{VA_P_A_RELEASE,T(1.2f)},
    {VA_P_LFO1_RATE,LR(.45f)},{VA_P_LFO1_WAVE,CH(0,4)},{VA_P_LFO1_PITCH,.05f},{VA_P_CRUSH,.35f},
    {VA_P_CHORUS_MODE,CH(1,4)},{VA_P_CHORUS_MIX,.45f},{VA_P_DELAY_TIME,DT(.3f)},{VA_P_DELAY_FB,.3f},{VA_P_DELAY_MIX,.15f},{VA_P_VOLUME,.75f}};
  play("TAPE_PAD",tape,N(tape),80,pde,k,64,1,3.f);
  pv aah[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_OSC2_WAVE,SAW},{VA_P_OSC2_FINE,.55f},{VA_P_MIX_OSC2,.8f},{VA_P_FILTER_MODE,CH(1,4)},
    {VA_P_CUTOFF,.62f},{VA_P_RESO,.55f},{VA_P_KEYTRACK,0},{VA_P_A_ATTACK,T(.8f)},{VA_P_A_DECAY,T(2.f)},{VA_P_A_SUSTAIN,1},{VA_P_A_RELEASE,T(1.5f)},
    {VA_P_LFO2_RATE,LR(.2f)},{VA_P_LFO2_CUTOFF,.15f},{VA_P_LFO1_RATE,LR(5.f)},{VA_P_LFO1_PITCH,.02f},
    {VA_P_CHORUS_MODE,CH(3,4)},{VA_P_CHORUS_MIX,.6f},{VA_P_DELAY_TIME,1.f},{VA_P_DELAY_FB,.5f},{VA_P_DELAY_MIX,.25f},{VA_P_DRIVE,.3f},{VA_P_VOLUME,.9f}};
  play("AAH_PAD",aah,N(aah),80,pde,k,64,1,3.f);
  pv drone[] = {{VA_P_OSC1_WAVE,SAW},{VA_P_OSC2_WAVE,SAW},{VA_P_OSC2_COARSE,SEMI(7)},{VA_P_OSC2_FINE,.52f},{VA_P_MIX_OSC2,.7f},{VA_P_MIX_SUB,.3f},
    {VA_P_MIX_NOISE,.08f},{VA_P_CUTOFF,.40f},{VA_P_RESO,.5f},{VA_P_LFO2_RATE,LR(.08f)},{VA_P_LFO2_WAVE,CH(1,4)},{VA_P_LFO2_CUTOFF,.7f},
    {VA_P_LFO1_RATE,LR(.3f)},{VA_P_LFO1_WAVE,CH(3,4)},{VA_P_MOD1_SRC,SRCV(VA_SRC_LFO1)},{VA_P_MOD1_DST,DSTV(VA_DST_CUTOFF)},{VA_P_MOD1_AMT,.6f},
    {VA_P_PHASER_RATE,.15f},{VA_P_PHASER_DEPTH,.6f},{VA_P_PHASER_MIX,.4f},
    {VA_P_A_ATTACK,T(2.f)},{VA_P_A_SUSTAIN,1},{VA_P_A_RELEASE,T(3.f)},{VA_P_DELAY_TIME,1.f},{VA_P_DELAY_FB,.7f},{VA_P_DELAY_MIX,.35f},{VA_P_VOLUME,.75f}};
  ev de[] = {{0,46,45,90},{0,46,52,80},{24,22,57,70}};
  play("SPACE_DRONE",drone,N(drone),80,de,N(de),48,1,4.f);
}
