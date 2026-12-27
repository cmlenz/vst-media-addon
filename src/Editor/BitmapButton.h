// BitmapButton.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		28feb2000		Begun
//

#ifndef __BitmapButton_H__
#define __BitmapButton_H__

#include <Control.h>

class BBitmap;

class BitmapButton
	: public BControl {

public:							// Ctor/Dtor

								BitmapButton(
									BRect frame,
									const char *name,
									BMessage *message,
									BBitmap *onBitmap,
									BBitmap *offBitmap,
									BBitmap *onPressedBitmap,
									BBitmap *offPressedBitmap);

								BitmapButton(
									BRect frame,
									const char *name,
									BMessage *message,
									BBitmap *enabledBitmap,
									BBitmap *disabledBitmap,
									BBitmap *pressedBitmap);

	virtual						~BitmapButton();

public:							// BControl Implementation

	virtual void				AttachedToWindow();

	virtual void				Draw(
									BRect updateRect);

	virtual void				GetPreferredSize(
									float *width,
									float *height);

	virtual void				MouseDown(
									BPoint point);

	virtual	void				MouseMoved(
									BPoint point,
									uint32 transit,
									const BMessage *message);

	virtual	void				MouseUp(
									BPoint point);

private:						// Data Members

	BBitmap					   *m_onBitmap;
	BBitmap					   *m_offBitmap;
	BBitmap					   *m_onPressedBitmap;
	BBitmap					   *m_offPressedBitmap;

	BRect						m_preferredSize;

	bool						m_pressed;
	bool						m_tracking;
};

#endif /* __BitmapButton_H__ */
