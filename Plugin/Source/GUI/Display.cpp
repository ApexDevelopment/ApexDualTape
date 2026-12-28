#include "Display.h"
#include "Hardware.h"

using namespace Hardware;

namespace
{
// Each column is wired from the least significant bit at the top.
using Glyph = std::array<uint8, 5>;
Glyph glyph (juce_wchar c)
{
	static constexpr Glyph digits[] {
		{ 62, 81, 73, 69, 62 }, { 0, 66, 127, 64, 0 }, { 98, 81, 73, 73, 70 }, { 34, 65, 73, 73, 54 },
		{ 24, 20, 18, 127, 16 }, { 39, 69, 69, 69, 57 }, { 62, 73, 73, 73, 48 }, { 1, 113, 9, 5, 3 },
		{ 54, 73, 73, 73, 54 }, { 6, 73, 73, 73, 62 }
	};
	static constexpr Glyph alphabet[] {
		{ 126, 9, 9, 9, 126 }, { 127, 73, 73, 73, 54 }, { 62, 65, 65, 65, 34 }, { 127, 65, 65, 65, 62 },
		{ 127, 73, 73, 73, 65 }, { 127, 9, 9, 9, 1 }, { 62, 65, 73, 73, 122 }, { 127, 8, 8, 8, 127 },
		{ 0, 65, 127, 65, 0 }, { 32, 64, 65, 63, 1 }, { 127, 8, 20, 34, 65 }, { 127, 64, 64, 64, 64 },
		{ 127, 2, 12, 2, 127 }, { 127, 4, 8, 16, 127 }, { 62, 65, 65, 65, 62 }, { 127, 9, 9, 9, 6 },
		{ 62, 65, 81, 33, 94 }, { 127, 9, 25, 41, 70 }, { 38, 73, 73, 73, 50 }, { 1, 1, 127, 1, 1 },
		{ 63, 64, 64, 64, 63 }, { 31, 32, 64, 32, 31 }, { 63, 64, 56, 64, 63 }, { 99, 20, 8, 20, 99 },
		{ 3, 4, 120, 4, 3 }, { 97, 81, 73, 69, 67 }
	};
	if (c >= 'A' && c <= 'Z') return alphabet[c - 'A'];
	if (c >= '0' && c <= '9') return digits[c - '0'];
	switch (c)
	{
		case ' ': return {};
		case '.': return { 0, 96, 96, 0, 0 };
		case ':': return { 0, 54, 54, 0, 0 };
		case '/': return { 64, 32, 16, 8, 4 };
		case '-': return { 8, 8, 8, 8, 8 };
		case '_': return { 64, 64, 64, 64, 64 };
		case '+': return { 8, 8, 62, 8, 8 };
		case '%': return { 35, 19, 8, 100, 98 };
		case '*': return { 20, 8, 62, 8, 20 };
		case '(': return { 0, 28, 34, 65, 0 };
		case ')': return { 0, 65, 34, 28, 0 };
		case '&': return { 54, 73, 85, 34, 80 };
		case 39: return { 0, 0, 3, 0, 0 };
		default: return { 2, 1, 89, 9, 6 };
	}
}

const Colour amber { 0xffffbc63 };

void matrix (Graphics& g, float x, float y, float pitch, int cells, const String& line)
{
	auto text = line.toUpperCase().paddedRight (' ', cells);
	for (int i = 0; i < cells; ++i)
	{
		for (auto column : glyph (text[i]))
		{
			for (int row = 0; row < 7; ++row)
			{
				const bool lit = (column & (1 << row)) != 0;
				if (lit && pitch >= 2)
				{
					g.setColour (Colour (0x16ffa538));
					g.fillRect (x - 1, y + pitch * row - 1, pitch + 2, pitch + 2);
				}
				g.setColour (lit ? amber : Colour (0xff322214));
				g.fillRect (x, y + pitch * row, pitch - 0.32f, pitch - 0.32f);
			}
			x += pitch;
		}
		x += pitch;
	}
}

void bar (Graphics& g, float y, const String& text, float level)
{
	matrix (g, 20, y, 2, 3, text);
	for (int i = 0; i < 52; ++i)
	{
		const float x = 65.0f + 6 * i;
		const float db = i - 48.0f;
		const auto colour = db >= 0 ? Colour (0xffff5628) : amber;
		const bool lit = db <= level;
		if (lit)
		{
			g.setColour (colour.withAlpha (0.10f));
			g.fillRect (x - 2, y - 2, 9.0f, 18.0f);
		}
		g.setColour (lit ? colour : Colour (0xff402918));
		g.fillRect (x, y, 4.5f, 14.0f);
	}
}
}

