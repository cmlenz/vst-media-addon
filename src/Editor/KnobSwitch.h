// KnobSwitch.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		02feb2000		Begun
//

#ifndef __KnobSwitch_H__
#define __KnobSwitch_H__

#include <Control.h>

class BBitmap;

class KnobSwitch
	: public BControl {

public:							// Messages

	enum {
								PRESSED = 'eKPr'
	};

public:							// Constants

	enum {
                                UP_STATE,
                                MID_STATE,
                                DOWN_STATE
	};

public:							// Ctor/Dtor

								KnobSwitch(
									BRect frame,
									const char *name,
									uint32 resizeMask = B_FOLLOW_LEFT | B_FOLLOW_TOP,
									uint32 flags = B_WILL_DRAW | B_NAVIGABLE);

	virtual						~KnobSwitch();

public:							// BControl Implementation

	virtual void				MouseMoved(
									BPoint where,
									uint32 transit,
									const BMessage *message);

	virtual void				Draw(
									BRect updateRect);

	virtual void				MouseDown(
									BPoint point);

	virtual void				MouseUp(
									BPoint point);

	// make sure that we redraw after the keyboard changes our state
	virtual void				KeyDown(
									const char *bytes,
									int32 numBytes);

	virtual void				GetPreferredSize(
									float *width,
									float *height);

	virtual void				AttachedToWindow();

	// make sure that m_state stays consistent
	virtual void				SetValue(
									int32 value);

private:

	int32						_getStateForPosition(
									BPoint point);

private:						// Data Members

	BBitmap					   *m_upBitmap;
	BBitmap					   *m_midBitmap;
	BBitmap					   *m_downBitmap;
	BBitmap					   *m_disabledBitmap;

	bool						m_pressed;

	int32						m_state;
	int32						m_stateWhenPressed;

	bool						m_movedSinceClick;

	BPoint						m_clickPoint;
};

#endif /* __KnobSwitch_H__ */
