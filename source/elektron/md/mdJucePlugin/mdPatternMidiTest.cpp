#include "mdPatternMidi.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <iostream>
#include <stdexcept>
#include <string>

namespace
{
	void require(const bool _condition, const std::string& _message)
	{
		if(!_condition)
			throw std::runtime_error(_message);
	}

	juce::MidiFile parse(const std::vector<uint8_t>& _bytes)
	{
		juce::MemoryInputStream stream(_bytes.data(), _bytes.size(), false);
		juce::MidiFile file;
		require(!_bytes.empty() && file.readFrom(stream, true) && file.getTimeFormat() == 960, "not a MIDI file");
		return file;
	}

	struct Note
	{
		int channel, note, velocity, from, to;
		bool operator==(const Note& _o) const
		{
			return channel == _o.channel && note == _o.note && velocity == _o.velocity && from == _o.from && to == _o.to;
		}
	};

	std::vector<Note> notes(const juce::MidiFile& _file, const int _track)
	{
		std::vector<Note> result;
		for(const auto* const e : *_file.getTrack(_track))
		{
			if(!e->message.isNoteOn())
				continue;
			require(e->noteOffObject != nullptr, "a note does not end");
			result.push_back({e->message.getChannel(), e->message.getNoteNumber(), e->message.getVelocity(),
				static_cast<int>(e->message.getTimeStamp()),
				static_cast<int>(e->noteOffObject->message.getTimeStamp())});
		}
		return result;
	}

	md::RamPatternView emptyView()
	{
		md::RamPatternView view;
		view.pattern = 0;
		view.length = 16;
		for(auto& n : view.notes)
			n.fill(0xff);
		return view;
	}

	void testMachinedrum()
	{
		constexpr auto md = md::MachineModel::Machinedrum;
		auto view = emptyView();
		require(mdJucePlugin::patternToMidi(md, view).empty(), "an empty pattern was exported");

		view.trigs[0] = 0b10011 | uint64_t{1} << 20;	// the last one is past the pattern's end
		view.trigs[15] = 1u << 15;
		view.trigs[3] = 1;
		view.mutes = 1u << 3;
		view.flags[0][0] = 1u << 4;		// accent
		view.accentAmount = 127;
		view.flags[2][0] = 1u << 1;		// swing
		view.swing = 60;
		auto file = parse(mdJucePlugin::patternToMidi(md, view));
		require(file.getNumTracks() == 1 && notes(file, 0) == std::vector<Note>{
			{1, 36, 100, 0, 240}, {1, 36, 100, 288, 480}, {1, 36, 127, 960, 1200}, {1, 51, 100, 3600, 3840}},
			"MD trigs, accent, swing or mute");
		require(file.getTrack(0)->getEndTime() == 3840, "MD clip length");

		view.flagsAllOn = 1;	// the pattern-wide accents replace the tracks' own
		view.flagsAll[0] = 1;
		view.tempoMultiplier = 1;
		const mdJucePlugin::PatternMidiSteps steps{1u << 4 | 1, 0, 0, 1};
		require(notes(parse(mdJucePlugin::patternToMidi(md, view, &steps)), 0) == std::vector<Note>{
			{1, 36, 127, 0, 120}, {1, 39, 127, 0, 120}, {1, 36, 100, 480, 600}}, "MD selection at double speed");
	}

	void testMonomachine()
	{
		constexpr auto mm = md::MachineModel::Monomachine;
		auto view = emptyView();
		auto& off = view.mmTrigs[static_cast<size_t>(md::RamMmTrig::Off)];
		view.trigs[0] = 0b1000001;
		view.notes[0][0] = 48;
		view.notes[0][4] = 60;		// a note without a trig changes the pitch
		off[0] = 1u << 8;
		view.trigs[5] = 1u << 14;
		view.notes[5][14] = 72;
		view.trigs[2] = 1;			// nothing says which note
		const auto file = parse(mdJucePlugin::patternToMidi(mm, view));
		require(file.getNumTracks() == 2 && notes(file, 0) == std::vector<Note>{
			{1, 48, 100, 0, 960}, {1, 60, 100, 960, 1440}, {1, 60, 100, 1440, 1920}}, "MM notes and lengths");
		require(notes(file, 1) == std::vector<Note>{{6, 72, 100, 3360, 3840}}, "MM note until the end");
		require(file.getTrack(0)->getEndTime() == 3840 && file.getTrack(1)->getEndTime() == 3840, "MM clip length");
	}
}

int main()
{
	try
	{
		testMachinedrum();
		testMonomachine();
	}
	catch(const std::exception& error)
	{
		std::cerr << "mdPatternMidiTest: " << error.what() << '\n';
		return 1;
	}
	std::cout << "mdPatternMidiTest: PASS\n";
	return 0;
}
