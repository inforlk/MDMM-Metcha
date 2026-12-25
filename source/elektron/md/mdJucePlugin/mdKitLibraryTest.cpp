#include "mdPluginProcessor.h"

#include "mdLib/mddevice.h"
#include "mdLib/mdhardware.h"
#include "mdLib/mdrambridge.h"

#include "juce_audio_utils/juce_audio_utils.h"
#include "synthLib/romLoader.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

// Kits saved to files load into the machine that runs, and what they replace comes back.
namespace
{
	using Bytes = std::vector<uint8_t>;
	constexpr int g_blockSize = 128;

	void require(const bool _condition, const std::string& _message)
	{
		if(!_condition)
			throw std::runtime_error(_message);
	}

	struct Instance
	{
		Instance(const md::MachineModel _model, const juce::File& _home)
			: processor(_model, config(_home), false), audioProcessor(processor), audio(2, g_blockSize)
		{
			audioProcessor.prepareToPlay(48000.0, g_blockSize);
		}

		~Instance() { audioProcessor.releaseResources(); }

		static mdJucePlugin::AudioPluginAudioProcessor::EphemeralConfig config(const juce::File& _home)
		{
			mdJucePlugin::AudioPluginAudioProcessor::EphemeralConfig result;
			result.deviceHomePath = _home.getFullPathName().toStdString();
			return result;
		}

		void process(const double _seconds)
		{
			for(int block = 0; block < static_cast<int>(_seconds * 48000.0 / g_blockSize); ++block)
			{
				audio.clear();
				audioProcessor.processBlock(audio, midi);
				midi.clear();
			}
		}

		template<typename F> auto bridge(const F& _func)
		{
			return processor.getPlugin().withDeviceLocked([&](synthLib::Device* const _device)
			{
				auto* const device = dynamic_cast<md::Device*>(_device);
				require(device != nullptr, "processor did not own a local device");
				md::MicrocontrollerRamBridgeMemory memory(device->getHardware().getUC());
				return _func(*device->getRamBridge(), memory);
			});
		}

		Bytes live() { return bridge([](auto& _b, auto& _m) { return _b.readLiveKit(_m); }); }
		int slot() { return bridge([](auto& _b, auto& _m) { return _b.currentKit(_m); }); }
		Bytes stored() { return bridge([](auto& _b, auto& _m) { return _b.readStoredKit(_m, _b.currentKit(_m)); }); }

		mdJucePlugin::AudioPluginAudioProcessor processor;
		juce::AudioProcessor& audioProcessor;
		juce::AudioBuffer<float> audio;
		juce::MidiBuffer midi;
	};

