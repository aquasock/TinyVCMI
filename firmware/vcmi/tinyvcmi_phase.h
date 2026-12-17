// SPDX-License-Identifier: GPL-3.0-only
//
// Names what VCMI's render thread is doing for the sampling profiler's TVFR
// lines (firmware/rt/include/tv_profile.h): a guard sets the phase for its
// scope and puts the previous one back, so phases nest.  One store each way;
// it costs nothing that matters with the profiler off.
#pragma once
#include <cstdint>

extern "C" volatile uint32_t tv_prof_phase;
extern "C" volatile uint32_t tv_prof_tiles[4];	// tiles checked, changed, of those kept ones used, and of those wrong

// Keep in step with TV_PHASE_* in tv_profile.h.
enum class TinyVCMIPhase : uint32_t
{
	EVENTS = 1, TILE_CHECK = 2, TILE_DRAW = 3, MAP_COPY = 4, REDRAW = 5, SCREEN_COPY = 6
};

class TinyVCMIPhaseGuard
{
	uint32_t before;
public:
	explicit TinyVCMIPhaseGuard(TinyVCMIPhase now) : before(tv_prof_phase)
	{
		tv_prof_phase = static_cast<uint32_t>(now);
	}
	~TinyVCMIPhaseGuard() { tv_prof_phase = before; }
	TinyVCMIPhaseGuard(const TinyVCMIPhaseGuard &) = delete;
	TinyVCMIPhaseGuard & operator=(const TinyVCMIPhaseGuard &) = delete;
};
