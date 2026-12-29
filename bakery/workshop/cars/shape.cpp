#include "geo/carkit.hpp"
#include <cstdio>
using namespace geo::carkit; int main(){ for(bool r:{false,true}){ realShapes=r; for(const char*a:{"hatchback","sedan","suv","minivan","van","coupe","pickup"}){ CarSpec s=sanitize(randomSpec(a,3,"none")); double zF=s.length/2,H=s.height; double z[]={zF,zF-s.hoodLength,zF-s.hoodLength-s.windscreenRake,zF-s.hoodLength-s.windscreenRake-s.cabinLength}; double re=z[3]-s.rearRake;
printf("%s %d %.2f %.2f %.2f %.2f | %.2f %.2f %.2f %.2f %.2f | %.2f %.2f %.2f\n",a,r,s.length,H,s.wheelbase,s.frontOverhang,z[0],z[1],z[2],z[3],re,s.noseHeight,s.beltHeight,s.deckHeight);} } }
