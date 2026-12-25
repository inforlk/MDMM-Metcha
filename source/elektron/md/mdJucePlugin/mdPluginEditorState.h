#pragma once

#include "jucePluginEditorLib/pluginEditorState.h"

#include "juceUiLib/messageBox.h"

#include "juce_core/juce_core.h"

#include <functional>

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
		void addKitMenu(juceRmlUi::Menu& _menu);
		// Saves or deletes a named file; false with a text to show if that failed.
		using NamedAction = std::function<bool(const juce::String& _name, juce::String& _error)>;
		void showError(const juce::String& _error) const;
		void run(const NamedAction& _action, const juce::String& _name) const;
		// Native windows, opened once the Rml menu has closed.
		void chooseName(const juce::String& _title, const juce::File& _folder, const juce::String& _extension,
			const juce::String& _suggestion, NamedAction _save);
		void confirmRemoval(const juce::String& _what, const juce::String& _name, NamedAction _delete);

		std::unique_ptr<genericUI::MessageBox::FileDialog> m_nameDialog;
	};
}
