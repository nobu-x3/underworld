#include "main_window.h"
#include "level_view.h"
#include <QResizeEvent>
#include <QTimer>
#include <memory/sfmemory.h>
#include <qapplication.h>

SQMainWindow::SQMainWindow(QWidget *parent, Qt::WindowFlags flags) : QMainWindow(parent, flags) {
	memory_system_config mem_cfg = {MEGABYTES(256)};
	SFTRACE("Main window");
	if (!sfmem_initialize_system(mem_cfg)) {
		SFFATAL("Failed to initialize memory system.");
		exit(1);
	}
	SLevelView *level_view = new SLevelView(this);
}

SQMainWindow::~SQMainWindow() { sfmem_shutdown_system(); }
