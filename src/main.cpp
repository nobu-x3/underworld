#include "app.h"
#define WINDOWFLAG_RESIZEABLE 0x0000000000000020
int main(int argc, char **argv) {

	app::InitParams params = {"underworld", WINDOWFLAG_RESIZEABLE};
	app::Context ctx = {0};
	app::AppResult::TYPE res = app::init(&ctx, params);
	if (res != app::AppResult::Success)
		return -1;
	return app::exec(&ctx);
}
