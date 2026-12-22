#pragma once
#include "AdventurePalette.h"
#include "AdventureAssets.h"
#include <array>

namespace copperwild::art
{
inline constexpr int travellerWidth=assets::travellerWidth,travellerHeight=assets::travellerHeight;
inline void character(juce::Graphics& g,int x,int y,int scale,int role,const std::array<int,3>& gear,int frame,bool walking)
{
    juce::ignoreUnused(role,gear);const auto& image=assets::traveller(frame,walking);
    juce::Graphics::ScopedSaveState save(g);g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    if(image.isValid())g.drawImage(image,x,y,travellerWidth*scale,travellerHeight*scale,0,0,travellerWidth,travellerHeight);
}
inline void creature(juce::Graphics& g,int x,int y,int scale,int kind,int frame)
{
    using namespace palette;auto p=[&](juce::Colour c,int a,int b,int w,int h){g.setColour(c);g.fillRect(x+a*scale,y+b*scale,w*scale,h*scale);};int lift=frame%4==2?1:0;
    if(kind==0){p(bronze,2,8,14,6);p(shadow,5,7,8,1);for(int i=0;i<4;++i){p(bronze,2+i*4,14,1,2+(i%2==frame%2?1:0));p(yellow,3+i*4,9,1,2);}p(yellow,0,7,2,2);p(bronze,0,5,1,2);}
    if(kind==1){for(int i=0;i<3;++i){g.setColour(bronze);g.drawRect(x+(3+i)*scale,y+(4+i*3-lift)*scale,(12-i*2)*scale,5*scale,scale);}p(yellow,7,7-lift,4,3);p(yellow,6,15-lift,1,2);p(bronze,11,15-lift,1,3);}
    if(kind==2){p(shadow,2,3,15,15);for(int i=0;i<4;++i){g.setColour(bronze);g.drawRect(x+(2+i)*scale,y+(3+i*3)*scale,(15-i*2)*scale,5*scale,scale);}p(bronze,0,0,3,6);p(bronze,16,0,3,6);p(yellow,5,6,3,1);p(yellow,11,6,3,1);p(yellow,8,13,3,2);p(plant,2,3,5,1);p(plant,16,6,1,5);p(plant,15,8,1,1);}
    if(kind==3){p(bronze,2,4+lift,5,10);p(bronze,11,4+lift,5,10);p(shadow,0,7+lift,2,5);p(shadow,16,7+lift,2,5);p(yellow,4,7+lift,2,2);p(yellow,12,7+lift,2,2);p(bronze,8,6,2,9);p(yellow,8,3,1,2);p(yellow,10,3,1,2);}
    if(kind==4){p(bronze,4,5,11,6);p(yellow,5,6,2,1);for(int i=0;i<3;++i){p(bronze,3+i*5,11,1,7-(i%2==frame%2?1:0));p(yellow,1+i*5,17-(i%2==frame%2?1:0),3,1);}p(shadow,7,3,7,2);}
    if(kind==5){p(shadow,3,4,12,14);p(bronze,2,2,14,4);p(bronze,4,6,10,10);p(yellow,6,7,2,1);p(yellow,11,7,2,1);p(bronze,0,9,3,8);p(bronze,15,9,3,8);p(plant,3,2,3,1);p(plant,13,4,2,2);}
    if(kind==6){p(bronze,0,3+lift,4,7);p(bronze,4,6+lift,3,7);p(bronze,11,6+lift,3,7);p(bronze,14,3+lift,4,7);p(shadow,7,7,4,8);p(yellow,7,8,1,1);p(yellow,10,8,1,1);}
    if(kind==7){p(bronze,7,2,4,2);p(bronze,5,4,8,2);p(shadow,4,6,10,8);p(bronze,3,7,2,8);p(bronze,13,7,2,8);p(bronze,2,14,14,2);p(yellow,6,8,2,1);p(yellow,10,8,2,1);p(yellow,8,16,2,2);}
    if(kind==8){for(int i=0;i<4;++i){p(bronze,i*2,3+i*2,18-i*4,1);p(bronze,i*2,4+i*2,1,13-i*2);p(bronze,17-i*2,4+i*2,1,13-i*2);}p(yellow,8,9-lift,2,4);p(yellow,7,11-lift,4,1);}
}
inline void landscape(juce::Graphics& g,int region,int frame,bool recording)
{
    using namespace palette;juce::ignoreUnused(frame,recording);
    if(region<2){const auto& image=assets::background(region);if(image.isValid()){juce::Graphics::ScopedSaveState save(g);g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);g.drawImageAt(image,0,23);return;}}
    // Coordinates stay on the Companion's native grid. This is static artwork;
    // AdventureView builds a small opaque cache once per region on its UI side.
    auto p=[&](juce::Colour c,int x,int y,int w,int h){g.setColour(c);g.fillRect(x,y+23,w,h);};
    auto moss=[&](int x,int y){p(plant,x,y,4,1);p(plant,x+1,y-1,2,1);};
    auto ivy=[&](int x,int y,int h){p(plant,x,y,1,h);p(plant,x-1,y+1,1,1);};
    auto winding=[&](int x,int y)
    {
        for(int k=0;k<3;++k){int yy=y+k*4;p(fogCopper,x+3,yy,22,1);p(fogCopper,x,yy+1,3,2);p(fogCopper,x+25,yy+1,3,2);p(fogCopper,x+3,yy+3,22,1);}
        p(fogStone,x+3,y+12,2,5);p(fogStone,x+23,y+11,2,6);p(fogPlant,x+21,y,3,1);p(fogPlant,x+22,y+1,1,4);
    };
    // Sparse, interrupted contacts suggest open board terrain. There is no
    // filled backdrop, perspective grid, continuous horizon or enclosing wall.
    p(bronze,4,62,12,1);p(bronze,19,61,5,1);p(bronze,27,60,9,1);
    p(bronze,76,59,14,1);p(bronze,93,60,13,1);p(bronze,109,61,27,1);
    p(bronze,153,63,18,1);p(bronze,176,65,20,1);
    p(yellow,108,68,10,1);p(yellow,106,69,3,2);p(yellow,115,69,4,2);p(yellow,108,71,8,1);
    p(weatheredYellow,118,68,4,1);p(weatheredYellow,122,66,4,1);
    moss(19,60);moss(101,72);moss(168,64);
    if(region==0)
    {
        // Approved first-level study: one incomplete ferrite gateway and a
        // barely visible winding. Black space leaves the rest to imagination.
        p(fogStone,30,53,8,3);p(fogStone,33,50,3,3);p(fogStone,39,55,9,1);
        winding(157,34);
        p(shadow,122,19,7,37);p(shadow,129,27,6,29);p(shadow,135,37,6,19);
        p(weatheredYellow,119,24,4,32);p(yellow,115,31,5,24);p(yellow,119,37,13,4);
        p(yellow,129,41,3,15);p(juce::Colours::black,122,41,7,15);
        p(shadow,111,51,5,5);p(shadow,137,50,8,6);
        p(shadow,111,56,34,2);p(yellow,116,56,17,1);p(weatheredYellow,115,58,22,1);
        moss(119,23);moss(114,31);moss(129,37);ivy(116,33,4);ivy(135,39,4);
        moss(109,55);moss(135,55);p(plant,111,54,2,1);
    }
    else if(region==1)
    {
        // A single solid sine causeway, with other waveform forms only hinted
        // at in the fog. They never follow the live curves or LFO animation.
        constexpr int heights[]={0,3,7,9,7,3,0,-2,-1,0};
        for(int i=0;i<9;++i)
        {
            int x=84+i*7,y=40-heights[i],end=40-heights[i+1];
            for(int j=0;j<7;++j){int yy=y+(end-y)*j/7;p(i<5?yellow:weatheredYellow,x+j,yy,1,2);p(shadow,x+j,yy+2,1,2);}
            if(i==0||i==3||i==7){p(shadow,x+1,y+4,2,54-y);p(weatheredYellow,x,y+4,1,54-y);moss(x,y);}
        }
        ivy(106,34,4);ivy(134,45,3);
        for(int i=0;i<9;++i)p(fogStone,29+i*2,53-(i<5?i:8-i)*2,2,1+(i<5?i:8-i)*2);
        p(fogStone,170,45,9,2);p(fogStone,177,47,2,10);p(fogStone,179,51,9,2);p(fogPlant,172,44,3,1);
    }
    else
    {
        // One broken sanctuary, a missing roof and a distant abandoned bus.
        p(shadow,115,18,5,38);p(shadow,138,27,4,29);p(shadow,120,24,8,3);
        p(yellow,114,20,2,35);p(weatheredYellow,118,25,13,2);
        p(shadow,127,28,10,3);p(yellow,129,29,7,2);p(weatheredYellow,138,32,2,24);
        p(shadow,110,56,36,3);p(yellow,116,56,23,1);
        p(fogStone,37,44,3,12);p(fogStone,47,47,3,9);p(fogStone,40,43,5,1);
        p(fogCopper,162,51,20,1);p(fogStone,166,52,2,4);p(fogStone,180,52,2,4);
        moss(114,18);moss(126,27);ivy(116,29,4);ivy(138,35,4);moss(111,55);moss(139,55);
    }
}
}
