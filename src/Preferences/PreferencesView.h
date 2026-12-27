// PreferencesView.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		30jan99		Begun
//

#ifndef __PreferencesView_H__
#define __PreferencesView_H__

// Interface Kit
#include <View.h>
// Support Kit
#include <String.h>
// Storage Kit
#include <Path.h>

class PluginListItem;
class PluginListView;

class BBox;
class BButton;
class BListView;
class BTextControl;
class BTextView;
struct AEffect;

class PreferencesView
	: public BView {

public:						// Messages

	enum {

							DEFAULTS_REQUESTED	= 'pVdr',

							REVERT_REQUESTED	= 'pVrr',

							PLUGIN_ADDED		= 'pVpa',

							ADD_PLUGIN			= 'pVap',

							REMOVE_PLUGIN		= 'pVrp',

							SELECT_DIRECTORY 	= 'pVsd',

							DIRECTORY_SELECTED	= 'pVds',

							DIRECTORY_CHANGED	= 'pVdc'
	};

public:						// Ctor/Dtor

							PreferencesView(
								BRect frame);

	virtual					~PreferencesView();

public:						// BView Implementation

	virtual void			AttachedToWindow();

	virtual void			Draw(
								BRect upateRect);

	virtual void			GetPreferredSize(
								float *width,
								float *height);

	virtual void			MessageReceived(
								BMessage *message);

protected:					// Internal Methods

	void					_addButtons();

	void					_addBox();

	void					_drawGeneralInfo();

	void					_drawPluginInfo(
								PluginListItem *item);

	void					_updateInfo(
								PluginListItem *item);

private:					// Data Members

	BPath					m_initialPath;

	BBox *					m_preferencesBox;

	BButton *				m_defaultsButton;
	BButton *				m_revertButton;
	BButton *				m_aboutButton;
	BButton *				m_browseButton;
	BButton *				m_addButton;
	BButton *				m_removeButton;

	PluginListView *		m_listView;
	BTextControl *			m_directoryControl;

	// cached data of the selected plugin
	BBitmap *				m_plugInIcon;
	BString					m_category;
	BString					m_support;
};

#endif /* __PreferencesView_H__ */
