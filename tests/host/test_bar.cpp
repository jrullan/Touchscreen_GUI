#include "Bar.h"
#include "Gauge.h"
#include <cassert>
#include <climits>
#include <cstring>

struct HostCanvas : Canvas {
    HostCanvas() : Canvas(TFT_PORTRAIT, BLACK) {}
    void init() override {}
    Point* getTouchedPoint() override { return nullptr; }
};

static uint16_t px(HostCanvas& c, int x, int y) { return c.tft->pixels[y*240+x]; }
static int count(HostCanvas& c, uint16_t color) {
    int n=0; for(auto p:c.tft->pixels) if(p==color) ++n; return n;
}
// What a fresh show() of the same bar draws: update() must end up identical.
static void sameAsFresh(Bar& b, HostCanvas& c) {
    const auto pixels=c.tft->pixels;
    c.tft->fillScreen(BLACK); b.show();
    assert(pixels==c.tft->pixels);
}

int main(){
    // Vertical: border, fill from the bottom, nothing outside x,y,w,h.
    {
        HostCanvas c; Bar b(12,60,0,100); b.setColors(GRAY2,BLUE,WHITE);
        assert(std::strcmp(Widget::getType(&b),"bar")==0);
        c.add(&b,20,30,false); b.setCV(50,false); b.show();
        assert(px(c,20,30)==WHITE && px(c,31,89)==WHITE);       // border corners
        assert(px(c,21,88)==BLUE && px(c,30,60)==BLUE);         // lower half filled (58 px track -> 29)
        assert(px(c,21,59)==GRAY2 && px(c,30,31)==GRAY2);       // upper half is background
        assert(count(c,BLUE)==10*29 && count(c,GRAY2)==10*29);
        assert(count(c,WHITE)==2*12+2*58);
        for(int y=0;y<320;++y) for(int x=0;x<240;++x)
            if(x<20||x>=32||y<30||y>=90) assert(px(c,x,y)==BLACK);  // no labels, no scale
        // update() paints only the difference, and matches a fresh draw.
        c.tft->ops.clear(); b.setCV(75);
        assert(c.tft->ops.size()==1 && c.tft->ops[0].name=="fillRect" && c.tft->ops[0].color==BLUE);
        assert(c.tft->ops[0].h==43-29 && c.tft->ops[0].w==10);
        sameAsFresh(b,c);
        c.tft->ops.clear(); b.setCV(10);
        assert(c.tft->ops.size()==1 && c.tft->ops[0].color==GRAY2);
        sameAsFresh(b,c);
        c.tft->ops.clear(); b.setCV(10); assert(c.tft->ops.empty());   // no change, no drawing
        b.setCV(0); sameAsFresh(b,c); assert(count(c,BLUE)==0);
        b.setCV(100); sameAsFresh(b,c); assert(count(c,GRAY2)==0);
    }
    // Horizontal: fills from the left.
    {
        HostCanvas c; Bar b(102,10,0,100,true); b.setColors(GRAY2,BLUE,WHITE);
        c.add(&b,10,200,false); b.setCV(25,false); b.show();
        assert(px(c,11,201)==BLUE && px(c,35,208)==BLUE && px(c,36,201)==GRAY2 && px(c,110,208)==GRAY2);
        assert(count(c,BLUE)==25*8 && count(c,GRAY2)==75*8);
        for(unsigned v : {0u,1u,50u,99u,100u,30u}) { b.setCV(v); sameAsFresh(b,c); }
        // The same widget turned vertical.
        b.hide(); assert(count(c,BLUE)==0 && count(c,WHITE)==0 && count(c,GRAY2)==0);
        b.setHorizontal(false); b.setSize(10,102); b.x=5; b.y=5; b.show();
        assert(px(c,6,105)==BLUE && px(c,6,6)==GRAY2);
    }
    // Limits recolor the whole fill; off until asked for.
    {
        HostCanvas c; Bar b(12,60,0,100); b.setColors(BLACK,BLUE,WHITE);
        c.add(&b,0,0,false); b.setCV(100,false); b.show();
        assert(count(c,BLUE)==10*58);                          // no limit: stays fgColor at full scale
        b.setHiLimit(90,RED); b.setLowLimit(10,GREEN); b.forceUpdate();
        assert(count(c,RED)==10*58 && count(c,BLUE)==0);
        b.setCV(50); assert(count(c,RED)==0 && count(c,BLUE)==10*29); sameAsFresh(b,c);
        b.setCV(5);  assert(count(c,BLUE)==0 && count(c,GREEN)==10*2); sameAsFresh(b,c);
        b.setCV(95); assert(count(c,GREEN)==0 && count(c,RED)==10*55); sameAsFresh(b,c);
        b.clearLimits(); b.forceUpdate(); assert(count(c,RED)==0 && count(c,BLUE)==10*55);
    }
    // Values clamp like Gauge's; a degenerate range or size draws no fill and does not crash.
    {
        Bar b(12,60,10,50); Gauge g(12,60,10,30,50);
        for(long v : {LONG_MIN,-1L,0L,10L,30L,50L,51L,LONG_MAX}) {
            b.setCV(v,false); g.setCV(v,false); assert(b.getCV()==g.getCV());
        }
        b.setLimits(50,0,10); assert(b.scaleMin==10 && b.scaleMax==50);   // swapped limits are ordered
        b.setLimits(0,0,UINT_MAX); b.setCV(UINT_MAX,false); assert(b.getCV()==UINT_MAX);
        HostCanvas c; c.add(&b,0,0,false); b.show();
        Bar flat(12,60,7,7); c.add(&flat,40,0,false); flat.setCV(7); flat.show(); flat.update();
        Bar tiny(2,2,0,100); c.add(&tiny,80,0,false); tiny.setCV(50); tiny.show(); tiny.update();
        Bar thick(12,60,0,100); thick.borderWidth=3; c.add(&thick,120,0,false); thick.setCV(100);
        assert(px(c,122,2)==WHITE && px(c,123,3)==BLUE);
        Bar none(0,0,0,100); c.add(&none,160,0,false); none.setCV(50); none.show();
        Bar detached(12,60,0,100); detached.setCV(50); detached.show(); detached.update(); detached.hide();
    }
    // Hidden bars do not draw; show() brings them back whole.
    {
        HostCanvas c; Bar b(12,60,0,100); b.setColors(BLACK,BLUE,WHITE); c.add(&b,0,0,false);
        b.setCV(50); b.hide(); c.tft->ops.clear(); b.setCV(80); assert(c.tft->ops.empty());
        b.show(); assert(count(c,BLUE)==10*46);
    }
    return 0;
}
