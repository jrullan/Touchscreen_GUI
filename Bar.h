///////////////////////////////////////////////////////////
//  Bar.h
//  A lightweight level bar: a border and a fill, nothing else.
//
//  Use it instead of Gauge when the scale numbers and marks are not wanted
//  (small bars, many bars on a screen) or when the bar must be horizontal.
//  It keeps Gauge's calls (setLimits, setCV, setHiLimit, setLowLimit), so a
//  Gauge can be swapped for a Bar without touching the code that feeds it.
//
//  x,y is the top-left corner and w x h the whole bar, border included
//  (a Gauge draws its bar to the right of its scale; a Bar has no scale).
//  A vertical bar fills from the bottom, a horizontal one from the left.
//
//  No heap use: it derives from Widget, not from Indicator.
///////////////////////////////////////////////////////////

#ifndef BAR_H
#define BAR_H

#include "Canvas.h"
#include "Widget.h"

class Bar : public Widget{
	public:
		Bar();
		Bar(unsigned int width, unsigned int height, unsigned int minLimit, unsigned int maxLimit, bool horizontal = false);

		// Attributes
		unsigned int scaleMin = 0;
		unsigned int scaleMax = 100;
		unsigned int currentValue = 0;
		bool horizontal = false;
		// Used once setHiLimit()/setLowLimit() turned the limit on.
		unsigned int hiLimit = 100;
		unsigned int lowLimit = 0;
		uint16_t hiLimitColor = 0xf800;
		uint16_t lowLimitColor = 0x07e0;

		// Methods
		// sp is accepted and ignored: the same call as Gauge::setLimits.
		void setLimits(unsigned int min, unsigned int sp, unsigned int max);
		void setRange(unsigned int min, unsigned int max);
		// Arduino map() returns long; every integer width goes through one path.
		void setCV(int cv, boolean show = true);
		void setCV(unsigned int cv, boolean show = true);
		void setCV(long cv, boolean show = true);
		unsigned int getCV(){ return currentValue; }
		// The fill takes this color at or past the limit. Off until called.
		void setHiLimit(unsigned int limit, int color);
		void setLowLimit(unsigned int limit, int color);
		void clearLimits();
		void setHorizontal(bool h){ horizontal = h; }

		// Overriden methods
		bool checkTouch(Point* p);
		void show();
		void hide();
		// Repaints only the part of the fill that changed.
		void update();
		// After changing colors, size, position, range or limits.
		void forceUpdate(){ if(visible) show(); }

	private:
		uint16_t drawnColor = 0;
		int16_t drawnLength = -1;	// fill pixels on the display; -1 = not drawn
		bool hasHiLimit = false;
		bool hasLowLimit = false;

		void setCVValue(int64_t cv, boolean show);
		int track() const;			// pixels available to the fill
		int fillLength() const;
		uint16_t fillColor() const;
		void paintSpan(int from, int to, uint16_t color);
};

#endif // BAR_H
