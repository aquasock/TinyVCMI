// SPDX-License-Identifier: GPL-3.0-only
//
// Names what VCMI's render thread is doing for the sampling profiler's TVFR
// lines (firmware/rt/include/tv_profile.h): a guard sets the phase for its
// scope and puts the previous one back, so phases nest.  One store each way;
// it costs nothing that matters with the profiler off.
#pragma once
#include <cstdint>

extern "C" volatile uint32_t tv_prof_phase;
extern "C" volatile uint32_t tv_prof_event;	// nonzero while a hero walks or an AI takes its turn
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

// A named span for the profiler's TVSP lines (tv_profile.h), from here to the end
// of the scope.  The name must be a literal or otherwise live for the whole run.
struct TinyVCMISpanData { uint32_t start, own, thread; };	// struct tv_prof_span
extern "C" void tv_prof_span_begin(TinyVCMISpanData *);
extern "C" void tv_prof_span_end(const TinyVCMISpanData *, const char *);

class TinyVCMISpan
{
	TinyVCMISpanData data{};
	const char * name;
public:
	explicit TinyVCMISpan(const char * name) : name(name) { tv_prof_span_begin(&data); }
	~TinyVCMISpan() { tv_prof_span_end(&data, name); }
	TinyVCMISpan(const TinyVCMISpan &) = delete;
	TinyVCMISpan & operator=(const TinyVCMISpan &) = delete;
};

// Sets tv_prof_event for its scope, to tag the profiler's samples.
class TinyVCMIEvent
{
public:
	TinyVCMIEvent() { tv_prof_event = tv_prof_event + 1; }
	~TinyVCMIEvent() { tv_prof_event = tv_prof_event - 1; }
	TinyVCMIEvent(const TinyVCMIEvent &) = delete;
	TinyVCMIEvent & operator=(const TinyVCMIEvent &) = delete;
};
