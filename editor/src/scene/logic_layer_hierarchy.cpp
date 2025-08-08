#include "logic_layer_hierarchy.h"
#include "../entities/entity.h"
#include "logic_layer_model.h"
#include "scene_data.h"
#include <QTreeView>

SQLogicLayerSceneHierarchy::SQLogicLayerSceneHierarchy(QWidget *parent) : QWidget(parent), m_Hierarchy(new QTreeView(this)) {}

result<> SQLogicLayerSceneHierarchy::set_layer_data(SLogicLayer *layer) {
	if (!layer)
		return make_error("SQLogicLayerSceneHierarchy::set_layer_data - Given layer is null.");
	QAbstractItemModel *old_model = m_Hierarchy->model();
	QItemSelectionModel *old_selection_model = m_Hierarchy->selectionModel();
	SQEntityTreeModel *new_model = new SQEntityTreeModel(&layer->entities);
	SQEntitySelectionModel *new_selection_model = new SQEntitySelectionModel(new_model);
	connect(new_selection_model, &SQEntitySelectionModel::entities_selected, this, [this](const QVector<const SEntity *> &selection) { emit entity_selection_changed(selection); });
	m_Hierarchy->setModel(new_model);
	m_Hierarchy->setSelectionModel(new_selection_model);
	m_Hierarchy->setSelectionMode(QAbstractItemView::SelectionMode::SingleSelection); // for now
	if (old_model)
		delete old_model;
	if (old_selection_model)
		delete old_selection_model;
	return result<>::success;
}

SQLogicLayerSceneHierarchy::~SQLogicLayerSceneHierarchy() {}
