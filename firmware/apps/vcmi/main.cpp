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

int tinyvcmi_client_main(int argc, char *argv[]);
// The video driver's page check and its surface-copy switch
// (firmware/sdl/SDL_tinyvcmivideo.c).
extern "C" int tv_video_check;
extern "C" int tv_video_sblit_off;

static constexpr size_t client_stack = 16u << 20;
static int exit_code = -1;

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
