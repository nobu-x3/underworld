#include "level_dock.h"
#include "level_view.h"

SQLevelDock::SQLevelDock(QWidget *parent) : QDockWidget("Level View", parent) {
	m_LevelView = new SQLevelView(this);
	setWidget(m_LevelView);
	setObjectName("LevelDock");
}

SQLevelDock::~SQLevelDock() {}