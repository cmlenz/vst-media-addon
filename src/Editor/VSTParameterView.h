// VSTParameterView.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		25jan99		Begun
//

#ifndef __VSTParameterView_H__
#define __VSTParameterView_H__

// Interface Kit
#include <ListView.h>

class VSTPlugin;

class VSTParameterView :
	public BListView {

public:						// Messages

	enum {
							PARAMETER_CHANGED = 'eDVa',

							PARAMETER_SELECTED = 'ePSl',

							SCROLL_LIST  = 'eSLi'
	};

public:						// Ctor/Dtor

							VSTParameterView(
								BRect frame,
								VSTPlugin *plugIn);

							~VSTParameterView();

public:						// BView Implementation

	virtual void			AttachedToWindow();

	virtual void			KeyDown(
								const char *bytes,
								int32 numBytes);

	virtual void			MakeFocus(
								bool focused);

	virtual void			MessageReceived(
								BMessage *message);

	virtual void			MouseDown(
								BPoint point);

	virtual void			MouseMoved(
								BPoint point,
								uint32 transit,
								const BMessage *message);

	virtual void			MouseUp(
								BPoint point);

private:					// Data Members

	VSTPlugin			   *m_plugIn;

	bool					m_draggingParameter;

	bool					m_fineGrained;

	BPoint					m_lastDragPoint;

	bool					m_draggingList;

private:					// Static Data

	static float			s_keyStepSize;
};

#endif /*__VSTParameterView_H__*/
