#pragma once

#include <array>
#include <cstdint>
#include <vector>

#include "mdLib/mdrambridge.h"
#include "mdLib/mdtypes.h"

namespace mdJucePlugin
{
	// Steps to export per track, bit s = step s + 1.
	using PatternMidiSteps = std::array<uint64_t, 16>;

	// A pattern as a standard MIDI file, one loop long, with its speed, swing and (MD) accents. The MD's tracks share
	// one MIDI track, on the notes the plug-in plays them with (36 for track 1 to 51 for track 16); the MM's keep their
	// notes and lengths,
	// one MIDI track and channel each. Parameter locks and slides have no note to go in and are left out. Without
	// _steps, every track that is not muted. Empty if there is nothing to export.
	std::vector<uint8_t> patternToMidi(md::MachineModel _model, const md::RamPatternView& _view,
		const PatternMidiSteps* _steps = nullptr);
}