void Display::update (const String& preset, const String& detail, float input, float output)
{
	const auto in = jmax (inLevel - 1.5f, Decibels::gainToDecibels (input, -60.0f));
	const auto out = jmax (outLevel - 1.5f, Decibels::gainToDecibels (output, -60.0f));
	if (title == preset && detail == readout && in == inLevel && out == outLevel)
		return;

	title = preset;
	readout = detail;
	inLevel = in;
	outLevel = out;
	repaint();
}

void Display::paint (Graphics& g)
{
	auto area = getLocalBounds().toFloat();
	bevel (g, area, Colour (0xff050506), Colour (0xff86837c), 8);
	bevel (g, area.reduced (2), Colour (0xff070707), Colour (0xff171615), 7);
	bevel (g, area.reduced (7), Colour (0xff0b0807), Colour (0xff25170e), 4);
	g.setGradientFill ({ Colour (0x22ff9225), 200, 70, Colour (0x00ff8414), 399, 70, true });
	g.fillRoundedRectangle (area.reduced (8), 4);
	if (title.length() > 20)
		matrix (g, 20, 26, 2, 30, title);
	else
		matrix (g, 20, 23, 3, 20, title);
	matrix (g, 20, 55, 2, 30, readout);
	g.setColour (Colour (0x88d18840));
	g.fillRect (20, 79, 358, 1);
	for (int db : { -48, -36, -24, -18, -12, -6, 0 })
	{
		const float x = 67.0f + (db + 48) * 6;
		legend (g, String (db), { x - 17, 81, 34, 17 }, 13, amber, 0);
		g.setColour (amber);
		g.fillRect (x, 97.0f, 1.0f, 3.0f);
	}
	legend (g, "dB", { 17, 81, 24, 17 }, 13, amber);
	bar (g, 104, "IN", inLevel);
	bar (g, 126, "OUT", outLevel);
	ColourGradient glass (Colour (0x1afff9ea), 10, 5, Colour (0x00ffffff), 80, 163, false);
	glass.addColour (0.56, Colour (0x0bffffff));
	glass.addColour (0.565, Colour (0x00ffffff));
	g.setGradientFill (glass);
	g.fillRoundedRectangle (area.reduced (6), 4);
}

ChoiceWindow::ChoiceWindow (AudioParameterChoice& param)
	: choice (param), attachment (param, [this] (float) { repaint(); })
{
	setInterceptsMouseClicks (false, false);
}

void ChoiceWindow::paint (Graphics& g)
{
	auto area = getLocalBounds().toFloat();
	bevel (g, area, Colour (0xff676461), Colour (0xffeeeae4));
	bevel (g, area.reduced (1), Colour (0xff0d0b09), Colour (0xff302217));
	if (! isEnabled())
	{
		matrix (g, area.getCentreX() - 11, 4, 2, 2, "--");
		return;
	}
	const auto value = choice.getCurrentChoiceName().upToFirstOccurrenceOf (" ", false, false).removeCharacters (".").substring (0, 3);
	matrix (g, area.getCentreX() - 6 * value.length() + 1, 4, 2, value.length(), value);
}
