#pragma once

#include <JuceHeader.h>

class Display final : public Component
{
public:
	void update (const String& preset, const String& detail, float input, float output);
	void paint (Graphics&) override;

private:
	String title, readout;
	float inLevel = -60, outLevel = -60;
};

class ChoiceWindow final : public Component
{
public:
	explicit ChoiceWindow (AudioParameterChoice&);
	void paint (Graphics&) override;

private:
	AudioParameterChoice& choice;
	ParameterAttachment attachment;
};
