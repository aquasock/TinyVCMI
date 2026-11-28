// SPDX-License-Identifier: GPL-3.0-only
//
// VCMI on the AE350.  VCMI's main (clientapp/EntryPoint.cpp, renamed by
// firmware/vcmi/vcmi-1.7.5-ae350.patch) runs on a thread of its own with a
// large stack in the DDR3, since the boot stack is small and VCMI's loading
// recurses deeply through JSON and the map loaders; this thread waits for it
// and reports how it ended.
#include <cstdio>
#include <exception>
#include <pthread.h>

int tinyvcmi_client_main(int argc, char *argv[]);

static constexpr size_t client_stack = 16u << 20;
static int exit_code = -1;

static void *client(void *)
{
	static char arg0[] = "vcmiclient", nointro[] = "--nointro";
	static char *argv[] = {arg0, nointro, nullptr};
	try {
		exit_code = tinyvcmi_client_main(2, argv);
	} catch (const std::exception &e) {
		std::printf("TinyVCMI VCMI threw: %s\n", e.what());
	} catch (...) {
		std::printf("TinyVCMI VCMI threw an unknown exception\n");
	}
	return nullptr;
}

int main()
{
	std::printf("TinyVCMI VCMI 1.7.5\n");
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
	std::printf("TinyVCMI VCMI ended, code %d\n", exit_code);
	return exit_code;
}