	void verify(const md::MachineModel _model)
	{
		const bool machinedrum = _model == md::MachineModel::Machinedrum;
		const std::string name = machinedrum ? "MD: " : "MM: ";
		const juce::TemporaryFile folder("mdKitLibraryTest");
		const auto home = folder.getFile();
		require(home.createDirectory().wasOk(), "could not create a data folder");
		struct Cleanup
		{
			juce::File folder;
			~Cleanup() { folder.deleteRecursively(); }
		} cleanup{home};
		juce::String error;

		Instance machine(_model, home);
		auto& processor = machine.processor;
		require(!processor.isKitLibraryReady() && !processor.saveKit("Early", error) && error.isNotEmpty()
			&& processor.getKits().isEmpty(), name + "a kit was saved from a machine that is still starting");
		if(machinedrum)
		{
			// First run on an empty data folder: the machine formats its flash, then reboots.
			bool done = false;
			for(int second = 0; second < 40 && !done; ++second)
			{
				machine.process(1.0);
				done = processor.serviceFactoryInitialization();
			}
			require(done, "the machine did not finish its first-run initialization");
		}
		for(int second = 0; second < 40 && !processor.isKitLibraryReady(); ++second)
			machine.process(1.0);
		machine.process(4.0);
		require(processor.isKitLibraryReady(), name + "the kit library is not ready");

		const auto slot = machine.slot();
		const auto original = machine.live();
		require(processor.saveKit("Original", error), name + "save failed: " + error.toStdString());
		for(const auto* const bad : {"", " Kit", "a/b", "a:b"})
			require(!processor.saveKit(bad, error) && error.isNotEmpty(), name + "a bad name was accepted");

		// Turn some knobs without saving the kit in the machine: they are part of what is saved.
		for(int cc = 48; cc < 56; ++cc)
			machine.midi.addEvent(juce::MidiMessage::controllerEvent(1, cc, 100 - cc), cc);
		machine.process(1.0);
		const auto edited = machine.live();
		const auto storedBefore = machine.stored();
		require(edited != original, name + "the knobs did not reach the kit");
		require(processor.saveKit("Edited", error), name + "save failed: " + error.toStdString());
		require(processor.getKits() == juce::StringArray("Edited", "Original"), name + "the kits were not listed");
		require(!processor.canUndoKitLoad(), name + "something to undo before a load");

		require(processor.loadKit("Original", error), name + "load failed: " + error.toStdString());
		machine.process(1.0);
		require(machine.live() == original && machine.stored() == original && machine.slot() == slot,
			name + "the kit was not loaded");
		require(processor.canUndoKitLoad() && processor.undoKitLoad(error) && !processor.canUndoKitLoad(),
			name + "undo failed: " + error.toStdString());
		machine.process(1.0);
		require(machine.live() == edited, name + "undo did not bring the unsaved edits back");
		require(storedBefore.size() == edited.size(), name + "kit size");

		require(processor.loadKit("Original", error) && (machine.process(1.0), processor.loadKit("Edited", error)),
			name + "load failed: " + error.toStdString());
		machine.process(1.0);
		require(machine.live() == edited, name + "the edited kit was not loaded");

		// A file that is damaged or from the other machine changes nothing.
		const auto file = processor.getKitFolder().getChildFile("Original.kit");
		juce::MemoryBlock bytes;
		require(file.loadFileAsData(bytes), name + "no kit file");
		static_cast<char*>(bytes.getData())[bytes.getSize() / 2] ^= 1;
		require(processor.getKitFolder().getChildFile("Damaged.kit").replaceWithData(bytes.getData(), bytes.getSize())
			&& processor.getKitFolder().getChildFile("Short.kit").replaceWithData("MDKIT  1", 8), "could not write");
		for(const auto* const bad : {"Damaged", "Short", "Missing"})
			require(!processor.loadKit(bad, error) && error.isNotEmpty(), name + "a bad kit file was loaded");
		machine.process(1.0);
		require(machine.live() == edited, name + "a bad kit file changed the machine");
		require(processor.deleteKit("Original", error) && !file.exists(), name + "the kit was not deleted");
		std::cout << "mdKitLibraryTest: " << name << "PASS\n";
	}

	bool addFirmware(const char* const _variable)
	{
		const auto* const path = std::getenv(_variable);
		if(!path || !*path)
			return false;
		synthLib::RomLoader::addSearchPath(
			juce::File(path).getParentDirectory().getFullPathName().toStdString());
		return true;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI juce;
	try
	{
		const bool md = addFirmware("GEARMULATOR_MD_FIRMWARE_BIN");
		const bool mm = addFirmware("GEARMULATOR_MM_FIRMWARE_BIN");
		if(md)
			verify(md::MachineModel::Machinedrum);
		if(mm)
			verify(md::MachineModel::Monomachine);
		if(md || mm)
			return 0;
		std::cout << "mdKitLibraryTest: SKIP (MD/MM firmware not supplied)\n";
		return 77;
	}
	catch(const std::exception& error)
	{
		std::cerr << "mdKitLibraryTest: " << error.what() << '\n';
		return 1;
	}
}
