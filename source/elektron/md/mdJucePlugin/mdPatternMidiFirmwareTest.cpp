#include "mdPatternMidi.h"
#include "mdPluginProcessor.h"

#include "mdLib/mddevice.h"
#include "mdLib/mdhardware.h"
#include "mdLib/mdpanel.h"
#include "mdLib/mdrambridge.h"

#include "juce_audio_utils/juce_audio_utils.h"
#include "synthLib/romLoader.h"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

// An exported pattern, played back into the machine, triggers the tracks it came from.
namespace
{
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

		// Play while Record is held. On the MD both keys share a row, so a press names all that are down in it.
		void startLiveRecording()
		{
			const auto record = md::panelPacket(processor.getModel(), md::PanelControl::Record);
			const auto play = md::panelPacket(processor.getModel(), md::PanelControl::Play);
			require(record && play, "missing panel mapping");
			const auto both = static_cast<uint8_t>(play->mask | (record->row == play->row ? record->mask : 0));
			for(const auto& packet : {*record, md::PanelPacket{play->row, both},
				md::PanelPacket{play->row, static_cast<uint8_t>(both & ~play->mask)}, md::PanelPacket{record->row, 0}})
			{
				processor.getPlugin().withDeviceLocked([&](synthLib::Device* const _device)
				{
					require(dynamic_cast<md::Device*>(_device)->getHardware().trySendPanelEvent(packet.row, packet.mask),
						"the machine did not take the key");
				});
				process(0.1);
			}
		}

		md::RamPatternView pattern()
		{
			return bridge([](auto& _b, auto& _m)
			{
				md::RamPatternView view;
				_b.readPattern(_m, _b.latestPlay().pattern, view);
				return view;
			});
		}

		void clear()
		{
			const auto view = pattern();
			bridge([&](auto& _b, auto& _m)
			{
				for(int t = 0; t < _b.layout().tracks; ++t)
				{
					for(int s = 0; s < view.length; ++s)
					{
						if(view.trigs[static_cast<size_t>(t)] >> s & 1)
							_b.setTrig(_m, view.pattern, t, s, false);
					}
				}
				return true;
			});
		}

		mdJucePlugin::AudioPluginAudioProcessor processor;
		juce::AudioProcessor& audioProcessor;
		juce::AudioBuffer<float> audio;
		juce::MidiBuffer midi;
	};

	void verify(const md::MachineModel _model)
	{
		const bool machinedrum = _model == md::MachineModel::Machinedrum;
		const std::string name = machinedrum ? "MD: " : "MM: ";
		const juce::TemporaryFile folder("mdPatternMidiFirmwareTest");
		const auto home = folder.getFile();
		require(home.createDirectory().wasOk(), "could not create a data folder");
		struct Cleanup
		{
			juce::File folder;
			~Cleanup() { folder.deleteRecursively(); }
		} cleanup{home};

		Instance machine(_model, home);
		auto& processor = machine.processor;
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
		for(int second = 0; second < 40 && !processor.isTempoExternal(); ++second)
			machine.process(1.0);
		machine.process(15.0);	// the panel ignores keys while the boot screens show

		// Live recording writes a trig on the track that a note plays.
		machine.clear();
		machine.startLiveRecording();
		const int tracks = machinedrum ? 16 : 6;
		for(int t = 0; t < tracks; ++t)
		{
			auto view = machine.pattern();
			view.trigs = {};
			view.mutes = 0;
			view.trigs[static_cast<size_t>(t)] = 1;
			for(auto& notes : view.notes)
				notes.fill(0xff);
			view.notes[static_cast<size_t>(t % 6)][0] = 55;
			const auto bytes = mdJucePlugin::patternToMidi(_model, view);
			juce::MemoryInputStream stream(bytes.data(), bytes.size(), false);
			juce::MidiFile file;
			require(!bytes.empty() && file.readFrom(stream) && file.getNumTracks() == 1, name + "nothing exported");
			machine.process(0.3);	// the last note may still be written to the step after it
			machine.clear();
			for(const auto* const event : *file.getTrack(0))
			{
				if(!event->message.isNoteOnOrOff())
					continue;
				machine.midi.addEvent(event->message, 0);
				machine.process(0.1);
			}
			const auto played = machine.pattern();
			for(int other = 0; other < tracks; ++other)
			{
				require((played.trigs[static_cast<size_t>(other)] != 0) == (other == t), name + "track "
					+ std::to_string(t + 1) + (other == t ? " did not play" : " also played track "
					+ std::to_string(other + 1)));
			}
			for(int s = 0; s < played.length && !machinedrum; ++s)
			{
				require(!(played.trigs[static_cast<size_t>(t)] >> s & 1)
					|| played.notes[static_cast<size_t>(t)][static_cast<size_t>(s)] == 55, name + "wrong note");
			}
		}
		std::cout << "mdPatternMidiFirmwareTest: " << name << "PASS\n";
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
		std::cout << "mdPatternMidiFirmwareTest: SKIP (MD/MM firmware not supplied)\n";
		return 77;
	}
	catch(const std::exception& error)
	{
		std::cerr << "mdPatternMidiFirmwareTest: " << error.what() << '\n';
		return 1;
	}
}
