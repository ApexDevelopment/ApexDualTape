#include "DeckEditor.h"
#include "Display.h"
#include "Hardware.h"
#include "TapeTransport.h"
#include "../PluginProcessor.h"

using namespace Hardware;

namespace
{
constexpr int width = 1200, height = 800;
constexpr float speeds[] { 3.75f, 7.5f, 15, 30 };

String parameterText (RangedAudioParameter& param)
{
	const auto id = param.paramID;
	const auto value = param.convertFrom0to1 (param.getValue());
	if (id == "rate") return "FLUTTER RATE  " + String (0.1f * std::pow (1000.0f, value), 2) + " HZ";
	if (id == "wow_rate") return "WOW RATE  " + String (std::pow (4.5f, value) - 1, 2) + " HZ";
	if (id == "speed") return "TAPE SPEED  " + String (value, 2) + " IPS";
	if (id == "azimuth") return "AZIMUTH  " + String (value, 2) + " DEG";
	if (id == "gap" || id == "thick" || id == "spacing") return param.name + "  " + String (value, 3) + " UM";
	if (id == "h_tfreq") return "TONE CROSSOVER  " + param.getCurrentValueAsText();
	if (id == "os_render_mode") return "RENDER  " + param.getCurrentValueAsText();
	if (id == "os_render_factor") return "RENDER OVERSAMPLING  " + param.getCurrentValueAsText();
	if (id == "os_render_like_realtime") return "MATCH LIVE ON RENDER  " + param.getCurrentValueAsText();
	return param.name + "  " + param.getCurrentValueAsText();
}

void branding (Graphics& g)
{
	Graphics::ScopedSaveState save (g);
	g.addTransform (AffineTransform::shear (-0.17f, 0).translated (13, 0));
	const Colour looperStripes[] { Colour (0xffed230c), Colour (0xfffb8102), Colour (0xfff4ae02) };
	int x = 54;
	for (auto stripe : looperStripes)
	{
		g.setColour (stripe);
		g.fillRect (x, 39, 9, 26);
		x += 12;
	}
	legend (g, "APEX", { 98, 30, 132, 43 }, 36, paper, 0.14f, Justification::centredLeft);
	legend (g, "DUAL TAPE", { 57, 68, 216, 62 }, 55, paper, -0.02f, Justification::centredLeft);
}

void chassis (Graphics& g)
{
	g.drawImageAt (panelTexture (width, height, false), 0, 0);
	g.drawImageAt (panelTexture (width, 246, true), 0, 258);
	for (float y : { 0, 256, 502, 797 })
	{
		g.setColour (Colour (0xff0d0d0e));
		g.fillRect (0.0f, y, (float) width, 3.0f);
		g.setColour (Colours::white.withAlpha (0.42f));
		g.fillRect (0.0f, y + 3, (float) width, 1.0f);
	}
	for (int x : { 0, width - 30 })
	{
		bevel (g, { (float) x, 0, 30, height }, Colour (0xff474747), Colour (0xff151516));
		bevel (g, { x + 2.0f, 2, 26, height - 4 }, Colour (0xff272829), Colour (0xff101112));
		for (int y : { 26, 236, 381, 525, 774 })
			screw (g, x + 15.0f, (float) y, 8, (float) (x + y));
	}
	branding (g);
	legend (g, "STEREO TAPE PROCESSOR", { 51, 126, 215, 20 }, 15, Colour (0xffc7c5bf), 0.16f);
	legend (g, "TAPE SPEED    /    IPS", { 50, 166, 216, 20 }, 14, paper, 0.13f);
	for (int x : { 156, 1043 })
	{
		g.setColour (ink.withAlpha (0.4f));
		g.drawVerticalLine (x, 280, 482);
	}
	g.setColour (ink.withAlpha (0.35f));
	g.drawHorizontalLine (426, 179, 1021);
	g.setColour (Colours::black.withAlpha (0.55f));
	g.drawHorizontalLine (649, 47, 1153);
	g.setColour (paper.withAlpha (0.18f));
	g.drawHorizontalLine (650, 47, 1153);
}
}

class DeckEditor::Panel final : public Component, private Timer, private chowdsp::PresetManager::Listener
{
public:
	explicit Panel (ChowtapeModelAudioProcessor& p)
		: proc (p), vts (p.getVTS()), presets (p.getPresetManager())
	{
		setSize (width, height);
		setOpaque (true);
		Graphics g (faceplate);
		chassis (g);
		addAndMakeVisible (transport);
		transport.setBounds (282, 17, 450, 224);
		addAndMakeVisible (display);
		display.setBounds (754, 22, 396, 158);
		addTransportKeys();
		addMainControls (g);
		addEffects (g);
		presets.addListener (this);
		timerCallback();
		startTimerHz (30);
	}

