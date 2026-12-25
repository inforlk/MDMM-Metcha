#include "mdPluginEditorState.h"

#include "mdEditor.h"
#include "mdPluginProcessor.h"
#include "mdProductSkinPolicy.h"
#include "mdStandaloneRendererPolicy.h"

#include "mdProductSkins.h"

#include "juce_events/juce_events.h"
#include "jucePluginEditorLib/rendererPreferenceKeys.h"
#include "juceRmlUi/rmlMenu.h"

namespace mdJucePlugin
{
	PluginEditorState::PluginEditorState(AudioPluginAudioProcessor& _processor)
		: jucePluginEditorLib::PluginEditorState(_processor, _processor.getController(),
			productSkins(_processor.getModel()))
	{
		#if JUCE_MAC
		constexpr bool isMacOS = true;
		#else
		constexpr bool isMacOS = false;
		#endif

		auto& config = _processor.getConfig();
		using namespace jucePluginEditorLib;
		if(shouldRemoveLegacyStandaloneSoftwareRenderer(isMacOS,
			juce::JUCEApplicationBase::isStandaloneApp(),
			_processor.getForceSoftwareRendererForSession().has_value(),
			config.getBoolValue(forceSoftwareRendererUserSelectedKey, false),
			config.containsKey(forceSoftwareRendererKey),
			config.getBoolValue(forceSoftwareRendererKey, false)))
		{
			config.removeValue(forceSoftwareRendererKey);
			config.saveIfNeeded();
		}

		const auto configuredSkin = readSkinFromConfig();
		if(configuredSkin.isValid() && isSkinCompatible(_processor.getModel(),
			configuredSkin.displayName, configuredSkin.filename))
		{
			loadSkin(configuredSkin);
			return;
		}

		const auto* const defaultSkin = defaultSkinName(_processor.getModel());

		for(const auto& skin : getIncludedSkins())
		{
			if(skin.displayName == defaultSkin)
			{
				loadSkin(skin);
				return;
			}
		}

		loadDefaultSkin();
	}

	jucePluginEditorLib::Editor* PluginEditorState::createEditor(const jucePluginEditorLib::Skin& _skin)
	{
		return new Editor(m_processor, _skin);
	}

	void PluginEditorState::addStartupMemoryMenu(juceRmlUi::Menu& _menu)
	{
		auto& processor = static_cast<AudioPluginAudioProcessor&>(m_processor);
		if(!processor.supportsStartupMemory())
			return;

		const auto selected = processor.getSelectedStartupMemory();
		const auto names = processor.getStartupMemories();
		juceRmlUi::Menu startup;
		const auto addSelection = [&](const juce::String& _text, const juce::String& _name)
		{
			startup.addEntry(_text.toStdString(), true, _name == selected, [this, &processor, _name]
			{
				juce::String error;
				if(!processor.selectStartupMemory(_name, error))
					showStartupMemoryError(error);
			});
		};
		addSelection("Factory memory", {});
		for(const auto& name : names)
			addSelection(name, name);
		startup.addSeparator();
		// Native windows open after the Rml menu has closed.
		startup.addEntry("Save this machine's memory as...", [this]
		{
			juce::MessageManager::callAsync([this] { chooseStartupMemoryName(); });
		});
		if(!names.isEmpty())
		{
			juceRmlUi::Menu remove;
			for(const auto& name : names)
			{
				remove.addEntry(name.toStdString(), [this, name]
				{
					juce::MessageManager::callAsync([this, name] { confirmStartupMemoryRemoval(name); });
				});
			}
			startup.addSubMenu("Delete", std::move(remove));
		}
		_menu.addSubMenu("New instances start with", std::move(startup));
	}

	void PluginEditorState::showStartupMemoryError(const juce::String& _error) const
	{
		genericUI::MessageBox::showOk(genericUI::MessageBox::Icon::Warning,
			m_processor.getProperties().name, _error.toStdString(), getUiRoot());
	}

	void PluginEditorState::chooseStartupMemoryName()
	{
		auto& processor = static_cast<AudioPluginAudioProcessor&>(m_processor);
		const auto folder = processor.getStartupMemoryFolder();
		folder.createDirectory();
		const auto selected = processor.getSelectedStartupMemory();

		genericUI::MessageBox::FileDialogDesc desc;
		desc.title = "Name this memory";
		desc.initialPath = folder.getChildFile((selected.isEmpty() ? juce::String("My memory") : selected)
			+ ".state").getFullPathName().toStdString();
		desc.patterns = "*.state";
		desc.flags = juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
			| juce::FileBrowserComponent::warnAboutOverwriting;
		m_startupMemoryDialog = genericUI::MessageBox::showFileDialog(desc,
			[this, &processor, folder](const std::vector<std::string>& _files)
			{
				if(_files.empty())
					return;
				const juce::File file(juce::String::fromUTF8(_files.front().c_str()));
				if(file.getParentDirectory() != folder)
				{
					showStartupMemoryError("Startup memories have to stay in this folder:\n\n"
						+ folder.getFullPathName());
					return;
				}
				const auto name = file.hasFileExtension(".state")
					? file.getFileNameWithoutExtension() : file.getFileName();
				juce::String error;
				if(!processor.saveStartupMemory(name, error))
					showStartupMemoryError(error);
			});
	}

