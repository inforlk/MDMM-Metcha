#include "mdPluginProcessor.h"

#include "mdLib/mddevice.h"
#include "mdLib/mdhardware.h"
#include "mdLib/mdplusdrive.h"
#include "mdLib/mdromloader.h"
#include "mdLib/mdstate.h"

#include "baseLib/binarystream.h"
#include "juce_audio_utils/juce_audio_utils.h"
#include "synthLib/romLoader.h"

#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

// New plug-in instances start with the memory the user saved for them, a project always replaces it.
namespace
{
	using Bytes = std::vector<uint8_t>;

	void require(const bool _condition, const std::string& _message)
	{
		if(!_condition)
			throw std::runtime_error(_message);
	}

	class Instance
	{
	public:
		Instance(const md::MachineModel _model, const juce::File& _home)
			: processor(_model, config(_home), false), audioProcessor(processor), audio(2, blockSize)
		{
		}

		~Instance()
		{
			if(prepared)
				audioProcessor.releaseResources();
		}

		static mdJucePlugin::AudioPluginAudioProcessor::EphemeralConfig config(const juce::File& _home)
		{
			mdJucePlugin::AudioPluginAudioProcessor::EphemeralConfig result;
			result.deviceHomePath = _home == juce::File() ? std::string() : _home.getFullPathName().toStdString();
			return result;
		}

		void process(const double _seconds)
		{
			if(!prepared)
				audioProcessor.prepareToPlay(48000.0, blockSize);
			prepared = true;
			for(int block = 0; block < static_cast<int>(_seconds * 48000.0 / blockSize); ++block)
			{
				audio.clear();
				audioProcessor.processBlock(audio, midi);
				midi.clear();
			}
		}

		// First run on an empty data folder: the machine formats its flash, then reboots.
		void initializeFactoryFlash()
		{
			for(uint32_t second = 0; second < 40; ++second)
			{
				process(1.0);
				if(processor.serviceFactoryInitialization())
					return;
			}
			throw std::runtime_error("the machine did not finish its first-run initialization");
		}

		template<typename F> auto device(const F& _func)
		{
			return processor.getPlugin().withDeviceLocked([&](synthLib::Device* const _device)
			{
				auto* const device = dynamic_cast<md::Device*>(_device);
				require(device != nullptr, "processor did not own a local device");
				return _func(*device);
			});
		}

		Bytes patchRam() { return device([](md::Device& _d) { return _d.getHardware().copyPatchRam(); }); }
		Bytes flash() { return device([](md::Device& _d) { return _d.getHardware().copyFlashData(); }); }
		Bytes plusDrive() { return device([](md::Device& _d) { return _d.getHardware().copyPlusDriveData(); }); }

		static constexpr int blockSize = 128;
		mdJucePlugin::AudioPluginAudioProcessor processor;
		juce::AudioProcessor& audioProcessor;
		juce::AudioBuffer<float> audio;
		juce::MidiBuffer midi;
		bool prepared = false;
	};

	// The device state as a host project carries it.
	void loadProject(Instance& _instance, const Bytes& _deviceState)
	{
		Bytes framed{1, synthLib::StateTypeGlobal};
		framed.insert(framed.end(), _deviceState.begin(), _deviceState.end());
		baseLib::BinaryStream chunks;
		{
			baseLib::ChunkWriter midi(chunks, "MIDI", 1);
			chunks.write(framed);
		}
		Bytes customData;
		chunks.toVector(customData);
		baseLib::BinaryStream outer;
		outer.write(std::string("DSP56300"));
		outer.write<uint32_t>(2);
		outer.write(customData);
		Bytes project;
		outer.toVector(project);
		_instance.audioProcessor.setStateInformation(project.data(), static_cast<int>(project.size()));
	}