	~Panel() override
	{
		stopTimer();
		presets.removeListener (this);
	}

	void paint (Graphics& g) override { g.drawImageAt (faceplate, 0, 0); }

private:
	Key& key (String text, int x, int y, int w, int h, Key::Finish finish = Key::ebony, bool lamp = false)
	{
		auto& button = *keys.add (new Key (text, finish, lamp));
		addAndMakeVisible (button);
		button.setBounds (x, y, w, h);
		return button;
	}

	Key& toggle (String id, String text, int x, int y, int w)
	{
		auto& button = key (text, x, y, w, 31, Key::ebony, true);
		auto& param = *vts.getParameter (id);
		button.bind (param);
		button.setTitle (param.name);
		button.onClick = [this, &param] { show (parameterText (param)); };
		return button;
	}

	void selector (String id, String text, int x, int w)
	{
		auto& choice = dynamic_cast<AudioParameterChoice&> (*vts.getParameter (id));
		auto& window = *windows.add (new ChoiceWindow (choice));
		addAndMakeVisible (window);
		window.setBounds (x + (w - 52) / 2, 435, 52, 22);
		auto& button = key (text, x, 459, w, 31);
		button.setComponentID (id);
		button.setTitle (choice.name);
		if (id == "os_render_factor" || id == "os_render_mode")
		{
			renderControls.add (&button);
			renderControls.add (&window);
		}
		button.onClick = [this, &choice]
		{
			setParameter (choice, (float) ((choice.getIndex() + 1) % choice.choices.size()));
			show (parameterText (choice));
		};
	}

	void dial (String id, int x, int y, Dial::Kind kind = Dial::small)
	{
		auto& param = dynamic_cast<chowdsp::FloatParameter&> (*vts.getParameter (id));
		auto& slider = *dials.add (new Dial (param, kind, caps));
		addAndMakeVisible (slider);
		const int size = kind == Dial::small ? 68 : 136;
		if (kind == Dial::fader)
			slider.setBounds (x - 48, y - 87, 96, 174);
		else
			slider.setBounds (x - size / 2, y - size / 2, size, size);
	}

	static void setParameter (RangedAudioParameter& param, float value)
	{
		param.beginChangeGesture();
		param.setValueNotifyingHost (param.convertTo0to1 (value));
		param.endChangeGesture();
	}

	void addTransportKeys()
	{
		for (int i = 0; i < 4; ++i)
		{
			auto& button = key (String (speeds[i]), 47 + 55 * i, 192, 55, 40, Key::ivory, true);
			speedKeys[i] = &button;
			button.setTitle (button.getButtonText() + " IPS");
			button.onClick = [this, i] { setParameter (*vts.getParameter ("speed"), speeds[i]); };
		}
		key ("BANK", 754, 192, 76, 40).onClick = [this] { stepPreset (1, true); };
		key ("PREV", 835, 192, 78, 40, Key::ivory).onClick = [this] { stepPreset (-1); };
		key ("NEXT", 913, 192, 78, 40, Key::ivory).onClick = [this] { stepPreset (1); };
		key ("RECALL", 996, 192, 81, 40).onClick = [this]
		{
			if (auto* preset = presets.getCurrentPreset())
				presets.loadPreset (*preset);
			show ("PRESET RECALLED");
		};
		key ("STORE", 1077, 192, 73, 40, Key::vermilion).onClick = [this] { storePreset(); };
	}

	void addMainControls (Graphics& g)
	{
		dial ("ingain", 100, 383, Dial::fader);
		dial ("outgain", 1100, 383, Dial::fader);
		for (int x : { 100, 1100 })
		{
			legend (g, x == 100 ? "INPUT" : "OUTPUT", { x - 48.0f, 268, 96, 26 }, 20, ink);
			legend (g, "dB", { x - 48.0f, 473, 96, 18 }, 15, ink);
		}

		int x = 248;
		for (auto id : { "drive", "sat", "width", "speed", "drywet" })
		{
			auto& param = *vts.getParameter (id);
			dial (id, x, 339, x == 248 ? Dial::drive : Dial::large);
			const auto name = param.name.fromLastOccurrenceOf (" ", false, false).toUpperCase();
			legend (g, name, { x - 78.0f, 395, 156, 26 }, 21, ink);
			x += 176;
		}

		auto heading = [&] (String text, int left, int w)
		{
			legend (g, text, { (float) left, 436, (float) w, 20 }, 14, ink);
		};
		heading ("MODEL", 174, 80);
		toggle ("hyst_onoff", "TAPE", 174, 459, 80);
		selector ("mode", "SOLVER", 254, 75);
		selector ("os_factor", "LIVE", 347, 64);
		selector ("os_mode", "PHASE", 411, 67);
		heading ("RENDER", 478, 82);
		auto& match = toggle ("os_render_like_realtime", "MATCH", 478, 459, 82);
		selector ("os_render_factor", "RENDER", 560, 77);
		selector ("os_render_mode", "PHASE", 637, 67);
		match.onStateChange = [this, &match]
		{
			for (auto* control : renderControls)
				control->setEnabled (! match.getToggleState());
		};
		match.onStateChange();
		selector ("mix_group", "GROUP", 722, 68);
		heading ("STEREO", 790, 155);
		toggle ("mid_side", "M/S", 790, 459, 65);
		toggle ("stereo_makeup", "MAKEUP", 855, 459, 90);
		dial ("stereo_balance", 988, 461);
		legend (g, "BALANCE", { 947, 483, 82, 18 }, 13, ink);
	}