	void PluginEditorState::confirmStartupMemoryRemoval(const juce::String& _name)
	{
		genericUI::MessageBox::showYesNo(genericUI::MessageBox::Icon::Question, m_processor.getProperties().name,
			"Delete the startup memory \"" + _name.toStdString() + "\"?",
			[this, _name](const genericUI::MessageBox::Result _result)
			{
				if(_result != genericUI::MessageBox::Result::Yes)
					return;
				juce::String error;
				if(!static_cast<AudioPluginAudioProcessor&>(m_processor).deleteStartupMemory(_name, error))
					showStartupMemoryError(error);
			});
	}

	void PluginEditorState::addPanelMenu(juceRmlUi::Menu& _menu)
	{
		juceRmlUi::Menu panel;
		for(const auto& skin : getIncludedSkins())
		{
			panel.addEntry(isDarkSkin(skin.filename) ? "Dark" : "Light", true, skin == getCurrentSkin(),
				[this, skin]
				{
					juce::MessageManager::callAsync([this, skin] { loadSkin(skin); });
				});
		}
		_menu.addSubMenu("Panel", std::move(panel));
	}

	void PluginEditorState::initContextMenu(juceRmlUi::Menu& _menu)
	{
		jucePluginEditorLib::PluginEditorState::initContextMenu(_menu);
		auto& processor = static_cast<AudioPluginAudioProcessor&>(m_processor);
		if(processor.getModel() == md::MachineModel::Machinedrum)
		{
			const bool available = processor.isRamRecordingModeAvailable();
			const auto mode = processor.getRamRecordingMode();
			juceRmlUi::Menu ramRecording;
			ramRecording.addEntry("Complete tails (recommended)", available,
				mode == md::RamRecordingMode::CompleteTail, [&processor]
				{
					processor.setRamRecordingMode(md::RamRecordingMode::CompleteTail);
				});
			ramRecording.addEntry("Original finalization", available,
				mode == md::RamRecordingMode::Original, [&processor]
				{
					processor.setRamRecordingMode(md::RamRecordingMode::Original);
				});
			_menu.addSubMenu("RAM recording", std::move(ramRecording));
		}
		addStartupMemoryMenu(_menu);
		addPanelMenu(_menu);
		juceRmlUi::Menu diagnostics;
		diagnostics.addEntry(processor.performanceDiagnosticsActive()
			? "Stop performance capture" : "Start performance capture", [this]
			{
				auto& processor = static_cast<AudioPluginAudioProcessor&>(m_processor);
				processor.setPerformanceDiagnosticsEnabled(!processor.performanceDiagnosticsActive());
			});
		diagnostics.addEntry("Open logs folder", [folder = processor.performanceDiagnosticsFolder()]
			{
				// Open Finder/Explorer after the Rml menu has closed.
				juce::MessageManager::callAsync([folder]
					{
						if(folder.createDirectory().wasOk()) folder.revealToUser();
					});
			});
		diagnostics.addSeparator();
		diagnostics.addEntry(processor.performanceDiagnosticsStatus(), false, false, {});
		_menu.addSubMenu("Performance diagnostics", std::move(diagnostics));

		auto* const editor = dynamic_cast<Editor*>(getEditor());
		if(!editor)
			return;

		_menu.addEntry("Pattern view (preview)", editor->isSequencerViewAvailable(), editor->isSequencerViewOpen(),
			[editor] { editor->setSequencerViewOpen(!editor->isSequencerViewOpen()); });

		const bool active = editor->isUserSysexTransferActive();
		if(editor->canResumeUserSysexTransfer())
			_menu.addEntry("Resume SysEx Transfer - machine is ready", true, false,
				[editor] { editor->resumeUserSysexTransfer(); });
		const bool cancellable = editor->canCancelUserSysexTransfer();
		const bool recording = editor->isSysexRecording();
		_menu.addEntry(editor->getUserSysexMenuText(),
			(!active && !recording) || cancellable, false, [this, editor, cancellable]
			{
				if(cancellable)
				{
					editor->cancelUserSysexTransfer();
					return;
				}
				// Menu actions run before the Rml menu closes. Defer the native picker
				// until that teardown has completed.
				const auto lifetime = editor->getLifetimeToken();
				juce::MessageManager::callAsync([lifetime, editor]
				{
					if(!lifetime.expired())
						editor->chooseUserSysexFile();
				});
			});
		const bool exporting = editor->isSysexDumpExportRunning();
		const auto addExport = [&](const char* _text, const md::SysexDumpScope _scope)
		{
			_menu.addEntry(_text, !active && !recording, false, [editor, _scope]
			{
				const auto lifetime = editor->getLifetimeToken();
				juce::MessageManager::callAsync([lifetime, editor, _scope]
				{
					if(!lifetime.expired())
						editor->chooseSysexDumpExport(_scope);
				});
			});
		};
		addExport("Save Current Kit to SysEx File...", md::SysexDumpScope::CurrentKit);
		addExport("Save Current Pattern to SysEx File...", md::SysexDumpScope::CurrentPattern);
		addExport("Save All Kits, Patterns, Songs and Globals...", md::SysexDumpScope::AllUserData);
		_menu.addEntry(editor->getSysexRecordingMenuText(),
			recording || !active, false, [editor, recording, exporting]
			{
				const auto lifetime = editor->getLifetimeToken();
				juce::MessageManager::callAsync([lifetime, editor, recording, exporting]
				{
					if(lifetime.expired())
						return;
					if(exporting)
						editor->chooseSysexDumpExport(md::SysexDumpScope::AllUserData);
					else if(recording)
						editor->stopSysexRecordingAndSave();
					else
						editor->startSysexRecording();
				});
			});
	}
}
