// VSTNodeMonitor.h
//
// * PURPOSE
//
// * TODO
//
// * HISTORY
//   c.lenz		31mar00		Begun
//

#ifndef __VSTNodeMonitor_H__
#define __VSTNodeMonitor_H__

// Application Kit
#include <Looper.h>
// Storage Kit
#include <Path.h>

class VSTAddOn;

class VSTNodeMonitor :
	public BLooper {

public:						// Constructor/Destructor

							VSTNodeMonitor(
								const char *path,
								VSTAddOn *addOn);

public:						// BLooper Implementation

	virtual void			MessageReceived(
								BMessage *message);

	virtual bool			QuitRequested();

private:					// Data Members

	BPath					m_path;

	VSTAddOn			   *m_addOn;
};

#endif /*__VSTNodeMonitor_H__*/
