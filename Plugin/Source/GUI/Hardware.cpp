#include "Hardware.h"

namespace Hardware
{
void legend (Graphics& g, const String& text, Box area, float height, Colour colour, float tracking, int alignment)
{
	static auto typeface = Typeface::createSystemTypefaceFor (BinaryData::RobotoCondensedBold_ttf, BinaryData::RobotoCondensedBold_ttfSize);
	g.setFont (Font (typeface).withHeight (height).withExtraKerningFactor (tracking));
	g.setColour (colour);
	g.drawFittedText (text, area.toNearestInt(), alignment, 1);
}

void bevel (Graphics& g, Box area, Colour top, Colour bottom, float radius)
{
	g.setGradientFill (ColourGradient::vertical (top, area.getY(), bottom, area.getBottom()));
	g.fillRoundedRectangle (area, radius);
}

void disc (Graphics& g, float x, float y, float r, Colour light, Colour shade)
{
	g.setGradientFill ({ light, x - r * 0.45f, y - r, shade, x + r * 0.45f, y + r, false });
	g.fillEllipse (x - r, y - r, r * 2, r * 2);
}

void screw (Graphics& g, float x, float y, float r, float angle)
{
	disc (g, x, y, r, Colour (0xff060708), Colour (0xff888886));
	disc (g, x, y, r - 1, Colour (0xff777775), Colour (0xff151617));
	const auto dx = std::cos (angle) * r * 0.68f, dy = std::sin (angle) * r * 0.68f;
	g.setColour (Colours::white.withAlpha (0.28f));
	g.drawLine (x - dx, y - dy + 0.7f, x + dx, y + dy + 0.7f, r * 0.32f);
	g.setColour (Colour (0xff0b0c0c));
	g.drawLine (x - dx, y - dy, x + dx, y + dy, r * 0.32f);
}

void lamp (Graphics& g, float x, float y, bool lit)
{
	disc (g, x, y, 5, Colour (0xff050505), Colour (0xff85817a));
	disc (g, x, y, 4, Colour (0xff141211), Colour (0xff4e3225));
	if (lit)
	{
		g.setGradientFill ({ orange.withAlpha (0.56f), x, y, orange.withAlpha (0.0f), x + 12, y, true });
		g.fillEllipse (x - 12, y - 12, 24, 24);
		disc (g, x, y, 3.6f, Colour (0xffffeba2), Colour (0xffff4814));
	}
	g.setColour (paper.withAlpha (lit ? 0.95f : 0.3f));
	g.fillEllipse (x - 2, y - 2.5f, 2.8f, 1.5f);
}

static Colour tint (Colour c, float amount)
{
	auto channel = [amount] (int v) { return (uint8) jlimit (0, 255, roundToInt (v + amount)); };
	return Colour (channel (c.getRed()), channel (c.getGreen()), channel (c.getBlue()));
}

Image lathe (int size, Colour base)
{
	Image image (Image::ARGB, size, size, true);
	Image::BitmapData pixels (image, Image::BitmapData::writeOnly);
	Random random (42);
	const auto r = size * 0.5f;
	for (int y = 0; y < size; ++y)
		for (int x = 0; x < size; ++x)
		{
			const float u = x + 0.5f - r, v = y + 0.5f - r;
			const float distance = std::hypot (u, v);
			if (distance >= r)
				continue;

			// Highlights follow the circular machining marks.
			const float a = std::atan2 (v, u);
			const auto glint = std::cos (a * 2 + 1.15f) * 23 + std::cos (a * 4 - 1) * 14 + std::cos (a * 6 - 1.7f) * 13;
			const auto grooves = std::sin (distance * 2.6f) * 9 + (random.nextFloat() - 0.5f) * 12;
			const auto brightness = (glint + grooves) * (base.getRed() < 100 ? 0.38f : 1.0f) - v / r * 11;
			pixels.setPixelColour (x, y, tint (base, brightness).withAlpha (jmin (1.0f, r - distance)));
		}
	return image;
}

Image panelTexture (int width, int height, bool silver)
{
	Image image (Image::RGB, width, height, false);
	Image::BitmapData pixels (image, Image::BitmapData::writeOnly);
	Random random (81);
	for (int y = 0; y < height; ++y)
	{
		const auto grain = (random.nextFloat() - 0.5f) * (silver ? 8 : 2);
		float scratch = 0;
		for (int x = 0; x < width; ++x)
		{
			scratch = scratch * 0.94f + (random.nextFloat() - 0.5f) * 3;
			const auto noise = grain + scratch + (random.nextFloat() - 0.5f) * 9;
			const auto reflection = 9 * std::cos ((float) x / width * 8 - 2) - 18.0f * y / height;
			const auto base = silver ? Colour (0xffd6d3c9) : Colour (0xff343638);
			pixels.setPixelColour (x, y, tint (base, (noise + reflection) * (silver ? 1.0f : 0.6f)));
		}
	}
	return image;
}

Dial::Dial (chowdsp::FloatParameter& param, Kind style, const Caps& images)
	: Slider (param.name), parameter (param), kind (style), caps (images), attachment (param, *this, nullptr)
{
	setComponentID (param.paramID);
	setSliderStyle (kind == fader ? LinearVertical : RotaryHorizontalVerticalDrag);
	setTextBoxStyle (NoTextBox, true, 0, 0);
	setMouseDragSensitivity (kind == small ? 150 : 230);
}

void Dial::mouseDown (const MouseEvent& e)
{
	if (e.mods.isPopupMenu())
	{
		if (auto* editor = findParentComponentOfClass<AudioProcessorEditor>())
			if (auto* host = editor->getHostContext())
				if (auto menu = host->getContextMenuForParameter (&parameter))
					menu->getEquivalentPopupMenu().showMenuAsync (PopupMenu::Options());
		return;
	}
	Slider::mouseDown (e);
}

void Dial::refreshModulation()
{
	const auto position = parameter.convertTo0to1 (parameter.getCurrentValue());
	if (std::abs (position - lastPosition) > 0.001f)
		repaint();
}

void Dial::paint (Graphics& g)
{
	lastPosition = parameter.convertTo0to1 (parameter.getCurrentValue());
	if (kind == fader)
		drawFader (g, lastPosition);
	else
		drawDial (g, lastPosition);
}

void Dial::drawDial (Graphics& g, float position)
{
	const auto x = getWidth() * 0.5f, y = getHeight() * 0.5f;
	const bool compact = kind == small;
	const auto radius = compact ? 23.0f : 48.0f;
	const auto markings = compact && parameter.paramID != "stereo_balance" ? paper : ink;
	const int divisions = compact ? 10 : 30;
	for (int i = 0; i <= divisions; ++i)
	{
		const auto angle = (i / (float) divisions - 0.5f) * 1.5f * pi;
		const auto inner = radius + (compact ? 5 : 7);
		const auto outer = inner + (i % 5 == 0 ? (compact ? 5 : 10) : (compact ? 2.4f : 5));
		g.setColour (markings.withAlpha (i % 5 == 0 ? 1.0f : 0.68f));
		g.drawLine (x + std::sin (angle) * inner, y - std::cos (angle) * inner,
					x + std::sin (angle) * outer, y - std::cos (angle) * outer, i % 5 == 0 ? 2.0f : 1.1f);
	}

	for (int i = 14; i > 0; --i)
	{
		g.setColour (Colours::black.withAlpha (0.127f - i * 0.0086f));
		const auto r = radius * (1.0f + i * 0.023f);
		g.fillEllipse (x + radius * 0.065f - r, y + radius * 0.15f - r, r * 2, r * 2);
	}

	disc (g, x, y, radius + 1, Colour (0xff070707), Colour (0xff555555));
	disc (g, x, y - 1, radius, Colour (0xff545557), Colour (0xff090909));
	const float angle = (position - 0.5f) * 1.5f * pi;
	const int teeth = compact ? 52 : 98;
	for (int i = 0; i < teeth; ++i)
	{
		const auto a = i * (2 * pi / teeth) + angle;
		const auto dx = std::sin (a) * radius, dy = -std::cos (a) * radius;
		g.setColour (Colour (0xff050506));
		g.drawLine (x + dx * 0.81f, y + dy * 0.81f - 3, x + dx, y + dy - 1, compact ? 1.4f : 1.9f);
		g.setColour (Colours::white.withAlpha (0.12f - 0.09f * dy / radius));
		g.drawLine (x + dx * 0.82f + dy * 0.025f, y + dy * 0.82f - dx * 0.025f - 3,
					x + dx + dy * 0.025f, y + dy - dx * 0.025f - 1);
	}

	const float face = radius * 0.84f, cy = y - (compact ? 1.5f : 3.0f);
	disc (g, x, cy, face + 1.5f, Colour (0xff08090a), Colour (0xff202123));
	disc (g, x, cy, face, compact ? Colour (0xff909090) : Colours::white, Colour (0xff292929));
	const auto& cap = compact ? caps.black : (kind == drive ? caps.oxide : caps.silver);
	if (! compact)
	{
		disc (g, x, cy, face - 1.4f, Colour (0xff3c3732), Colour (0xffbebbb5));
		disc (g, x, cy, face - 2.1f, paper, Colour (0xff5f5d5a));
	}
	const auto size = face * 2 - (compact ? 4 : 6);
	g.drawImage (cap, { x - size / 2, cy - size / 2, size, size });
	const float dx = std::sin (angle), dy = -std::cos (angle);
	if (! compact)
	{
		g.setColour (Colour (0x58ffffff));
		g.drawEllipse (x - face + 4, cy - face + 4, face * 2 - 8, face * 2 - 8, 0.9f);
	}
	g.setColour (compact ? paper : Colour (0xff161717));
	g.drawLine (x + dx * face * 0.44f, cy + dy * face * 0.44f,
				x + dx * face * 0.99f, cy + dy * face * 0.99f, compact ? 2.7f : 4.1f);
}

void Dial::drawFader (Graphics& g, float position)
{
	const float x = getWidth() * 0.5f;
	const float margin = (float) getLookAndFeel().getSliderThumbRadius (*this);
	const float travel = getHeight() - margin * 2;
	auto yFor = [&] (float value) { return margin + (1 - value) * travel; };
	for (int db = (int) getMinimum(); db <= (int) getMaximum(); db += 3)
	{
		auto y = yFor (parameter.convertTo0to1 ((float) db));
		g.setColour (ink);
		g.drawLine (x - 18, y, x + 18, y, db == 0 ? 2.5f : 1.0f);
		if (db % 6 == 0)
			legend (g, (db > 0 ? "+" : "") + String (db), { 0, y - 8, x - 20, 16 }, 13, ink, 0);
	}
	Box track (x - 4, margin - 5, 8, travel + 10);
	bevel (g, track.expanded (1.5f), Colour (0xff787671), paper, 4);
	bevel (g, track, Colours::black, ink, 3);
	const auto y = yFor (position);
	Box cap (x - 23, y - 11, 46, 22);
	bevel (g, cap.expanded (2).translated (1, 3), Colours::black, Colours::black.withAlpha (0.2f), 4);
	bevel (g, cap, Colour (0xff6e6e6d), Colour (0xff080909));
	bevel (g, cap.reduced (1.2f), Colour (0xff131414), Colour (0xff474747));
	for (float offset : { -8, -5, 5, 8 })
		bevel (g, { x - 20, y + offset - 1, 40, 2 }, Colours::black, Colour (0xff686868), 0.5f);
	g.setColour (orange);
	g.fillRect (x - 22, y - 1.5f, 44.0f, 3.0f);
}

Key::Key (const String& caption, Finish surface, bool hasLamp)
	: Button (caption), finish (surface), indicator (hasLamp)
{
}

void Key::bind (RangedAudioParameter& parameter)
{
	setComponentID (parameter.paramID);
	setClickingTogglesState (true);
	attachment = std::make_unique<ButtonParameterAttachment> (parameter, *this);
}

void Key::paintButton (Graphics& g, bool over, bool down)
{
	auto area = getLocalBounds().toFloat().reduced (1);
	bevel (g, area, Colour (0xff080808), Colour (0xff838180), 4);
	bevel (g, area.reduced (0.8f), Colours::black, Colour (0xff181818), 3);
	const auto pressed = down || getToggleState();
	auto top = area.reduced (3).translated (0, pressed ? 1 : -1);
	const auto base = finish == ivory ? Colour (0xffdfdcd1) : finish == vermilion ? Colour (0xfff56730) : Colour (0xff3c3d3f);
	const auto surface = over && isEnabled() ? tint (base, 12) : base;
	bevel (g, top.translated (0, pressed ? 1 : 3), surface, tint (base, -55));
	bevel (g, top, tint (surface, 58), tint (surface, -28));
	bevel (g, top.reduced (1), tint (surface, pressed ? -14 : 13), tint (surface, pressed ? 2 : -10));
	g.setColour (Colours::white.withAlpha (pressed ? 0.07f : 0.26f));
	g.drawHorizontalLine (roundToInt (top.getY() + 1), top.getX() + 2, top.getRight() - 2);
	if (indicator)
	{
		lamp (g, top.getX() + 11, top.getCentreY(), getToggleState());
		top.removeFromLeft (16);
	}
	legend (g, getButtonText(), top.reduced (3, 0), getHeight() >= 35 ? 16 : 14,
			(finish == ebony ? paper : ink).withAlpha (isEnabled() ? 1.0f : 0.44f), 0.045f);
}
}
