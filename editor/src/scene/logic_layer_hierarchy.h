#pragma once

#include "../editor_core.h"
#include <QWidget>

class QTreeView;
class SEntity;
class SQEntityTreeModel;
class SLogicLayer;

class SQLogicLayerSceneHierarchy : public QWidget {
	Q_OBJECT
  public:
	explicit SQLogicLayerSceneHierarchy(QWidget *parent = nullptr);
	~SQLogicLayerSceneHierarchy();
	result<> set_layer_data(SLogicLayer *layer);

  signals:
	void entity_selection_changed(const QVector<const SEntity *> &selection);

  private:
	QTreeView *m_Hierarchy;
};
