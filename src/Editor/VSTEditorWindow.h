// VSTEditorWindow.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		13jan99		Begun
//

#ifndef __VSTEditorWindow_H__
#define __VSTEditorWindow_H__

// Interface Kit
#include <Window.h>

class AEffect;
class VSTPlugin;
class BMessageRunner;

class VSTEditorWindow : public BWindow {

public:						// Constants

	static const BRect		VST_INIT_RECT;

public:						// Ctor/Dtor

							VSTEditorWindow(
								const char *title,
								AEffect *effect,
								VSTPlugin *plugIn);

							~VSTEditorWindow();

public:						// BWindow Implementation

	virtual void			Hide();

	virtual void			MessageReceived(
								BMessage *message);

	virtual void			Minimize(
								bool minimize);

	virtual void			Quit();

	virtual bool			QuitRequested();

	virtual void			Show();

	virtual void			Zoom(
								BPoint origin,
								float width,
								float height);

private:					// Internal Operations

	void					_startEditor();

private:					// Data Members

	VSTPlugin			   *m_plugIn;

	AEffect				   *m_effect;

	BView				   *m_view;

	BMessageRunner		   *m_messageRunner;
};

#endif /*__VSTEditorWindow_H__*/
