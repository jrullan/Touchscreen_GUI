#include "Bar.h"

Bar::Bar(){
	type = 0x25;
	borderWidth = 1;
	setSize(12, 60);
	setColors(BLACK, BLUE, WHITE);
}

Bar::Bar(unsigned int width, unsigned int height, unsigned int minLimit, unsigned int maxLimit, bool horizontal){
	type = 0x25;
	borderWidth = 1;
	setSize(width, height);
	setColors(BLACK, BLUE, WHITE);
	setRange(minLimit, maxLimit);
	this->horizontal = horizontal;
}

void Bar::setRange(unsigned int min, unsigned int max){
	if(min > max){ unsigned int tmp = min; min = max; max = tmp; }
	scaleMin = min;
	scaleMax = max;
	currentValue = constrain(currentValue, min, max);
}

void Bar::setLimits(unsigned int min, unsigned int sp, unsigned int max){
	(void)sp;
	setRange(min, max);
}

void Bar::setCV(int cv, boolean show){ setCVValue(cv, show); }
void Bar::setCV(unsigned int cv, boolean show){ setCVValue(cv, show); }
void Bar::setCV(long cv, boolean show){ setCVValue(cv, show); }

void Bar::setCVValue(int64_t cv, boolean show){
	currentValue = cv < 0 || (uint64_t)cv < scaleMin ? scaleMin :
		((uint64_t)cv > scaleMax ? scaleMax : (unsigned int)cv);
	if(show) update();
}

void Bar::setHiLimit(unsigned int limit, int color){
	hiLimit = limit;
	hiLimitColor = (uint16_t)color;
	hasHiLimit = true;
}

void Bar::setLowLimit(unsigned int limit, int color){
	lowLimit = limit;
	lowLimitColor = (uint16_t)color;
	hasLowLimit = true;
}

void Bar::clearLimits(){
	hasHiLimit = hasLowLimit = false;
}

int Bar::track() const{
	const int bw = borderWidth > 0 ? borderWidth : 0;
	const int length = (horizontal ? w : h) - 2*bw;
	const int across = (horizontal ? h : w) - 2*bw;
	return length > 0 && across > 0 ? length : 0;
}

int Bar::fillLength() const{
	const int length = track();
	if(length <= 0 || scaleMax <= scaleMin) return 0;
	return (int)(((int64_t)(currentValue - scaleMin) * length) / (scaleMax - scaleMin));
}

uint16_t Bar::fillColor() const{
	if(hasLowLimit && currentValue <= lowLimit) return lowLimitColor;
	if(hasHiLimit && currentValue >= hiLimit) return hiLimitColor;
	return (uint16_t)fgColor;
}

// Paints the track between two fill lengths (from < to), measured from the
// bar's origin: its bottom when vertical, its left side when horizontal.
void Bar::paintSpan(int from, int to, uint16_t color){
	if(to <= from) return;
	const int bw = borderWidth > 0 ? borderWidth : 0;
	if(horizontal) myCanvas->tft->fillRect(x+bw+from, y+bw, to-from, h-2*bw, color);
	else myCanvas->tft->fillRect(x+bw, y+h-bw-to, w-2*bw, to-from, color);
}

bool Bar::checkTouch(Point* p){
	(void)p;
	return true;
}

void Bar::show(){
	visible = true;
	if(!canDraw() || w <= 0 || h <= 0) return;
	Guitft::ScopedWrite write(*myCanvas->tft);
	int bx = x, by = y, bwidth = w, bheight = h;
	for(int i = borderWidth; i > 0 && bwidth > 0 && bheight > 0; --i){
		myCanvas->tft->drawRect(bx++, by++, bwidth, bheight, borderColor);
		bwidth -= 2;
		bheight -= 2;
	}
	const int length = fillLength();
	const uint16_t color = fillColor();
	paintSpan(0, length, color);
	paintSpan(length, track(), (uint16_t)bgColor);
	drawnLength = (int16_t)length;
	drawnColor = color;
}

void Bar::hide(){
	Widget::hide();
	drawnLength = -1;
}

void Bar::update(){
	if(!canDraw()) return;
	if(drawnLength < 0) return show();
	const int length = fillLength();
	const uint16_t color = fillColor();
	if(length == drawnLength && color == drawnColor) return;
	Guitft::ScopedWrite write(*myCanvas->tft);
	if(color != drawnColor){
		// Crossing a limit recolors the whole fill.
		paintSpan(0, length, color);
		paintSpan(length, drawnLength, (uint16_t)bgColor);
	}else if(length > drawnLength){
		paintSpan(drawnLength, length, color);
	}else{
		paintSpan(length, drawnLength, (uint16_t)bgColor);
	}
	drawnLength = (int16_t)length;
	drawnColor = color;
}
