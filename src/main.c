#include "app.h"
#include <core.h>
#include <memory/sfmemory.h>
#include <logger.h>
#define WINDOWFLAG_RESIZEABLE 0x0000000000000020

int main(int argc, char **argv) {
	memory_system_config mem_cfg = {MEGABYTES(256)};
	if(!sfmem_initialize_system(mem_cfg)) {
		SFFATAL("Failed to initialize memory system.");
		return 1;
	}
	defer { sfmem_shutdown_system(); };
	AppInitParams params = {"underworld", WINDOWFLAG_RESIZEABLE};
	AppContext ctx = {0};
	AppResult res = app_init(&ctx, params);
	if (res != APPRESULT_SUCCESS)
		return -1;
	return app_exec(&ctx);
}
