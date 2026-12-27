// HorizontalMeter.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		27feb2000		Begun
//

#ifndef __HorizontalMeter_H__
#define __HorizontalMeter_H__

// Application Kit
#include <MessageRunner.h>
// Interface Kit
#include <Control.h>
// Support Kit
#include <Locker.h>

class HorizontalMeter
	: public BView {

public:							// Ctor/Dtor

								HorizontalMeter(
									BRect frame);

	virtual						~HorizontalMeter();

public:							// Accessors

	void						addPeak(
									float value);

	void						setEnabled(
									bool enabled)
								{ m_enabled = enabled; }

	bool						isEnabled() const
								{ return m_enabled; }

public:							// Operations

	// turn on/off metering
	void						activate(
									bool active = true);

	// set the update speed of the meter (in Hz)
	void						setPulseRate(
									float rate);

public:							// BControl Implementation

	virtual void				AttachedToWindow();

	virtual void				Draw(
									BRect updateRect);

	virtual void				MessageReceived(
									BMessage *message);

protected:						// Internal Operations

	// turn on/off metering
	void						_updateBitmap();

private:						// Internal Constants

	enum messages {
								CALCULATE_AVERAGE = 'hmtA'
	};

	//	indexes into 8 bit color map
	enum colors {
								BG_COLOR = 0,
								SEGMENT_COLOR = 9,
								LIT_COLOR = 55,
								PEAK_COLOR = 55 + 32,
								CLIP_COLOR = 42
	};

	static const bigtime_t		AVERAGE_INTERVAL;

	static const float			MARGIN;

private:						// Data Members

	BMessageRunner *			m_messageRunner;
	BBitmap	*					m_bitmap;
	int							m_width;

	float						m_peak;
	float						m_average;

	bool						m_active;
	bool						m_enabled;
};

#endif /* __HorizontalMeter_H__ */
