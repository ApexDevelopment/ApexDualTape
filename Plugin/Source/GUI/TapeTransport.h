#pragma once

#include <JuceHeader.h>

class TapeTransport final : public Component
{
public:
	TapeTransport();
	void advance (float inches);
	void paint (Graphics&) override;

private:
	void reel (Graphics&, float x, float angle, float packRadius);
	Image aluminium;
	float left = 0.26f, right = -0.42f;
};
