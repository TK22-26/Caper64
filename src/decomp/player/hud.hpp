#pragma once
#include "player.hpp"

namespace recovered::player::hud {
// The two revisions share this HUD data layout. USA 1.1 shifts the block
// and the renderer routines by different, fixed amounts.
constexpr Address data(Address usa10) { return revision(usa10,usa10+0x60); }
constexpr Address engine(Address usa10) { return revision(usa10,usa10+0x50); }
constexpr Address drawSprite = engine(0x80061F04);
constexpr Address fillRectangle = engine(0x80062A64);
constexpr Address cameraSetup = engine(0x80062CDC);
constexpr Address setLights = engine(0x800633C4);
constexpr Address collectActors = engine(0x8005BD20);
constexpr Address drawOpaque = engine(0x8005CAA0);
constexpr Address finishActors = engine(0x8005C02C);
constexpr Address drawString = engine(0x80068BC0);
constexpr Address stringWidth = engine(0x800677C8);

struct Tint {
    Word red,green,blue,alpha;
};

inline void sprite(const Frame& frame,Address image,Word x,Word y,Tint tint,
                   Word blend=0,Word tiled=0,Word dx=1024,Word dy=1024) {
    frame.call(drawSprite,{image,x,y,dx,dy,blend,1,tiled,
                           tint.red,tint.green,tint.blue,tint.alpha});
}

void drawDialoguePage(const Frame& frame);
void drawHint(const Frame& frame);
} // namespace recovered::player::hud
