#pragma once
#include "test_polys.inc"
static unsigned char packed[620*313*4];
static void draw(int first,int end){
    memset(packed,0,sizeof packed);
    for(int y=0;y<313;y++) for(int x=49;x<571;x++){
        double a=5+(x-49)*266./521, b=y*159./312;
        bool ink=false;
        for(int i=first;i<end;i++){
            const int *p=polys[i];
            bool inside=false;
            for(int j=0,k=p[0]-1;j<p[0];k=j++){
                int u=p[1+2*j],v=p[2+2*j],s=p[1+2*k],t=p[2+2*k];
                if((v>b)!=(t>b) && a<(s-u)*(b-v)/(t-v)+u)inside=!inside;
            }
            ink|=inside;
        }
        if(ink){
            unsigned char* q=packed+4*(620*y+x);
            q[0]=67;q[1]=173;q[2]=255;q[3]=255;
        }
    }
}
