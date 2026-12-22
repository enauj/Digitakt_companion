#pragma once
#include <juce_graphics/juce_graphics.h>
#include <array>
#include "DisplayPalette.h"

// Knobs and type live on the LCD grid. Plot the continuous graphs at window resolution.
struct ControlGraphics
{
    juce::Path envelope,filter,curve,preview,liveEnvelope,liveFilter;
    std::array<juce::Point<float>,5> stages {};
    std::array<juce::Point<float>,8> vertices {};
    int vertexCount=0,selected=-1,activeStage=-1;
    float filterBottom=0;

    void reset()
    {
        vertexCount=0;
        envelope.clear();filter.clear();curve.clear();preview.clear();liveEnvelope.clear();liveFilter.clear();
    }

    void paint(juce::Graphics& g,juce::Colour yellow,juce::Colour dim,juce::Colour previewInk) const
    {
        auto stroke=[&](const juce::Path& path,juce::Colour ink,float weight)
        {
            g.setColour(ink);
            g.strokePath(path,juce::PathStrokeType(weight,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        };
        auto shade=[&](const juce::Path& path,float bottom,const juce::Path& live)
        {
            auto bounds=path.getBounds();
            juce::Path fill(path);
            fill.lineTo(bounds.getRight(),bottom);
            fill.lineTo(bounds.getX(),bottom);
            fill.closeSubPath();
            g.setGradientFill(juce::ColourGradient(yellow.withAlpha(.22f),0,bounds.getY(),
                                                  yellow.withAlpha(.04f),0,bottom,false));
            g.fillPath(fill);
            stroke(path,live.isEmpty()?yellow:previewInk,1.55f);
            if(!live.isEmpty())stroke(live,companion::display::highlight,1.8f);
        };
        auto node=[&](juce::Point<float> centre,float size,juce::Colour colour)
        {
            auto circle=juce::Rectangle<float>(size,size).withCentre(centre);
            g.setColour(juce::Colours::black);g.fillEllipse(circle);
            g.setColour(colour);g.drawEllipse(circle,1.45f);
        };
        if(!envelope.isEmpty())
        {
            shade(envelope,103,liveEnvelope);
            if(juce::isPositiveAndBelow(activeStage,4))
            {
                g.setColour(companion::display::highlight);
                g.drawLine({stages[(size_t)activeStage],stages[(size_t)activeStage+1]},2.0f);
            }
            for(size_t i=1;i<4;++i)node(stages[i],4.6f,yellow);
        }
        if(!filter.isEmpty())shade(filter,filterBottom,liveFilter);
        if(!preview.isEmpty())stroke(preview,previewInk,1.55f);
        if(!curve.isEmpty())stroke(curve,yellow,1.55f);
        for(int i=0;i<vertexCount;++i)
            node(vertices[(size_t)i],i==selected?6.6f:5.8f,i==selected?juce::Colours::white:yellow);
    }
};
