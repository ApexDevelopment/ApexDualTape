#pragma once

#include <JuceHeader.h>

class ChowtapeModelAudioProcessor;

class DeckEditor final : public AudioProcessorEditor
{
public:
	explicit DeckEditor (ChowtapeModelAudioProcessor&);
	~DeckEditor() override;
	void resized() override;

private:
	class Panel;
	std::unique_ptr<Panel> panel;
};
