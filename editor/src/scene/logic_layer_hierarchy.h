#pragma once

#include "../editor_core.h"
#include <QWidget>
#include "../entities/entity.h"

class QTreeView;
class SQEntityTreeModel;
class SLogicLayer;

class SQLogicLayerSceneHierarchy : public QWidget {
	Q_OBJECT
  public:
	explicit SQLogicLayerSceneHierarchy(QWidget *parent = nullptr);
	~SQLogicLayerSceneHierarchy();
	result<> set_layer_data(SLogicLayer *layer);

  private slots:
	void show_context_menu(const QPoint &pos);

  signals:
	void entity_selection_changed(const QVector<SEntity *> &selection);
	void add_entity_request(const SEntity *entity);
	void delete_entity_request(const SEntity *entity);

  private:
	QTreeView *m_Hierarchy;
	SLogicLayer *m_CurrentLayer;
};
