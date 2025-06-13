#include "level_dock.h"
#include "level_view.h"
#include <linux/v4l2-controls.h>
#include <qdockwidget.h>

SLevelDock::SLevelDock(QWidget* parent) : QDockWidget("Level View", parent) {
    m_LevelView = new SLevelView(this);
    setWidget(m_LevelView);
    setObjectName("LevelDock");
}

SLevelDock::~SLevelDock() {}