#include "main_window.h"
#include <memory/sfmemory.h>

SQMainWindow::SQMainWindow(QWidget *parent, Qt::WindowFlags flags) : QMainWindow(parent, flags) {
	memory_system_config mem_cfg = {MEGABYTES(256)};
    SFTRACE("Main window");
	if (!sfmem_initialize_system(mem_cfg)) {
		SFFATAL("Failed to initialize memory system.");
		exit(1);
	}
}

SQMainWindow::~SQMainWindow() { sfmem_shutdown_system(); }
