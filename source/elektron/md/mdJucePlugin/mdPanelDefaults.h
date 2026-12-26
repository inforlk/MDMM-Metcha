#pragma once

#include <array>
#include <cstdint>

#include "mdLib/mdtypes.h"

// The values the machines themselves give their controls: a track's parameters when a machine is put on it with
// ASSIGN MACHINE's init flag, the rest when a kit is cleared. mdPanelResetFirmwareTest compares them with the firmware.
namespace mdJucePlugin::panelDefaults
{
	// Parameter as numbered by locks, page * 8 + knob, without level and mute. 0 where the machine is not known.
	uint8_t parameter(md::MachineModel _model, uint16_t _machine, int _parameter);
	// CTR-8P's synthesis knobs show the values of whatever they are assigned to, so they have no default of their own.
	constexpr uint16_t g_mdCtr8p = 113;
	uint8_t level(md::MachineModel _model);
	constexpr int g_tempo = 120 * 24;

	// The knobs of the MD's windows. The LFO's first is the track it modulates, by default its own.
	extern const std::array<uint8_t, 8> g_mdLfo;
	extern const std::array<uint8_t, 8> g_mdEcho;
	extern const std::array<uint8_t, 8> g_mdReverb;
	extern const std::array<uint8_t, 8> g_mdEq;
	extern const std::array<uint8_t, 8> g_mdDynamics;
}