	using Control = std::pair<const char*, const char*>;
	void section (Graphics& g, int x, int y, int w, String power, String title, std::initializer_list<Control> controls)
	{
		toggle (power, title, x + 12, y, 124);
		g.setColour (paper.withAlpha (0.22f));
		if (x != 46)
			g.drawVerticalLine (x, (float) y, y + 118.0f);
		const auto spacing = (w - 14.0f) / controls.size();
		float centre = x + 7 + spacing / 2;
		for (auto [id, text] : controls)
		{
			dial (id, roundToInt (centre), y + 74);
			legend (g, text, { centre - spacing / 2, y + 103.0f, spacing, 23 }, 15, paper);
			centre += spacing;
		}
	}

	void addEffects (Graphics& g)
	{
		section (g, 46, 514, 232, "ifilt_onoff", "FILTERS", { { "ifilt_low", "LOW CUT" }, { "ifilt_high", "HIGH CUT" } });
		toggle ("ifilt_makeup", "MAKEUP", 184, 514, 86);
		section (g, 278, 514, 264, "tone_onoff", "TONE", { { "h_bass", "BASS" }, { "h_tfreq", "X-OVER" }, { "h_treble", "TREBLE" } });
		section (g, 542, 514, 264, "comp_onoff", "COMPRESSION", { { "comp_amt", "AMOUNT" }, { "comp_attack", "ATTACK" }, { "comp_release", "RELEASE" } });
		section (g, 806, 514, 348, "loss_onoff", "HEAD LOSS", { { "gap", "GAP" }, { "thick", "THICKNESS" }, { "spacing", "SPACING" }, { "azimuth", "AZIMUTH" } });
		section (g, 46, 660, 500, "flutter_onoff", "WOW / FLUTTER", { { "wow_rate", "WOW RATE" }, { "wow_depth", "DEPTH" }, { "wow_var", "VARIANCE" }, { "wow_drift", "DRIFT" }, { "rate", "FLUTTER" }, { "depth", "DEPTH" } });
		key ("WOW SYNC", 317, 660, 98, 31).onClick = [this] { syncRate (false); };
		key ("FLUTTER SYNC", 415, 660, 119, 31).onClick = [this] { syncRate (true); };
		section (g, 546, 660, 346, "deg_onoff", "DEGRADE", { { "deg_amt", "AMOUNT" }, { "deg_depth", "DEPTH" }, { "deg_var", "VARIANCE" }, { "deg_env", "ENVELOPE" } });
		toggle ("deg_point1x", "0.1X", 811, 660, 69);
		section (g, 892, 660, 262, "chew_onoff", "CHEW", { { "chew_freq", "FREQ" }, { "chew_depth", "DEPTH" }, { "chew_var", "VARIANCE" } });
	}

	void syncRate (bool flutter)
	{
		int& step = flutter ? flutterStep : wowStep;
		const auto motor = vts.getRawParameterValue ("speed")->load() / (6 * pi);
		const auto beat = (float) proc.getTempo() / 60;
		float hz = flutter ? motor : std::sqrt (motor);
		String source = "TAPE SPEED";
		if (step != 0)
		{
			const auto length = 1 << (step - 1);
			hz = flutter ? beat * 2 / length : beat / ((float) proc.getBeatsPerBar() * length);
			source = flutter ? String ("1/") + String (8 / length) + " NOTE" : String (length) + (length == 1 ? " BAR" : " BARS");
		}
		const auto rate = flutter ? std::log (hz * 10) / std::log (1000.0f) : std::log1p (hz) / std::log (4.5f);
		setParameter (*vts.getParameter (flutter ? "rate" : "wow_rate"), jlimit (0.0f, 1.0f, rate));
		show ((flutter ? "FLUTTER SYNC  " : "WOW SYNC  ") + source);
		step = (step + 1) % 5;
	}

