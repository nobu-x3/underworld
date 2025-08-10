#include "logic_layer_hierarchy.h"
#include "../entities/entity.h"
#include "logic_layer_model.h"
#include "scene_data.h"
#include <QMenu>
#include <QTreeView>
#include <QVBoxLayout>

SQLogicLayerSceneHierarchy::SQLogicLayerSceneHierarchy(QWidget *parent) : QWidget(parent), m_Hierarchy(new QTreeView(this)) {
	QVBoxLayout *layout = new QVBoxLayout;
	layout->addWidget(m_Hierarchy);
	setLayout(layout);
	m_Hierarchy->setContextMenuPolicy(Qt::CustomContextMenu);
	connect(m_Hierarchy, &QTreeView::customContextMenuRequested, this, &SQLogicLayerSceneHierarchy::show_context_menu);
}

result<> SQLogicLayerSceneHierarchy::set_layer_data(SLogicLayer *layer) {
	m_CurrentLayer = layer;
	if (!layer)
		return make_error("SQLogicLayerSceneHierarchy::set_layer_data - Given layer is null.");
	QAbstractItemModel *old_model = m_Hierarchy->model();
	QItemSelectionModel *old_selection_model = m_Hierarchy->selectionModel();
	SQEntityTreeModel *new_model = new SQEntityTreeModel(&layer->entities);
	SQEntitySelectionModel *new_selection_model = new SQEntitySelectionModel(new_model);
	connect(new_selection_model, &SQEntitySelectionModel::entities_selected, this, [this](const QVector<SEntity *> &selection) { emit entity_selection_changed(selection); });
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

void SQLogicLayerSceneHierarchy::show_context_menu(const QPoint &pos) {
	if (!m_CurrentLayer)
		return;
	QModelIndex index = m_Hierarchy->indexAt(pos);
	SQEntityTreeModel *model = static_cast<SQEntityTreeModel *>(m_Hierarchy->model());
	SEntity *entity = model->entity(index);
	QMenu context_menu;
	QAction *add_entity_action = context_menu.addAction("Add");
	QAction *delete_entity_action = context_menu.addAction("Delete");
	QAction *selectedAction = context_menu.exec(m_Hierarchy->viewport()->mapToGlobal(pos));
	if (selectedAction == add_entity_action) {
		emit add_entity_request(entity);
		if (!entity) {
			m_CurrentLayer->entities.emplace_back();
		} else {
			SEntity new_entity{entity->id()};
			entity->add_child(std::move(new_entity));
		}
		model->reload();
	} else if (selectedAction == delete_entity_action) {
		emit delete_entity_request(entity);
		assert(entity);
		model->reload();
	}
}
