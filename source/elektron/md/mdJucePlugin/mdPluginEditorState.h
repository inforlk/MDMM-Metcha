#pragma once

#include "jucePluginEditorLib/pluginEditorState.h"

#include "juceUiLib/messageBox.h"

#include "juce_core/juce_core.h"

namespace mdJucePlugin
{
	class AudioPluginAudioProcessor;

	class PluginEditorState : public jucePluginEditorLib::PluginEditorState
	{
	public:
		explicit PluginEditorState(AudioPluginAudioProcessor& _processor);

	private:
		jucePluginEditorLib::Editor* createEditor(const jucePluginEditorLib::Skin& _skin) override;
		void initContextMenu(juceRmlUi::Menu& _menu) override;
		void addStartupMemoryMenu(juceRmlUi::Menu& _menu);
		void addPanelMenu(juceRmlUi::Menu& _menu);
		void showStartupMemoryError(const juce::String& _error) const;
		void chooseStartupMemoryName();
		void confirmStartupMemoryRemoval(const juce::String& _name);

		std::unique_ptr<genericUI::MessageBox::FileDialog> m_startupMemoryDialog;
	};
}
