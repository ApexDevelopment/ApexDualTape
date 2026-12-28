#include "TapeTransport.h"
#include "Hardware.h"

using namespace Hardware;

TapeTransport::TapeTransport() : aluminium (lathe (400, Colour (0xffb3b1ad))) {}

void TapeTransport::advance (float inches)
{
	left = std::fmod (left - inches / 3.0f, 2 * pi);
	right = std::fmod (right - inches / 2.3f, 2 * pi);
	repaint();
}

static Path openings (float angle)
{
	Path windows;
	for (int i = 0; i < 3; ++i)
	{
		const auto a = angle + i * 2 * pi / 3;
		Path slot;
		slot.startNewSubPath (-28, -69);
		slot.cubicTo (-11, -76, 11, -76, 28, -69);
		slot.quadraticTo (36, -66, 31, -58);
		slot.lineTo (21, -40);
		slot.quadraticTo (18, -35, 12, -37);
		slot.quadraticTo (0, -41, -12, -37);
		slot.quadraticTo (-18, -35, -21, -40);
		slot.lineTo (-31, -58);
		slot.quadraticTo (-36, -66, -28, -69);
		slot.closeSubPath();
		windows.addPath (slot, AffineTransform::rotation (a));
	}
	return windows;
}

void TapeTransport::reel (Graphics& g, float x, float angle, float packRadius)
{
	Graphics::ScopedSaveState save (g);
	g.addTransform (AffineTransform::translation (x, 98));
	disc (g, 0, 3, 94, Colour (0xff000000), Colour (0xff090909));
	disc (g, 0, 0, 91, paper, Colour (0xff373635));
	disc (g, 0, 0, 89, Colour (0xff3d3c3a), Colour (0xffefeeea));
	g.drawImage (aluminium, { -87, -87, 174, 174 });
	g.setColour (Colour (0x88696965));
	g.drawEllipse (-83, -83, 166, 166, 0.8f);
	const auto windows = openings (angle);
	g.setColour (Colour (0xbaffffff));
	g.strokePath (windows, PathStrokeType (2.4f), AffineTransform::translation (0, 0.9f));
	g.setColour (Colour (0xff373636));
	g.strokePath (windows, PathStrokeType (1.6f));

	{
		Graphics::ScopedSaveState clip (g);
		g.reduceClipRegion (windows);
		g.fillAll (Colour (0xff111212));
		disc (g, 0, 0, packRadius, Colour (0xff321e1b), Colour (0xff7b4330));
		for (float r = 34; r < packRadius; r += 1.8f)
		{
			g.setColour (Colour (0x990d0806));
			g.drawEllipse (-r, -r, 2 * r, 2 * r, 0.85f);
		}
		g.setGradientFill ({ Colour (0x30ffac65), -39, -57, Colour (0x00753b27), 12, -27, true });
		g.fillAll();
		g.setColour (Colour (0x99050404));
		g.strokePath (windows, PathStrokeType (7), AffineTransform::translation (0.5f, 2));
	}

	for (int i = 0; i < 3; ++i)
	{
		Graphics::ScopedSaveState rotate (g);
		g.addTransform (AffineTransform::rotation (angle + (2 * i + 1) * pi / 3));
		screw (g, 0, -35, 3.6f, i * 1.75f);
		if (i == 0)
		{
			g.setColour (Colour (0xffbe4823));
			g.fillRect (-4, -82, 8, 37);
			g.setColour (ink);
			g.fillRect (6, -82, 2, 37);
		}
		else
			legend (g, i == 1 ? "APEX" : "10.5", { -22, -69, 44, 15 }, 12, ink, 0.14f);
	}

	g.setColour (Colour (0x60211f1e));
	g.fillEllipse (-28, -25, 60, 60);
	disc (g, 0, 0, 29, Colour (0xff444342), paper);
	disc (g, 0, 0, 27, Colour (0xff111111), Colour (0xff262628));
	disc (g, 0, -1, 23, Colour (0xff515150), Colour (0xff090909));
	for (int i = 0; i < 3; ++i)
	{
		const float a = angle + i * 2 * pi / 3;
		disc (g, 15 * std::sin (a), -15 * std::cos (a), 4.7f, Colour (0xff080808), Colour (0xff7a7876));
		disc (g, 15 * std::sin (a), -15 * std::cos (a), 4, Colours::black, Colour (0xff141414));
	}
	disc (g, 0, -1, 10, paper, Colour (0xff3b3a37));
	g.drawImage (aluminium, { -8, -10, 16, 16 });
	disc (g, 0, -2, 4, Colour (0xff3d3c39), paper);
}

void TapeTransport::paint (Graphics& g)
{
	auto area = getLocalBounds().toFloat();
	bevel (g, area, Colour (0xff090909), Colour (0xff878785), 10);
	bevel (g, area.reduced (2), Colour (0xff080808), Colour (0xff181919), 9);
	bevel (g, area.reduced (6), Colour (0xff080808), Colour (0xff2b2c2c), 6);
	g.setColour (Colour (0xff130d0b));
	g.drawLine (26, 111, 49, 211, 3);
	g.drawLine (49, 211, 401, 211, 3);
	g.drawLine (401, 211, 419, 111, 3);
	for (float x : { 49, 401 })
	{
		disc (g, x, 198, 14, Colours::black, ink);
		disc (g, x, 198, 10, paper, Colour (0xff444443));
		screw (g, x, 198, 6, 0.6f);
	}
	reel (g, 116, left, 79);
	reel (g, 334, right, 61);
	bevel (g, { 155, 155, 143, 66 }, Colour (0x33000000), Colour (0x96000000), 9);
	bevel (g, { 158, 157, 134, 60 }, Colour (0xff151616), Colour (0xff080808), 6);
	bevel (g, { 160, 158, 130, 54 }, Colour (0xff797978), Colour (0xff080909), 5);
	bevel (g, { 161, 160, 128, 50 }, Colour (0xff323334), Colour (0xff181919), 4);
	for (float x : { 172, 278 })
		screw (g, x, 185, 5, x);
	for (int i = 0; i < 11; ++i)
		bevel (g, { 189.0f + 7 * i, 174, 3, 22 }, Colours::black, Colour (0xff0b0c0c), 1.5f);

	// Front glass.
	Path glass;
	glass.addRoundedRectangle (area.reduced (5), 6);
	g.reduceClipRegion (glass);
	ColourGradient reflection (Colour (0x2affffff), 0, 0, Colour (0x02ffffff), 400, 158, false);
	reflection.addColour (0.33, Colour (0x05ffffff));
	reflection.addColour (0.335, Colour (0x1bffffff));
	reflection.addColour (0.5, Colour (0x03ffffff));
	reflection.addColour (0.83, Colour (0x03ffffff));
	reflection.addColour (0.835, Colour (0x0dffffff));
	g.setGradientFill (reflection);
	g.fillAll();
	g.setGradientFill (ColourGradient::vertical (Colour (0xaf000000), 4, Colours::transparentBlack, 29));
	g.fillRect (area.removeFromTop (30));
}
