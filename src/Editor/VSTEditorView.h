// VSTEditorView.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		25jan99		Begun
//

#ifndef __VSTEditorView_H__
#define __VSTEditorView_H__

// Interface Kit
#include <View.h>

class BListView;

class VSTPlugin;
class VSTParameterView;
class VerticalFader;
class HorizontalMeter;
class AEffect;

class VSTEditorView :
	public BView {

public:						// Messages

	enum {
							PROGRAM_CHANGED = 'ePCh',

							MUTE_PRESSED = 'eMPr',

							BYPASS_PRESSED = 'eBPr',

							SAVE_PRESSED = 'eSPr'
	};

public:						// Ctor/Dtor

							VSTEditorView(
								BRect frame,
								VSTPlugin *plugIn,
								AEffect *effect);

							~VSTEditorView();

public:						// Static Accessors

	static BRect			NormalBounds()
							{ return s_normalBounds; }

	static BRect			ExpandedBounds()
							{ return s_expandedBounds; }

public:						// BView Implementation

	virtual void			AttachedToWindow();

	virtual void			MessageReceived(
								BMessage *message);

private:					// Internal Operations

	BControl			   *_createMuteButton(
								BRect frame);

	BControl			   *_createBypassButton(
								BRect frame);

	BControl			   *_createSaveButton(
								BRect frame);

private:					// Data Members

	VSTPlugin			   *m_plugIn;

	AEffect				   *m_effect;

	VSTParameterView	   *m_parameterView;

	VerticalFader		   *m_fader;

	HorizontalMeter		   *m_meter;

private:					// Static Data

	static BRect			s_normalBounds;

	static BRect			s_expandedBounds;
};

#endif /*__VSTEditorView_H__*/
