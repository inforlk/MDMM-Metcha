#include "mdAutomationTestSupport.h"
#include "mdMachineTable.h"

#include "mdLib/mdhardware.h"
#include "mdLib/mdpanel.h"
#include "synthLib/romLoader.h"

#include <iostream>
#include <string>

// A knob turned on the panel reaches the host as a control that the user holds, under the name the machine gives it.
namespace
{
	using namespace mdAutomationTest;

	struct HostListener final : juce::AudioProcessorListener
	{
		void audioProcessorParameterChanged(juce::AudioProcessor*, const int _index, float) override
		{
			++values;
			lastIndex = _index;
		}
		void audioProcessorChanged(juce::AudioProcessor*, const ChangeDetails& _details) override
		{
			infoChanges += _details.parameterInfoChanged ? 1 : 0;
		}
		void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*, const int _index) override
		{
			++begins;
			require(_index >= 0, "gesture without a parameter");
		}
		void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*, int) override { ++ends; }

		int values = 0;
		int begins = 0;
		int ends = 0;
		int infoChanges = 0;
		int lastIndex = -1;
	};

	bool verifyModel(const md::MachineModel _model)
	{
		Harness harness(_model);
		if(!harness.hasLocalFirmware())
			return allowMissingFirmware("mdKnobAutomationFirmwareTest", _model);
		harness.prepare();
		const bool machinedrum = _model == md::MachineModel::Machinedrum;
		const auto seconds = [&](const int _seconds)
		{
			for(int second = 0; second < _seconds; ++second)
			{
				harness.process(48000 / BlockSize);
				harness.processor.serviceFactoryInitialization();
			}
		};
		// The panel ignores knobs while the boot screens show.
		seconds(20);
		require(harness.synchronize(), "firmware synchronization timed out (" + harness.firmwareReadiness() + ")");

		HostListener host;
		harness.audioProcessor.addListener(&host);
		const auto turn = [&](const md::PanelEncoder _encoder, const int _steps)
		{
			const auto command = md::panelEncoderCommand(_model, _encoder);
			require(command.has_value(), "missing encoder mapping");
			for(int step = 0; step < std::abs(_steps); ++step)
			{
				require(harness.processor.sendPanelEvent(*command, _steps > 0 ? 0x01 : 0xff), "the panel took no turn");
				harness.process(20);
			}
		};
		const auto rest = [&]
		{
			juce::Thread::sleep(500);
			harness.process(20);
		};

		// The second knob, down and up so that one of the ways is free whatever the value.
		turn(md::PanelEncoder::DataEntryB, -3);
		turn(md::PanelEncoder::DataEntryB, 3);
		require(host.values >= 3, "the turned knob did not reach the host");
		require(host.begins == 1 && host.ends == 0, "a knob being turned must be one open gesture");
		const auto* const knob = harness.controller.getParameter(machinedrum ? "MachineParameter2" : "SynthesisB", 0);
		require(knob != nullptr && knob->getParameterIndex() == host.lastIndex, "the host got another control");
		rest();
		require(host.begins == 1 && host.ends == 1, "a rested knob must end its gesture");

		// The host's own automation is not a touch, or it would stop itself.
		const auto values = host.values;
		hostWrite(*harness.controller.getParameter(machinedrum ? "MachineParameter3" : "SynthesisC", 0), 40);
		harness.process(100);
		rest();
		require(host.values == values && host.begins == 1, "host automation came back as a touched control");

		// Names follow the machine on the track; parameter IDs do not.
		std::array<uint16_t, 16> machines{};
		require(harness.processor.readTrackMachines(machines), "the working kit is not readable");
		const auto* machine = mdJucePlugin::findMachine(_model, machines[0]);
		require(machine != nullptr && machine->knobs[1] != nullptr, "unexpected factory machine");
		const juce::String track(machinedrum ? "BD " : "Track 1 ");
		require(knob->getName(100) == track + juce::String::fromUTF8(machine->knobs[1]),
			"wrong name " + knob->getName(100).toStdString());
		const auto id = knob->getParameterID();
		const auto infoChanges = host.infoChanges;
		// MD: GND-IM, whose second knob is not a decay; MM: a SID or a pulse, whichever is not there.
		const int other = machinedrum ? 3 : machines[0] == 3 ? 5 : 3;
		const auto* const next = mdJucePlugin::findMachine(_model, static_cast<uint16_t>(other));
		require(next != nullptr && next != machine && next->knobs[1], "the test needs another machine");
		harness.controller.assignMachine(0, other);
		harness.process(400);
		juce::Thread::sleep(1000);
		harness.process(20);
		require(knob->getName(100) == track + juce::String::fromUTF8(next->knobs[1]), "the name did not follow the machine: "
			+ knob->getName(100).toStdString());
		require(host.infoChanges > infoChanges, "the host was not told about the new names");
		require(knob->getParameterID() == id, "a parameter ID changed");

		harness.audioProcessor.removeListener(&host);
		std::cout << "mdKnobAutomationFirmwareTest: " << modelName(_model) << " PASS (" << machine->name << " to "
			<< next->name << ")\n";
		return true;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI juce;
	try
	{
		for(const auto* const variable : {"GEARMULATOR_MD_FIRMWARE_BIN", "GEARMULATOR_MM_FIRMWARE_BIN"})
		{
			if(const auto* const path = std::getenv(variable); path && *path)
				synthLib::RomLoader::addSearchPath(
					juce::File(path).getParentDirectory().getFullPathName().toStdString());
		}
		const auto md = verifyModel(md::MachineModel::Machinedrum);
		const auto mm = verifyModel(md::MachineModel::Monomachine);
		return md || mm ? 0 : mdAutomationTest::SkipReturnCode;
	}
	catch(const std::exception& error)
	{
		std::cerr << "mdKnobAutomationFirmwareTest: " << error.what() << '\n';
		return 1;
	}
}
