// PluginListView.h
//
// * PURPOSE
//	 Extends BListView to accept dropped plugin files,
//	 and to let the user drag items out of the list into
//   trash or somewhere else
//
// * HISTORY
//   c.lenz		12may00		Begun
//

#ifndef __PluginListView_H__
#define __PluginListView_H__

// Interface Kit
#include <ListView.h>
// Storage Kit
#include <Directory.h>

class PluginListItem;

class PluginListView
	: public BListView {

public:							// Messages

	enum {

								FILL_PLUGIN_LIST	= 'pLvF',

								PLUGIN_COUNT_CHANGED = 'pLvC',

								SELECTION_CHANGED = 'pLvS'
	};

public:							// Coonstructor/Destructor

								PluginListView(
									BRect frame);

	virtual						~PluginListView();

public:							// BListView Implementation

	virtual bool				InitiateDrag(
									BPoint point,
									int32 index,
									bool wasSelected);

	virtual void				MessageReceived(
									BMessage *message);

	virtual void				MouseMoved(
									BPoint point,
									uint32 transit,
									const BMessage *message);

	virtual void				SelectionChanged();

public:							// Operations

	void						addPlugin(
									entry_ref *ref);

	void						removePlugin(
									PluginListItem *item);

	status_t					findNextPlugin(
									int32 plugID);

	void						setDirectory(
									const BDirectory *dir,
									bool fill = true);

private:						// Internal Operations

	bool						_addPluginItem(
									const BPath *path);

	bool						_removePluginItem(
									PluginListItem *item);

private:						// Data Members

	BDirectory					m_directory;

	bool						m_defocusWhenDone;

	bool						m_inactivateWhenDone;
};

#endif /* __PluginListView_H__ */
