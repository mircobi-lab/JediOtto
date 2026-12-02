// JediOtto - prova del rilascio delle note: brevi, tenute, accordo con cambio di patch, suoni che decadono a zero.
#include "Engine.h"
#include <cstdio>
#include <cmath>
#include <vector>
using namespace jediotto;
// suona, tiene, rilascia: dopo il rilascio le voci devono spegnersi
int main(){
  Patch p; p.common.chOn=p.common.rvOn=false; p.tone[0].on=true; p.tone[0].aT4=0.3f;
  Engine e; e.prepare(48000,512); e.setPatch(p);
  std::vector<float>L(512),R(512);
  auto run=[&](int blocks){ float pk=0; for(int b=0;b<blocks;b++){ e.render(L.data(),R.data(),512); for(float x:L) pk=fmaxf(pk,fabsf(x)); } return pk; };
  // 1) nota breve (rilascio durante il decadimento)
  e.noteOn(60,100); run(5); e.noteOff(60); run(200); printf("nota breve: voci dopo il rilascio %d\n", e.activeVoices());
  // 2) nota tenuta fino al sustain
  e.noteOn(60,100); run(300); e.noteOff(60); run(200); printf("nota tenuta: voci dopo il rilascio %d, picco %.3f\n", e.activeVoices(), run(10));
  // 3) accordo tenuto e cambio di patch durante le note
  for(int n:{60,64,67,71}) e.noteOn(n,100); run(300);
  Patch q=p; q.tone[1].on=true; q.tone[0].aT4=0.1f; e.setPatch(q);
  for(int n:{60,64,67,71}) e.noteOff(n); run(300); printf("accordo con cambio patch: voci dopo il rilascio %d\n", e.activeVoices());
  // 4) suono che decade a zero (piano): la voce deve liberarsi da sola anche tenendo il tasto
  Patch pn=p; pn.tone[0].aL3=0; pn.tone[0].aT3=0.3f; e.setPatch(pn);
  for(int n=40;n<72;n++) e.noteOn(n,100); run(400); printf("32 note di piano tenute dopo 4 s: voci attive %d\n", e.activeVoices());
}
