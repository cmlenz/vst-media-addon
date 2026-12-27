// PluginListItem.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		01feb99		Begun
//

#ifndef __PluginListItem_H__
#define __PluginListItem_H__

// Interface Kit
#include <ListItem.h>
// Storage Kit
#include <Path.h>
// Support Kit
#include <String.h>

struct AEffect;

class PluginListItem
	: public BStringItem {

public:							// Ctor/Dtor

								PluginListItem(
									const char *name,
									AEffect *effect,
									BPath path,
									int level = 0,
									bool expanded = true);

	virtual						~PluginListItem();

public:							// BListItem Implementation

	virtual void				DrawItem(
									BView *owner,
									BRect frame,
									bool complete = false);

public:							// Accessors

	BPath						getPath() const
								{ return m_path; }

	BString						getVendor() const
								{ return m_vendor; }

	BString						getProduct() const
								{ return m_product; }

	int32						getCategory() const
								{ return m_category; }

	int32						countInputs() const
								{ return m_numInputs; }

	int32						countOutputs() const
								{ return m_numOutputs; }

	int32						countParameters() const
								{ return m_numParams; }

	int32						countPrograms() const
								{ return m_numPrograms; }

	bool						canMono() const
								{ return m_canMono; }

	bool						canRealTime() const
								{ return m_canRealTime; }

	bool						hasEditor() const
								{ return m_hasEditor; }

	bool						isSupported() const
								{ return m_supported; }

public:							// Friend Functions

	friend int					compareText(
									const void *lValue,
									const void *rValue);

protected:						// Data Members

	friend class PluginListView;

	ino_t						inode;

private:						// Data Members

	BPath						m_path;

	BString						m_vendor;

	BString						m_product;

	int32						m_category;

	int32						m_numInputs;

	int32						m_numOutputs;

	int32						m_numParams;

	int32						m_numPrograms;

	bool						m_canMono;

	bool						m_canRealTime;

	bool						m_hasEditor;

	bool						m_supported;
};

#endif /* __PluginListItem_H__ */
