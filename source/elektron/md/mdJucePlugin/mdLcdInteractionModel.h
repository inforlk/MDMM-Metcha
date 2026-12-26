#pragma once

#include <cstdint>
#include <optional>

#include "mdLib/mdfrontpanel.h"
#include "mdLib/mdtypes.h"

// Recognition and native-LCD geometry for the deliberately small set of LCD
// fields whose semantics have been qualified against the original firmware.
// This layer has no JUCE/RmlUi dependency so recognition can be corpus-tested.
namespace mdJucePlugin::lcdInteraction
{
	inline constexpr const char* configKey = "lcdRotaryInteraction";
	// Qualified rotary surfaces are usable without a hidden first-run setup step.
	// The setting remains available as a kill switch while the feature soaks.
	inline constexpr bool defaultEnabled = true;

	enum class SurfaceKind : uint8_t
	{
		EditGrid,
		Lfo,
		MasterFxEcho,
		MasterFxReverb,
		MasterFxEq,
		MasterFxDynamics,
		Tempo,
	};

	enum class LayoutKind : uint8_t
	{
		Standard,
		Lfo,
		MasterFx,
		Tempo,
	};

	// Targets 0..7 are DATA ENTRY A..H. The level column stands beside the edit grid; the tempo window has one control.
	inline constexpr unsigned g_levelTarget = 8;
	inline constexpr unsigned g_tempoTarget = 9;
	inline constexpr unsigned g_targetCount = 10;

	struct NativeRect
	{
		int x = 0;
		int y = 0;
		int width = 0;
		int height = 0;

		constexpr bool contains(const int _x, const int _y) const
		{
			return _x >= x && _x < x + width && _y >= y && _y < y + height;
		}
	};

	struct State
	{
		SurfaceKind surface = SurfaceKind::EditGrid;
		LayoutKind layout = LayoutKind::Standard;
		uint16_t activeEncoderMask = 0;	// bit t = target t
		uint64_t identityToken = 0;
	};

	// _dataEntrySwitchHeld is explicit input state, not a guessed pixel
	// property. Firmware's held-value overlay preserves the underlying grid and
	// page LEDs, so suppressing it from known panel state is the reliable test.
	std::optional<State> classify(const md::FrontPanel& _panel,
		md::MachineModel _model, bool _dataEntrySwitchHeld = false);

	// True when an LED input used by classify() changed. LCD changes are tracked
	// separately by the editor; keeping the LED predicate here prevents the UI
	// integration from duplicating model-specific page-identity knowledge.
	bool classificationLedsChanged(const md::FrontPanel& _before,
		const md::FrontPanel& _after, md::MachineModel _model);

	NativeRect encoderRect(LayoutKind _layout, unsigned _encoderIndex);

	// The data page an edit grid shows, by its page LED: MD synthesis, effects, routing = 0..2, MM 0..6. None where the
	// LEDs do not name one page, as in the MM's MIDI sequencer.
	std::optional<unsigned> dataPage(const md::FrontPanel& _panel, md::MachineModel _model);

	// Returns the target. Bounds are half-open, so
	// a point on a shared edge can never resolve to two fields.
	std::optional<unsigned> hitTest(const State& _state, int _nativeX, int _nativeY);
}
