#include "AdventureAssets.h"
#include "CopperwildBinaryData.h"
#include <array>
#include <vector>

namespace copperwild::assets
{
namespace
{
int brightness(juce::Colour c){return juce::jmax((int)c.getRed(),(int)c.getGreen(),(int)c.getBlue());}
juce::Image prepareTraveller()
{
    auto source=juce::ImageFileFormat::loadFrom(copperwild_assets::TravellerApproved_png,copperwild_assets::TravellerApproved_pngSize);
    if(!source.isValid())return {};
    // The approved sheet has the full figure on its left and a small duplicate
    // on its right. Find the full figure's bounds without changing its drawing.
    int left=source.getWidth()/2,top=source.getHeight(),right=-1,bottom=-1;
    {const juce::Image::BitmapData pixels(source,juce::Image::BitmapData::readOnly);
    for(int y=0;y<pixels.height;++y)for(int x=0;x<pixels.width/2;++x)
        if(brightness(pixels.getPixelColour(x,y))>40){left=juce::jmin(left,x);top=juce::jmin(top,y);right=juce::jmax(right,x);bottom=juce::jmax(bottom,y);}}
    if(right<left||bottom<top)return {};
    int w=right-left+3,h=bottom-top+3;juce::Image cutout(juce::Image::ARGB,w,h,true);
    {juce::Graphics g(cutout);g.drawImage(source,1,1,w-2,h-2,left,top,w-2,h-2);}
    // Remove only edge-connected black matte. Enclosed black face pixels stay
    // opaque, so scenery cannot show through the hood opening.
    {juce::Image::BitmapData pixels(cutout,juce::Image::BitmapData::readWrite);
    std::vector<unsigned char> visited((size_t)w*h,0);std::vector<int> queue;queue.reserve((size_t)w*h);queue.push_back(0);visited[0]=1;
    for(size_t i=0;i<queue.size();++i)
    {
        int index=queue[i],x=index%w,y=index/w;auto c=pixels.getPixelColour(x,y);
        if(c.getAlpha()!=0&&brightness(c)>28)continue;
        pixels.setPixelColour(x,y,juce::Colours::transparentBlack);
        for(auto next:std::array<juce::Point<int>,4>{{{x-1,y},{x+1,y},{x,y-1},{x,y+1}}})
            if(next.x>=0&&next.x<w&&next.y>=0&&next.y<h){int n=next.y*w+next.x;if(!visited[(size_t)n]){visited[(size_t)n]=1;queue.push_back(n);}}
    }}
    return cutout.rescaled(travellerWidth,travellerHeight,juce::Graphics::lowResamplingQuality);
}
std::array<juce::Image,4> preparePoses()
{
    std::array<juce::Image,4> poses;poses[0]=prepareTraveller();if(!poses[0].isValid())return poses;
    for(int frame=1;frame<4;++frame)
    {
        poses[(size_t)frame]=poses[0].createCopy();int shift=frame==1?1:frame==3?-1:0;
        if(shift==0)continue;
        // Only the two small boot regions move; the approved coat/hood/pack
        // remain the same source artwork in every pose.
        auto& image=poses[(size_t)frame];image.clear({4,32,5,2});image.clear({12,32,5,2});
        juce::Graphics g(image);g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
        g.drawImage(poses[0],4+shift,32,5,2,4,32,5,2);g.drawImage(poses[0],12-shift,32,5,2,12,32,5,2);
    }
    return poses;
}
juce::Image prepareBackground(const void* bytes,int size)
{
    auto full=juce::ImageFileFormat::loadFrom(bytes,(size_t)size);if(!full.isValid())return {};
    // CPU-owned caches also remain safe when several plugin modules own native
    // editors on different message threads. Only presentation uses the host GPU.
    juce::Image image(juce::Image::RGB,196,76,true,juce::SoftwareImageType());
    {juce::Graphics g(image);g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);g.drawImage(full,image.getBounds().toFloat());}
    // Remove the generated sheet's near-black grain from the empty sky so its
    // matte joins the Companion canvas cleanly. Keep the coloured fog shapes.
    juce::Image::BitmapData pixels(image,juce::Image::BitmapData::readWrite);
    for(int y=0;y<pixels.height;++y)for(int x=0;x<pixels.width;++x)if(brightness(pixels.getPixelColour(x,y))<20)pixels.setPixelColour(x,y,juce::Colours::black);
    return image;
}
}
const juce::Image& traveller(int frame,bool walking)
{
    static const auto poses=preparePoses();return poses[(size_t)(walking?juce::jmax(0,frame)%4:0)];
}
const juce::Image& background(int region)
{
    if(region==0){static const auto image=prepareBackground(copperwild_assets::FerriteGrounded_png,copperwild_assets::FerriteGrounded_pngSize);return image;}
    if(region==1){static const auto image=prepareBackground(copperwild_assets::WaveformsGrounded_png,copperwild_assets::WaveformsGrounded_pngSize);return image;}
    static const juce::Image none;return none;
}
const juce::Image& icon()
{
    static const auto image=background(0).getClippedImage({101,18,48,48}).createCopy();return image;
}
const juce::Image& location(int place)
{
    if(place<3)return background(place);
    if(place==3){static const auto image=prepareBackground(copperwild_assets::FirstWinding_png,copperwild_assets::FirstWinding_pngSize);return image;}
    if(place==4){static const auto image=prepareBackground(copperwild_assets::UnderbusGardens_png,copperwild_assets::UnderbusGardens_pngSize);return image;}
    if(place==5){static const auto image=prepareBackground(copperwild_assets::MemoryOrchard_png,copperwild_assets::MemoryOrchard_pngSize);return image;}
    if(place==6){static const auto image=prepareBackground(copperwild_assets::CeramicRain_png,copperwild_assets::CeramicRain_pngSize);return image;}
    static const juce::Image none;return none;
}
}
