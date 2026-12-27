// AboutView.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		30jan2000		Begun
//

#ifndef __AboutView_H__
#define __AboutView_H__

// Interface Kit
#include <View.h>

class AboutView
	: public BView {

public:							// Messages

	enum {
								WINDOW_CLOSED = 'pAwc'
	};

public:							// Ctor/Dtor

								AboutView();

	virtual						~AboutView();

public:							// BView Implementation

	virtual void				Draw(
									BRect updateRect);

private:						// Internal Constants

	static const BRect			DEFAULT_SIZE;
};

#endif /* __AboutView_H__ */
