#pragma once
#include "alerts.hpp"
namespace speedcam {
#include "hud_art.inc"
struct AlertCanvas {
    unsigned char bgra[620*313*4];
    // Sample the artwork in HUD coordinates into the native FactoryHudMap source.
    void sprite(int id,int cx,int top,int w,int h){
        int sw=id<6?100:36, sh=id<6?100:48;
        int left=cx-w/2;
        const unsigned* src=art[id];
        for(int y=0;y<313;y++){
            int v=(y*159*256/312-top*256+128)*sh/h-128;
            if(v<0 || v>=(sh-1)*256)continue;
            for(int x=0;x<522;x++){
                int u=(x*266*256/521+(5-left)*256+128)*sw/w-128;
                if(u<0 || u>=(sw-1)*256)continue;
                auto q=src+(v>>8)*sw+(u>>8);
                if(!(q[0]|q[1]|q[sw]|q[sw+1]))continue;
                auto p=bgra+4*(620*y+49+x);
                int a=u&255,b=v&255;
                for(int c=0;c<3;c++){
                    int shift=c*8;
                    int t=((q[0]>>shift)&255)*(256-a)+((q[1]>>shift)&255)*a;
                    int z=((q[sw]>>shift)&255)*(256-a)+((q[sw+1]>>shift)&255)*a;
                    p[c]=(t*(256-b)+z*b+32768)>>16;
                }
                p[3]=255;
            }
        }
    }
    void number(int n,int cx,int top,bool metres){
        int digits[4],k=0;
        do{digits[k++]=n%10;n/=10;}while(n && k<4);
        int step=metres?25:k==3?21:26;
        int height=metres?36:k==3?35:41;
        int x=cx-((k-1)*step+(metres?32:0))/2;
        for(int i=k-1;i>=0;i--,x+=step)
            sprite(6+digits[i],x,top,step,height);
        if(metres)sprite(16,x+6,top+3,23,33);
    }
    void render(Alert a){
        memset(bgra,0,sizeof bgra);
        if(!a.id || !validTypes(a.types))return;
        unsigned kinds=a.types&31u;
        if(!kinds)kinds=Speed; // camera artwork only, never assign speed control
        if(!(a.types&Speed))a.limit=0;
        if(a.limit && kinds!=Speed)kinds&=~Speed;
        int count=0;
        for(int i=0;i<5;i++)if(kinds&(1u<<i))count++;
        int centre=a.limit?79:138;
        bool grid=count>=3 && a.limit;
        int size=grid?50:(a.limit?144:254)/count;
        if(size>94)size=94;
        int j=0;
        for(int i=0;i<5;i++)if(kinds&(1u<<i)){
            int cx=centre+(2*j+1-count)*size/2;
            int y=55-size/2;
            if(grid){
                cx=centre+((count==3 && j==2)?0:(j%2?33:-33));
                y=4+(j/2)*52;
            }
            sprite(i,cx,y,size,size);
            j++;
        }
        if(a.limit){
            sprite(5,206,5,100,100);
            number(a.limit,206,a.limit>=100?37:34,false);
        }
        number(a.metres,138,114,true);
    }
};
}
