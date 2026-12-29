#include "../../../geo/quays.hpp"
#include "../../../geo/letter_signs.hpp"
#include <cstdio>
#include <fstream>
#include <sstream>
using namespace geo;
int main(int c,char**v){ std::ifstream f("assets/signs/letters.json"); std::stringstream s; s<<f.rdbuf(); Json j=Json::parse(s.str()); int k=0;
 FILE*o=fopen(v[1],"wb");
 for(auto&r:j["signs"].a){ MeshBuilder mb; letter_signs::Host h; double W=60,H=220; // a wall in the plane z=0 facing +z, with a roof at H
  bool roof=false; for(auto&p:r["parts"].a) if(p["kind"].s=="roof") roof=true; if(roof) H=8;
  auto q=[&](V3 a,V3 b,V3 c,V3 d){h.t.push_back({a,b,c});h.t.push_back({a,c,d});}; q({-W,-5,0},{W,-5,0},{W,H,0},{-W,H,0}); q({-W,H,0},{W,H,0},{W,H,-30},{-W,H,-30});
  int bad=0; for(auto&p:r["parts"].a){ letter_signs::Report rep; if(!letter_signs::part(p,h,0,0,0,[](double,double){return 0.0;},mb,rep)) bad++; }

  const int Sx=300,Sy=230; const double A=(c>2?atof(v[2]):-33)*M_PI/180; auto&I=mb.indices; auto&P=mb.positions; int n=I.size()/3; std::vector<double> X(P.size()/3),Y(X.size()),Z(X.size()); double x0=1e9,x1=-1e9,y0=1e9,y1=-1e9;
  for(size_t i=0;i<X.size();i++){ X[i]=-P[i*3]*cos(A)+P[i*3+2]*sin(A); Z[i]=P[i*3]*sin(A)+P[i*3+2]*cos(A); Y[i]=P[i*3+1]+Z[i]*.12; x0=std::min(x0,X[i]);x1=std::max(x1,X[i]);y0=std::min(y0,Y[i]);y1=std::max(y1,Y[i]);}
  double K=std::min((Sx-10)/(x1-x0),(Sy-26)/(y1-y0)); std::vector<float> zb(Sx*Sy,-1e9); std::vector<unsigned char> im(Sx*Sy*3,155);
  for(int t=0;t<n;t++){ int q[3]={(int)I[t*3],(int)I[t*3+1],(int)I[t*3+2]}; double x[3],y[3]; for(int i=0;i<3;i++){x[i]=(X[q[i]]-(x0+x1)/2)*K+Sx/2;y[i]=Sy-6-(Y[q[i]]-y0)*K;} double d=(x[1]-x[0])*(y[2]-y[0])-(x[2]-x[0])*(y[1]-y[0]); if(fabs(d)<1e-6)continue;
   double e[3]={P[q[1]*3]-P[q[0]*3],P[q[1]*3+1]-P[q[0]*3+1],P[q[1]*3+2]-P[q[0]*3+2]}, g[3]={P[q[2]*3]-P[q[0]*3],P[q[2]*3+1]-P[q[0]*3+1],P[q[2]*3+2]-P[q[0]*3+2]}; double nx=e[1]*g[2]-e[2]*g[1],ny=e[2]*g[0]-e[0]*g[2],nz=e[0]*g[1]-e[1]*g[0]; double sh=mb.colors[q[0]*4+3]>0?1:.6+.4*fabs(nz)/(sqrt(nx*nx+ny*ny+nz*nz)+1e-12);
   int a0=std::max(0.,std::min({x[0],x[1],x[2]})),a1=std::min(Sx-1.,std::max({x[0],x[1],x[2]})+1),b0=std::max(0.,std::min({y[0],y[1],y[2]})),b1=std::min(Sy-1.,std::max({y[0],y[1],y[2]})+1);
   for(int j=b0;j<=b1;j++)for(int i=a0;i<=a1;i++){ double u=((i-x[0])*(y[2]-y[0])-(x[2]-x[0])*(j-y[0]))/d,w=((x[1]-x[0])*(j-y[0])-(i-x[0])*(y[1]-y[0]))/d; if(u<-1e-6||w<-1e-6||u+w>1.000001)continue; double z=Z[q[0]]+u*(Z[q[1]]-Z[q[0]])+w*(Z[q[2]]-Z[q[0]]); if(z<=zb[j*Sx+i])continue; zb[j*Sx+i]=z; for(int k=0;k<3;k++)im[(j*Sx+i)*3+k]=255*std::min(1.,mb.colors[q[0]*4+k]*sh);} }
  char name[64]={0}; snprintf(name,64,"%s",r["name"].s.c_str()); fwrite(name,1,64,o); fwrite(&n,4,1,o); fwrite(im.data(),1,im.size(),o);
  if(bad) printf("BAD %s\n",name); }
}
