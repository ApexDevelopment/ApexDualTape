#include "PluginProcessor.h"

class DeckEditorTest final : public UnitTest
{
public:
	DeckEditorTest() : UnitTest ("DeckEditorTest") {}

	void runTest() override
	{
		std::unique_ptr<ChowtapeModelAudioProcessor> plugin (static_cast<ChowtapeModelAudioProcessor*> (
			createPluginFilterOfType (AudioProcessor::wrapperType_Standalone)));
		std::unique_ptr<AudioProcessorEditor> editor (plugin->createEditorIfNeeded());
		auto& state = plugin->getVTS();

		beginTest ("Speed keys, host automation and recall share the same tape speed");
		auto* speed = dynamic_cast<Slider*> (find (*editor, "speed"));
		if (expectControl (speed, "speed"))
		{
			auto& parameter = *state.getParameter ("speed");
			press (*editor, "7.5");
			expectWithinAbsoluteError (speed->getValue(), 7.5, 0.001);
			parameter.setValueNotifyingHost (parameter.convertTo0to1 (22.0f));
			expectWithinAbsoluteError (speed->getValue(), 22.0, 0.001);
			press (*editor, "RECALL");
			expectWithinAbsoluteError (speed->getValue(), 15.0, 0.001);
		}

		beginTest ("Changing a bank keeps oversampling but recalls the preset's tape settings");
		auto& factor = *state.getParameter ("os_factor");
		auto& tape = *state.getParameter ("hyst_onoff");
		const auto initialFactor = factor.getValue();
		const auto initialTape = tape.getValue();
		press (*editor, "os_factor");
		press (*editor, "hyst_onoff");
		const auto newFactor = factor.getValue();
		expect (newFactor != initialFactor);
		press (*editor, "os_render_like_realtime");
		press (*editor, "os_render_factor");
		expectEquals (state.getParameter ("os_render_factor")->getValue(), newFactor);
		expect (tape.getValue() != initialTape);
		const auto vendor = plugin->getPresetManager().getCurrentPreset()->getVendor();
		press (*editor, "BANK");
		expect (plugin->getPresetManager().getCurrentPreset()->getVendor() != vendor);
		expectEquals (factor.getValue(), newFactor);
		press (*editor, "PREV");
		expectEquals (plugin->getPresetManager().getCurrentPreset()->getVendor(), vendor);
		plugin->setCurrentProgram (0);
		expectEquals (tape.getValue(), initialTape);

		beginTest ("STORE captures the last edit even before the parameter tree refreshes");
		auto& presets = plugin->getPresetManager();
		presets.setUserPresetConfigFile ("ApexDualTapeTest-" + Uuid().toString() + "/config.txt");
		press (*editor, "3.75");
		press (*editor, "STORE");
		expectEquals ((int) presets.getUserPresets().size(), 1);
		press (*editor, "30");
		press (*editor, "RECALL");
		expectWithinAbsoluteError (state.getRawParameterValue ("speed")->load(), 3.75f, 0.001f);
		presets.getUserPresetConfigFile().getParentDirectory().deleteRecursively();

		plugin->editorBeingDeleted (editor.get());
	}

private:
	static Component* find (Component& root, const String& id)
	{
		for (auto* child : root.getChildren())
		{
			if (child->getComponentID() == id || child->getName() == id)
				return child;
			if (auto* result = find (*child, id))
				return result;
		}
		return nullptr;
	}

	bool expectControl (Component* component, const String& id)
	{
		expect (component != nullptr, "Missing control " + id);
		return component != nullptr;
	}

	void press (Component& editor, const String& id)
	{
		auto* button = dynamic_cast<Button*> (find (editor, id));
		if (expectControl (button, id))
		{
			button->triggerClick();
			MessageManager::getInstance()->runDispatchLoopUntil (50);
		}
	}
};

static DeckEditorTest deckEditorTest;
