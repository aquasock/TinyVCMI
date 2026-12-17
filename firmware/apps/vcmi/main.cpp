// SPDX-License-Identifier: GPL-3.0-only
//
// VCMI on the AE350.  VCMI's main (clientapp/EntryPoint.cpp, renamed by
// firmware/vcmi/vcmi-1.7.5-ae350.patch) runs on a thread of its own with a
// large stack in the DDR3, since the boot stack is small and VCMI's loading
// recurses deeply through JSON and the map loaders; this thread waits for it
// and reports how it ended.  Its command line is TV_VCMI_ARGS and, with
// TV_PROFILE_HZ set, the sampling profiler runs from the start (Makefile).
#include <cstdio>
#include <cstring>
#include <exception>
#include <pthread.h>
#include <string>
#include <vector>

#include "tv_profile.h"

// The runtime's in-memory /ram tree (firmware/rt/files.h, ramfs.c).
extern "C" int tv_ram_mkdir(const char *name);

int tinyvcmi_client_main(int argc, char *argv[]);
// The video driver's page check and its surface-copy switch
// (firmware/sdl/SDL_tinyvcmivideo.c).
extern "C" int tv_video_check;
extern "C" int tv_video_sblit_off;
extern "C" int tv_video_pal8_off;
// The adventure map's pan snap (client/mapView/MapViewModel.cpp in the patch).
extern "C" int tinyvcmi_map_snap;
// Its kept animated tiles and its animation step (MapViewCache.cpp and
// MapViewController.cpp there).
extern "C" int tinyvcmi_map_cache;
extern "C" int tinyvcmi_anim_step;

static constexpr size_t client_stack = 16u << 20;
static int exit_code = -1;

// The display is a 1280x720 raster with an 800x600 window centred in it
// (firmware/sdl/SDL_tinyvcmivideo.c: WIN_X, WIN_Y, WIN_W, WIN_H), and the video
// driver refuses a window of any other size.  VCMI takes its resolution from
// its own settings, whose schema default is 1280x720, and this port keeps
// those settings in /ram, which is empty at every boot -- so without this the
// first frame of every session asks for a window the driver cannot give it.
// Seeding the file is the same mechanism MiSTer-VCMI uses (its scripts/bundle.sh
// writes save/settings.json with 800x600 before starting the client).  A
// partial file is expected: VCMI fills every unlisted key from its schema.
// An existing file is left alone, so a session's own settings survive.
static void seed_resolution()
{
	static const char settings[] =
		"{\n"
		"\t\"video\" : {\n"
		"\t\t\"resolution\" : { \"width\" : 800, \"height\" : 600, \"scaling\" : 0 },\n"
		"\t\t\"fullscreen\" : false,\n"
		"\t\t\"realFullscreen\" : false\n"
		"\t},\n"
		/* Music is on, and so are the sound effects: both go through the
		   same SDL_mixer device (core-log entry 24).  Music was 0 while only
		   the effects were being judged (entry 23); a zero music volume is
		   silent even with the MP3 decoder linked, so this is the switch
		   that makes the main menu's track audible. */
		"\t\"general\" : {\n"
		"\t\t\"music\" : 88,\n"
		"\t\t\"sound\" : 88\n"
		"\t},\n"
		/* The hero's walk is paced by this, not by the frame rate:
		   MapViewController::tick advances progress by timeDelta / heroMoveTime,
		   so a tile takes heroMoveTime of wall clock however fast frames are.
		   The schema default is 150 and this port keeps it (core-log entry 28).
		   60 was measured on the board and is about 1.4 tiles per presented
		   frame at the roughly 83 ms a moving frame takes, so a tile completes
		   without being drawn and the walk reads as skipped animation.  The
		   value is a speed-versus-smoothness trade, not a free win; both
		   improve only when a moving frame costs less. */
		"\t\"adventure\" : {\n"
		"\t\t\"heroMoveTime\" : 150,\n"
		"\t\t\"enemyMoveTime\" : 150\n"
		"\t}\n"
		"}\n";
	const char *path = "/ram/config/settings.json";

	if (FILE *have = std::fopen(path, "rb")) {
		std::fclose(have);
		return;
	}
	(void)tv_ram_mkdir("/ram/config");
	FILE *f = std::fopen(path, "wb");
	if (!f) {
		std::printf("TinyVCMI: cannot write %s; VCMI will ask for 1280x720\n", path);
		return;
	}
	std::fwrite(settings, 1, sizeof settings - 1, f);
	std::fclose(f);
	std::printf("TinyVCMI: VCMI resolution set to 800x600 in %s\n", path);
}

static void *client(void *)
{
	static std::vector<std::string> words;
	static std::vector<char *> argv;
	words.push_back("vcmiclient");
	std::string args = TV_VCMI_ARGS;
	for (size_t at = 0; at < args.size();) {
		size_t end = args.find(' ', at);
		if (end == std::string::npos)
			end = args.size();
		if (end > at)
			words.push_back(args.substr(at, end - at));
		at = end + 1;
	}
	for (auto &w : words)
		argv.push_back(w.data());
	argv.push_back(nullptr);
	try {
		exit_code = tinyvcmi_client_main((int)words.size(), argv.data());
	} catch (const std::exception &e) {
		std::printf("TinyVCMI VCMI threw: %s\n", e.what());
	} catch (...) {
		std::printf("TinyVCMI VCMI threw an unknown exception\n");
	}
	return nullptr;
}

int main()
{
	std::printf("TinyVCMI VCMI 1.7.5, args \"%s\"\n", TV_VCMI_ARGS);
	seed_resolution();
	if (TV_PROFILE_HZ) {
		int rc = tv_profile_start(TV_PROFILE_HZ, TV_PROFILE_MS);
		std::printf("TinyVCMI profiler %s: %d Hz, a window every %d ms\n", rc ? "FAILED" : "on",
			    TV_PROFILE_HZ, TV_PROFILE_MS);
	}
	tv_video_check = TV_VIDEO_CHECK;
	if (TV_VIDEO_CHECK)
		std::printf("TinyVCMI video page check on\n");
	tv_video_sblit_off = !TV_SURFACE_BLIT;
	std::printf("TinyVCMI surface copies on the %s\n", TV_SURFACE_BLIT ? "blitter" : "A25");
	tv_video_pal8_off = !TV_PAL8_BLIT;
	std::printf("TinyVCMI palette blits on the %s\n", TV_PAL8_BLIT ? "blitter" : "A25");
	tinyvcmi_map_snap = TV_MAP_SNAP;
	std::printf("TinyVCMI map pans in steps of %d pixels\n", TV_MAP_SNAP > 1 ? TV_MAP_SNAP : 1);
	tinyvcmi_map_cache = TV_MAP_CACHE;
	tinyvcmi_anim_step = TV_MAP_ANIM_STEP;
	std::printf("TinyVCMI map animation step %d ms, kept tiles %s\n", TV_MAP_ANIM_STEP,
		    TV_MAP_CACHE == 2 ? "checked" : TV_MAP_CACHE ? "on" : "off");
	std::fflush(stdout);
	pthread_attr_t attr;
	pthread_t thread;
	pthread_attr_init(&attr);
	pthread_attr_setstacksize(&attr, client_stack);
	if (pthread_create(&thread, &attr, client, nullptr) != 0) {
		std::printf("TinyVCMI VCMI: no thread for the client\n");
		return 2;
	}
	pthread_join(thread, nullptr);
	if (TV_PROFILE_HZ)
		tv_profile_stop();
	std::printf("TinyVCMI VCMI ended, code %d\n", exit_code);
	return exit_code;
}
