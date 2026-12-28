#include "ScreenshotHelper.h"
#include "../PluginProcessor.h"

ScreenshotHelper::ScreenshotHelper()
{
	commandOption = "--screenshots";
	argumentDescription = "--screenshots --out=[DIR]";
	shortDescription = "Render the plugin editor";
	command = [] (const ArgumentList& args)
	{
		auto folder = args.containsOption ("--out") ? args.getExistingFolderForOption ("--out") : File::getCurrentWorkingDirectory();
		std::unique_ptr<AudioProcessor> plugin (createPluginFilterOfType (AudioProcessor::wrapperType_Standalone));
		plugin->prepareToPlay (48000.0, 1024);
		std::unique_ptr<AudioProcessorEditor> editor (plugin->createEditorIfNeeded());
		MidiBuffer midi;
		AudioBuffer<float> buffer (2, 1024);
		for (int block = 0; block < 10; ++block)
		{
			for (int i = 0; i < buffer.getNumSamples(); ++i)
			{
				const auto sample = 0.7f * std::sin (MathConstants<float>::twoPi * (float) (block * 1024 + i) / 240.0f);
				for (int ch = 0; ch < 2; ++ch)
					buffer.setSample (ch, i, sample);
			}
			plugin->processBlock (buffer, midi);
		}

		MessageManager::getInstance()->runDispatchLoopUntil (60);
		auto image = editor->createComponentSnapshot (editor->getLocalBounds());
		plugin->editorBeingDeleted (editor.get());
		editor.reset();
		plugin->releaseResources();

		auto file = folder.getChildFile ("ApexDualTape.png");
		MemoryOutputStream png;
		if (! PNGImageFormat().writeImageToStream (image, png) || ! file.replaceWithData (png.getData(), png.getDataSize()))
			ConsoleApplication::fail ("Cannot write " + file.getFullPathName());
	};
}
