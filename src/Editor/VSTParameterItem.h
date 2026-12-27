// VSTParameterItem.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		25jan99		Begun
//

#ifndef __VSTParameterItem_H__
#define __VSTParameterItem_H__

// Interface Kit
#include <ListItem.h>

class VSTPlugin;

class VSTParameterItem :
	public BListItem {

public:						// Ctor/Dtor

							VSTParameterItem(
								int32 parameterID,
								BString name,
								BString label,
								BString display);

							~VSTParameterItem();

public:						// BListItem Implementation

	virtual void			DrawItem(
								BView *owner,
								BRect itemRect,
								bool drawEverything = false);

	virtual void			Update(
								BView *owner,
								const BFont *font);

public:						// Accessors

	virtual void			updateParameterDisplay(
								BView *owner,
								BString display);

private:					// Data Members

	int32					m_parameterID;

	char				   *m_name;
	char				   *m_label;
	char				   *m_display;

	BPoint					m_displayOffset;
};

#endif /*__VSTParameterItem_H__*/