	void stepPreset (int direction, bool bank = false)
	{
		const auto count = presets.getNumPresets();
		if (count < 1 || presets.getCurrentPreset() == nullptr)
			return;
		auto index = presets.getCurrentPresetIndex();
		if (bank)
		{
			const auto currentBank = presets.getCurrentPreset()->getVendor();
			int next = 0;
			for (const auto& entry : presets.getPresetMap())
			{
				if (next > index && entry.second.getVendor() != currentBank)
					break;
				++next;
			}
			index = next % count;
		}
		else
			index = (index + direction + count) % count;
		presets.loadPresetFromIndex (index);
		show (presets.getCurrentPreset()->getVendor() + "  /  " + presets.getCurrentPreset()->getName());
	}

	void storePreset()
	{
		auto folder = presets.getUserPresetPath();
		if (folder == File())
		{
			folder = presets.getUserPresetConfigFile().getSiblingFile ("Presets");
			if (folder.createDirectory().failed())
			{
				show ("PRESET FOLDER ERROR");
				return;
			}
			presets.setUserPresetPath (folder);
		}

		const auto file = folder.getNonexistentChildFile ("Memory " + String (presets.getUserPresets().size() + 1).paddedLeft ('0', 3), ".chowpreset", false);
		if (! folder.hasWriteAccess() || presets.getUserPresetPath() != folder)
		{
			show ("PRESET FOLDER READ ONLY");
			return;
		}
		presets.saveUserPreset (file);
		show (file.existsAsFile() ? "STORED  " + file.getFileNameWithoutExtension() : "STORE FAILED");
	}

	void show (const String& text)
	{
		message = text;
		hold = 55;
	}

	void selectedPresetChanged() override { titleChanged = true; }
	void presetDirtyStatusChanged() override { titleChanged = true; }
	void presetListUpdated() override { titleChanged = true; }

	void updateReadout (float speed)
	{
		if (titleChanged.exchange (false))
		{
			if (const auto* preset = presets.getCurrentPreset())
			{
				const auto index = String (presets.getCurrentPresetIndex() + 1).paddedLeft ('0', 3);
				presetTitle = index + (presets.getIsDirty() ? "* " : "  ") + preset->getName();
				vendor = preset->getVendor();
			}
		}
		if (hold > 0)
			--hold;
		else
			message = vendor + "   " + String (speed, 2) + " IPS   " + vts.getParameter ("mode")->getCurrentValueAsText()
					  + "  " + vts.getParameter ("os_factor")->getCurrentValueAsText();
	}

	void timerCallback() override
	{
		const auto input = proc.takeInputPeak(), output = proc.takeOutputPeak();
		const auto speed = vts.getRawParameterValue ("speed")->load();
		if (input > 0.0001f)
			transport.advance (speed / 30.0f);
		for (int i = 0; i < 4; ++i)
			speedKeys[i]->setToggleState (std::abs (speed - speeds[i]) < 0.001f, dontSendNotification);
		Dial* active = nullptr;
		const auto modulated = proc.supportsParameterModulation();
		for (auto* slider : dials)
		{
			if (modulated)
				slider->refreshModulation();
			if (slider->isMouseOverOrDragging() || (active == nullptr && slider->hasKeyboardFocus (false)))
				active = slider;
		}
		if (active != nullptr)
			show (parameterText (active->parameter));

		updateReadout (speed);
		display.update (presetTitle, message, input, output);
	}

	ChowtapeModelAudioProcessor& proc;
	AudioProcessorValueTreeState& vts;
	chowdsp::PresetManager& presets;
	Image faceplate { Image::RGB, width, height, false };
	Caps caps;
	TapeTransport transport;
	Display display;
	Array<Component*> renderControls;
	OwnedArray<Key> keys;
	OwnedArray<Dial> dials;
	OwnedArray<ChoiceWindow> windows;
	Key* speedKeys[4] {};
	std::atomic<bool> titleChanged { true };
	String presetTitle, vendor, message;
	int hold = 0, flutterStep = 0, wowStep = 0;
};

DeckEditor::DeckEditor (ChowtapeModelAudioProcessor& p)
	: AudioProcessorEditor (p), panel (std::make_unique<Panel> (p))
{
	addAndMakeVisible (*panel);
	setResizable (true, false);
	setResizeLimits (780, 520, 2400, 1600);
	getConstrainer()->setFixedAspectRatio ((double) width / height);
	setSize (width, height);
}

DeckEditor::~DeckEditor() = default;

void DeckEditor::resized()
{
	panel->setTransform (AffineTransform::scale ((float) getWidth() / width, (float) getHeight() / height));
}
