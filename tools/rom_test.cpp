// JediOtto - prova delle onde originali del JD-800 (servono le ROM in Documenti/MBStudio91/JediOtto/ROM): intonazione di ogni onda su LA4.
#include "Engine.h"
#include "Waves.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <chrono>
using namespace jediotto;
int main(){
  auto t0=std::chrono::steady_clock::now();
  const auto& b=WaveBank::get();
  printf("%s, %d onde in tutto, caricate in %.0f ms\n", b.romMessage().c_str(), b.size(), std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t0).count());
  // intonazione: ogni onda ROM intonata su LA4, misura con autocorrelazione
  int good=0, tested=0;
  for(int w=b.builtIn(); w<b.size(); ++w){
    Patch p; p.common.chOn=p.common.rvOn=false; p.tone[0].on=true; p.tone[0].wave=w; p.tone[0].fType=3;
    Engine e; e.prepare(48000,512); e.setPatch(p); e.noteOn(69,100);
    std::vector<float>L(48000),R(48000); for(int i=0;i<48000;i+=512) e.render(&L[i],&R[i],std::min(512,48000-i));
    int n=16384; const float* x=&L[24000-n/2]; double best=0; int bk=0; double e0=0; for(int i=0;i<n/2;i++) e0+=x[i]*x[i];
    std::vector<double> ac(600,0); for(int k=30;k<600;k++){ double s=0; for(int i=0;i<n/2;i++) s+=x[i]*x[i+k]; ac[k]=s; if(s>best){best=s;} }
    // il primo picco vicino al massimo: evita di prendere un multiplo del periodo
    for(int k=31;k<599;k++) if(ac[k]>=0.85*best && ac[k]>=ac[k-1] && ac[k]>=ac[k+1]){ bk=k; best=ac[k]; break; }
    double hz=48000.0/bk, corr=best/(e0+1e-9);
    if(corr>0.9){ ++tested; double cents=1200*std::log2(hz/440.0); double c2=std::fmod(std::fabs(cents)+600,1200)-600; if(std::fabs(c2)<40) ++good; else printf("  %-22s %7.1f Hz (%+.0f cent)\n", b[w].name.c_str(), hz, c2); }
  }
  printf("onde intonate misurabili: %d, a meno di 40 cent dal LA (a meno d'ottave): %d\n", tested, good);
}
