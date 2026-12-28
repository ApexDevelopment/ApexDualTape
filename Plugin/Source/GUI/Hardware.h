#pragma once

#include <JuceHeader.h>

namespace Hardware
{
using Box = Rectangle<float>;
const Colour paper { 0xffeeeae1 }, ink { 0xff242526 }, orange { 0xffff672c };
constexpr float pi = MathConstants<float>::pi;

void legend (Graphics&, const String&, Box, float height, Colour, float tracking = 0.06f, int alignment = Justification::centred);
void bevel (Graphics&, Box, Colour top, Colour bottom, float radius = 2.0f);
void disc (Graphics&, float x, float y, float radius, Colour light, Colour shade);
void screw (Graphics&, float x, float y, float radius, float angle);
void lamp (Graphics&, float x, float y, bool lit);
Image lathe (int size, Colour base);
Image panelTexture (int width, int height, bool silver);

struct Caps
{
	Image black = lathe (144, Colour (0xff303031));
	Image silver = lathe (200, Colour (0xffc5c3bb));
	Image oxide = lathe (200, Colour (0xffea5422));
};

class Dial final : public Slider
{
public:
	enum Kind { small, large, drive, fader };
	Dial (chowdsp::FloatParameter&, Kind, const Caps&);
	void paint (Graphics&) override;
	void mouseDown (const MouseEvent&) override;
	void refreshModulation();
	chowdsp::FloatParameter& parameter;

private:
	void drawDial (Graphics&, float position);
	void drawFader (Graphics&, float position);
	Kind kind;
	const Caps& caps;
	float lastPosition = -1.0f;
	SliderParameterAttachment attachment;
};

class Key final : public Button
{
public:
	enum Finish { ebony, ivory, vermilion };
	Key (const String& caption, Finish, bool indicator);
	void paintButton (Graphics&, bool over, bool down) override;
	void bind (RangedAudioParameter&);

private:
	Finish finish;
	bool indicator;
	std::unique_ptr<ButtonParameterAttachment> attachment;
};
}
