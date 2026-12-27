// VerticalFader.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		27feb2000		Begun
//

#ifndef __VerticalFader_H__
#define __VerticalFader_H__

#include <Control.h>

class BBitmap;

class VerticalFader
	: public BControl {

public:							// Messages

	enum {
								PARAMETER_CHANGED = 'eFPc',

								DRAGGED = 'eFDr'
	};

public:							// Ctor/Dtor

								VerticalFader(
									BRect frame);

	virtual						~VerticalFader();

public:							// Accessors

	bool						setValue(
									float value);

	float						getValue() const
								{ return m_value; }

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

	BBitmap					   *m_handleBitmap;
	BBitmap					   *m_bodyBitmap;
	BBitmap					   *m_greenBodyBitmap;
	BBitmap					   *m_disabledBodyBitmap;

	BRect						m_preferredSize;

	BRect						m_innerRect;
	BRect						m_handleRect;

	float						m_value;
};

#endif /* __VerticalFader_H__ */
