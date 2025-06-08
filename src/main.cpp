#include "app.h"
#include <core.h>
#include <memory/sfmemory.h>
#define WINDOWFLAG_RESIZEABLE 0x0000000000000020
int main(int argc, char **argv) {
	core::mem::memory_system_config mem_cfg = {MEGABYTES(256)};
	if(!core::mem::initialize_system(mem_cfg)) {
		SFFATAL("Failed to initialize memory system.");
		return 1;
	}
	defer { core::mem::shutdown_system(); };
	app::InitParams params = {"underworld", WINDOWFLAG_RESIZEABLE};
	app::Context ctx = {0};
	app::AppResult::TYPE res = app::init(&ctx, params);
	if (res != app::AppResult::Success)
		return -1;
	return app::exec(&ctx);
}
