#include "main_window.h"
#include "level_dock.h"
#include <QMenu>
#include <QMenuBar>
#include <QResizeEvent>
#include <QSettings>
#include <QTimer>
#include <memory/sfmemory.h>
#include <qapplication.h>
#include <qmainwindow.h>
#include <qnamespace.h>
constexpr auto SETTINGS_MAINWINDOW_GEOMETRY = "mainWindow/geometry";
constexpr auto SETTINGS_MAINWINDOW_STATE = "mainWindow/state";

SQMainWindow::SQMainWindow(QWidget *parent, Qt::WindowFlags flags) : QMainWindow(parent, flags) {
	memory_system_config mem_cfg = {MEGABYTES(256)};
	SFTRACE("Main window");
	if (!sfmem_initialize_system(mem_cfg)) {
		SFFATAL("Failed to initialize memory system.");
		exit(1);
	}
	init_docks();
	create_menus();
	read_settings();
}

SQMainWindow::~SQMainWindow() {
	write_settings();
	sfmem_shutdown_system();
}

void SQMainWindow::init_docks() {
	m_LevelDock = new SLevelDock(this);
	addDockWidget(Qt::RightDockWidgetArea, m_LevelDock);
}

void SQMainWindow::create_menus() {
	QAction *level_dock_action = m_LevelDock->toggleViewAction();
	level_dock_action->setText(tr("Level View"));
	QMenu *view_menu = menuBar()->addMenu(tr("&View"));
	view_menu->addAction(level_dock_action);
}

void SQMainWindow::write_settings() {
	QSettings settings("Sapfire", "UnderworldEditor");

	settings.setValue(SETTINGS_MAINWINDOW_GEOMETRY, saveGeometry());
	settings.setValue(SETTINGS_MAINWINDOW_STATE, saveState());
}

void SQMainWindow::read_settings() {
	QSettings settings("Sapfire", "UnderworldEditor");
	restoreGeometry(settings.value(SETTINGS_MAINWINDOW_GEOMETRY).toByteArray());
	restoreState(settings.value(SETTINGS_MAINWINDOW_STATE).toByteArray());
}

void SQMainWindow::closeEvent(QCloseEvent *event) {
	write_settings();
	QMainWindow::closeEvent(event);
}
