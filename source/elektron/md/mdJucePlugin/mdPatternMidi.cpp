#include "mdPatternMidi.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <string>

namespace mdJucePlugin
{
	namespace
	{
		constexpr int g_ticksPerQuarter = 960;
		constexpr uint8_t g_noNote = 0xff;
		constexpr int g_velocity = 100;

		// Tracks 1-16 are notes 36-51: Hardware::pumpScheduledMidi() plays those on the MD's trig keys, before the
		// machine's own MIDI map (36, 38, 40, 41...) sees them.
		constexpr int g_mdFirstNote = 36;

		bool isSet(const uint64_t _mask, const int _step)
		{
			return (_mask >> _step & 1) != 0;
		}

		int stepTicks(const uint8_t _tempoMultiplier)
		{
			constexpr int sixteenth = g_ticksPerQuarter / 4;
			switch(_tempoMultiplier)
			{
			case 1:		return sixteenth / 2;		// 2x
			case 2:		return sixteenth * 4 / 3;	// 3/4x
			case 3:		return sixteenth * 2 / 3;	// 3/2x
			default:	return sixteenth;
			}
		}

		struct Timing
		{
			int step;
			int swing;	// how late a swung step plays
			int end;

			int at(const int _step, const uint64_t _swung) const
			{
				return _step * step + (isSet(_swung, _step) ? swing : 0);
			}
		};

		void addNote(juce::MidiMessageSequence& _track, const int _channel, const int _note, const int _velocity,
			const int _from, const int _to)
		{
			_track.addEvent(juce::MidiMessage::noteOn(_channel, _note, static_cast<juce::uint8>(_velocity)), _from);
			_track.addEvent(juce::MidiMessage::noteOff(_channel, _note), std::max(_to, _from + 1));
		}

		// Each trig lasts a step: the drum's own envelope sets how long it sounds.
		void addMachinedrumTrack(juce::MidiMessageSequence& _out, const md::RamPatternView& _view, const int _track,
			const uint64_t _steps, const Timing& _timing)
		{
			const auto t = static_cast<size_t>(_track);
			const auto accents = md::effectiveFlags(_view, md::RamFlag::Accent, _track);
			const auto swung = md::effectiveFlags(_view, md::RamFlag::Swing, _track);
			const auto accented = g_velocity + (127 - g_velocity) * std::min<int>(_view.accentAmount, 127) / 127;
			for(int s = 0; s < _view.length; ++s)
			{
				if(!isSet(_view.trigs[t] & _steps, s))
					continue;
				const auto from = _timing.at(s, swung);
				addNote(_out, 1, g_mdFirstNote + _track, isSet(accents, s) ? accented : g_velocity, from,
					std::min(from + _timing.step, s + 1 < _view.length ? _timing.at(s + 1, swung) : _timing.end));
			}
		}

		// A note lasts until the next one or a trig that ends it.
		void addMonomachineTrack(juce::MidiMessageSequence& _out, const md::RamPatternView& _view, const int _track,
			const uint64_t _steps, const Timing& _timing)
		{
			const auto t = static_cast<size_t>(_track);
			const auto swung = md::effectiveFlags(_view, md::RamFlag::Swing, _track);
			const auto offs = _view.mmTrigs[static_cast<size_t>(md::RamMmTrig::Off)][t];
			const auto& notes = _view.notes[t];
			int note = g_noNote;	// an amp trig alone plays the last note again
			for(int s = 0; s < _view.length; ++s)
			{
				if(notes[static_cast<size_t>(s)] != g_noNote)
					note = notes[static_cast<size_t>(s)];
				else if(!isSet(_view.trigs[t], s))
					continue;
				if(note > 127 || !isSet(_steps, s))
					continue;
				int next = s + 1;
				while(next < _view.length && notes[static_cast<size_t>(next)] == g_noNote
					&& !isSet(_view.trigs[t] | offs, next))
					++next;
				addNote(_out, _track + 1, note, g_velocity, _timing.at(s, swung),
					next < _view.length ? _timing.at(next, swung) : _timing.end);
			}
		}
	}

	std::vector<uint8_t> patternToMidi(const md::MachineModel _model, const md::RamPatternView& _view,
		const PatternMidiSteps* const _steps)
	{
		const auto monomachine = _model == md::MachineModel::Monomachine;
		if(_view.pattern < 0 || _view.length == 0 || _view.length > 64)
			return {};

		Timing timing{};
		timing.step = stepTicks(_view.tempoMultiplier);
		// The swing percentage is the first step's share of a pair.
		timing.swing = (std::clamp<int>(_view.swing, 50, 80) - 50) * 2 * timing.step / 100;
		timing.end = _view.length * timing.step;

		juce::MidiFile file;
		file.setTicksPerQuarterNote(g_ticksPerQuarter);
		juce::MidiMessageSequence sequence;
		const auto addTrack = [&]
		{
			if(sequence.getNumEvents() == 0)
				return;
			// Its time is the clip's length.
			sequence.addEvent(juce::MidiMessage::endOfTrack(), timing.end);
			file.addTrack(sequence);
			sequence.clear();
		};
		for(int t = 0; t < (monomachine ? 6 : 16); ++t)
		{
			const auto steps = _steps ? (*_steps)[static_cast<size_t>(t)]
				: _view.mutes >> t & 1 ? uint64_t{0} : ~uint64_t{0};
			if(!monomachine)
			{
				addMachinedrumTrack(sequence, _view, t, steps, timing);
				continue;
			}
			addMonomachineTrack(sequence, _view, t, steps, timing);
			if(sequence.getNumEvents() > 0)
				sequence.addEvent(juce::MidiMessage::textMetaEvent(3, "Track " + juce::String(t + 1)), 0);
			addTrack();
		}
		addTrack();
		if(file.getNumTracks() == 0)
			return {};

		juce::MemoryOutputStream stream;
		if(!file.writeTo(stream, file.getNumTracks() > 1 ? 1 : 0))
			return {};
		const auto* const data = static_cast<const uint8_t*>(stream.getData());
		return {data, data + stream.getDataSize()};
	}
}