	void verify(const md::MachineModel _model)
	{
		const bool machinedrum = _model == md::MachineModel::Machinedrum;
		const std::string name = machinedrum ? "MD: " : "MM: ";
		const juce::TemporaryFile folder("mdStartupMemoryTest");
		const auto home = folder.getFile();
		require(home.createDirectory().wasOk(), "could not create a data folder");
		struct Cleanup
		{
			juce::File folder;
			~Cleanup() { folder.deleteRecursively(); }
		} cleanup{home};
		const auto memories = home.getChildFile("nvram").getChildFile(machinedrum ? "md-startup" : "mm-startup");
		const auto file = memories.getChildFile("Techno.state");
		const auto unnamed = memories.getSiblingFile(memories.getFileName() + "-v1.state");
		juce::String error;

		auto first = std::make_unique<Instance>(_model, home);
		require(first->processor.supportsStartupMemory() && first->processor.getStartupMemories().isEmpty()
			&& first->processor.getSelectedStartupMemory().isEmpty(),
			name + "a new data folder already had a startup memory");
		require(!first->processor.saveStartupMemory("Techno", error) && error.isNotEmpty() && !file.existsAsFile(),
			name + "the memory of a machine that is still starting was saved");
		if(machinedrum)
			first->initializeFactoryFlash();
		first->process(16.0);
		const auto factoryFlash = first->flash();
		const auto factoryRam = first->patchRam();
		require(first->processor.saveStartupMemory("Empty", error), name + "save failed: " + error.toStdString());
		for(const auto* const bad : {"", " Techno", "a/b", "a:b"})
			require(!first->processor.saveStartupMemory(bad, error) && error.isNotEmpty(),
				name + "a name that is no file name was accepted");

		// Edit the working kit, and on the MD connect a +Drive. The MM has no kit without its
		// factory image, so its memory is edited directly.
		if(machinedrum)
		{
			for(int cc = 16; cc < 24; ++cc)
				first->midi.addEvent(juce::MidiMessage::controllerEvent(1, cc, 100 - cc), cc);
			first->process(1.0);
		}
		else
		{
			auto ram = factoryRam;
			ram[ram.size() / 3] ^= 0x35;
			require(first->device([&](md::Device& _d) { return _d.getHardware().getUC().replacePatchRam(ram); }),
				"could not edit the Monomachine memory");
		}
		if(machinedrum)
			require(first->device([](md::Device& _d)
				{ return _d.installPlusDrive(md::PlusDrive().copyStorage(), false); }),
				"could not connect a +Drive");
		const auto editedRam = first->patchRam();
		require(editedRam != factoryRam, name + "the edit did not reach the machine's memory");
		const auto drive = first->plusDrive();
		require(first->processor.saveStartupMemory("Techno", error), name + "save failed: " + error.toStdString());
		Bytes project;
		require(first->device([&](md::Device& _d) { return _d.getState(project, synthLib::StateTypeGlobal); }),
			name + "could not capture a project");
		first.reset();

		{
			Instance next(_model, home);
			require(next.processor.getSelectedStartupMemory() == "Techno" && next.patchRam() == editedRam,
				name + "a new instance did not start with the saved memory");
			require(next.plusDrive() == drive, name + "a new instance did not get the saved +Drive");
			next.process(16.0);
			require(next.patchRam() != factoryRam, name + "the firmware went back to factory memory");
			require(next.processor.getStartupMemories() == juce::StringArray("Empty", "Techno"),
				name + "the saved memories were not listed");
			require(next.processor.selectStartupMemory("Empty", error), name + "could not select a memory");
			require(!next.processor.selectStartupMemory("Missing", error) && error.isNotEmpty()
				&& next.processor.getSelectedStartupMemory() == "Empty", name + "a missing memory was selected");
		}

		// Selecting changes what the next instance starts with, and only that.
		{
			Instance other(_model, home);
			require(other.patchRam() == factoryRam, name + "the selected memory was not used");
			require(other.processor.selectStartupMemory({}, error), name + "could not select factory memory");
			Instance factory(_model, home);
			require(factory.patchRam() != editedRam && factory.processor.getStartupMemories().size() == 2,
				name + "factory memory was not used, or it deleted the saved ones");
			require(factory.processor.selectStartupMemory("Techno", error), name + "could not select a memory");
		}

		// A project replaces it completely. Projects without sample flash were saved over factory flash.
		{
			auto otherRam = editedRam;
			otherRam[otherRam.size() / 2] ^= 0x5a;
			Bytes patchOnly;
			require(md::encodeState(patchOnly, otherRam, _model, synthLib::StateTypeGlobal),
				name + "could not encode a patch-only project");
			Instance hosted(_model, home);
			loadProject(hosted, patchOnly);
			require(hosted.patchRam() == otherRam, name + "the startup memory survived a project load");
			require(hosted.plusDrive().empty() && (!machinedrum || hosted.flash() == factoryFlash),
				name + "a project without flash or +Drive took them from the startup memory");
		}

		// A file that cannot be used leaves factory memory running, and nothing deletes it.
		require(file.replaceWithData("damaged", 7), name + "could not damage the file");
		{
			Instance damaged(_model, home);
			require(damaged.device([](md::Device& _d) { return _d.isValid() && _d.hardwareEpoch() == 0; })
				&& damaged.patchRam() != editedRam && file.getSize() == 7,
				name + "a damaged startup memory was not ignored");
			require(damaged.processor.deleteStartupMemory("Techno", error) && !file.exists()
				&& damaged.processor.getSelectedStartupMemory().isEmpty()
				&& damaged.processor.getStartupMemories() == juce::StringArray("Empty"),
				name + "the startup memory was not deleted");
		}
		{
			Instance factory(_model, home);
			require(factory.patchRam() != editedRam, name + "a deleted startup memory was still used");
			loadProject(factory, project);
			require(factory.patchRam() == editedRam, name + "an ordinary project no longer loads");
		}

		// The memory of the first version keeps working until something else is selected.
		{
			require(memories.getChildFile("Empty.state").copyFileTo(unnamed) && memories.deleteRecursively()
				&& memories.getSiblingFile(memories.getFileName() + "-selected.txt").deleteFile(),
				name + "could not set up the first version's file");
			Instance upgraded(_model, home);
			require(upgraded.processor.getSelectedStartupMemory() == "Saved memory"
				&& upgraded.processor.getStartupMemories() == juce::StringArray("Saved memory")
				&& upgraded.patchRam() == factoryRam, name + "the first version's memory was not used");
			require(upgraded.processor.deleteStartupMemory("Saved memory", error) && !unnamed.exists()
				&& upgraded.processor.getStartupMemories().isEmpty(), name + "it was not deleted");
		}

		Instance isolated(_model, {});
		require(!isolated.processor.supportsStartupMemory(),
			name + "an instance without a data folder offered a startup memory");
		std::cout << "mdStartupMemoryTest: " << name << "PASS\n";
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
		std::cout << "mdStartupMemoryTest: SKIP (MD/MM firmware not supplied)\n";
		return 77;
	}
	catch(const std::exception& error)
	{
		std::cerr << "mdStartupMemoryTest: " << error.what() << '\n';
		return 1;
	}
}
