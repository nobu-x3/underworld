#include "scene_layer_editor.h"
#include "../assets/atlas_editor_manager.h"
#include "scene_data.h"
#include <QAction>
#include <QDrag>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QItemSelection>
#include <QListView>
#include <QMenu>
#include <QMimeData>
#include <QMouseEvent>
#include <QStandardItemModel>
#include <QToolButton>
#include <QVBoxLayout>
#include <QWidget>

SQSceneLayerWidget::SQSceneLayerWidget(QWidget *parent) : QWidget(parent) { setup_ui(); }

SQSceneLayerWidget::~SQSceneLayerWidget() {}

void SQSceneLayerWidget::setup_ui() {
	QVBoxLayout *main_layout = new QVBoxLayout(this);
	main_layout->setContentsMargins(0, 0, 0, 0);
	main_layout->setSpacing(5);
	m_LayerView = new QListView(this);
	m_LayerView->setSelectionMode(QAbstractItemView::SingleSelection);
	m_LayerView->setDragEnabled(true);
	m_LayerView->setAcceptDrops(true);
	m_LayerView->setDropIndicatorShown(true);
	m_LayerView->setDragDropMode(QAbstractItemView::InternalMove);
	m_LayerView->setContextMenuPolicy(Qt::CustomContextMenu);
	m_LayerModel = new QStandardItemModel(this);
	m_LayerView->setModel(m_LayerModel);
	connect(m_LayerView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &SQSceneLayerWidget::on_selection_changed);
	connect(m_LayerView, &QListView::customContextMenuRequested, this, &SQSceneLayerWidget::on_context_menu_requested);
	QHBoxLayout *button_layout = new QHBoxLayout();
	button_layout->setContentsMargins(0, 0, 0, 0);
	button_layout->setSpacing(2);
	m_AddButton = new QToolButton(this);
    m_AddButton->setText("+");
	/* m_AddButton->setIcon(QIcon(":/icons/add.png")); */
	m_AddButton->setToolTip("Add new layer");
	m_AddButton->setFixedSize(24, 24);
	connect(m_AddButton, &QToolButton::clicked, this, &SQSceneLayerWidget::on_add_layer_clicked);
	m_RemoveButton = new QToolButton(this);
    m_RemoveButton->setText("-");
	/* m_RemoveButton->setIcon(QIcon(":/icons/remove.png")); */
	m_RemoveButton->setToolTip("Remove selected layer");
	m_RemoveButton->setFixedSize(24, 24);
	connect(m_RemoveButton, &QToolButton::clicked, this, &SQSceneLayerWidget::on_remove_layer_clicked);
	m_UpButton = new QToolButton(this);
    m_UpButton->setText("↑");
	/* m_UpButton->setIcon(QIcon(":/icons/up.png")); */
	m_UpButton->setToolTip("Move layer up");
	m_UpButton->setFixedSize(24, 24);
	connect(m_UpButton, &QToolButton::clicked, this, &SQSceneLayerWidget::on_move_layer_up_clicked);
	m_DownButton = new QToolButton(this);
    m_DownButton->setText("↓");
	/* m_DownButton->setIcon(QIcon(":/icons/down.png")); */
	m_DownButton->setToolTip("Move layer down");
	m_DownButton->setFixedSize(24, 24);
	connect(m_DownButton, &QToolButton::clicked, this, &SQSceneLayerWidget::on_move_layer_down_clicked);
	button_layout->addWidget(m_AddButton);
	button_layout->addWidget(m_RemoveButton);
	button_layout->addStretch();
	button_layout->addWidget(m_UpButton);
	button_layout->addWidget(m_DownButton);
	main_layout->addLayout(button_layout);
	main_layout->addWidget(m_LayerView);
	update_button_states();
}

void SQSceneLayerWidget::set_scene_data(SSceneData *scene_data) {
	m_SceneData = scene_data;
	refresh_layers();
}
void SQSceneLayerWidget::refresh_layers() {
	if (!m_SceneData)
		return;
	m_LayerModel->clear();
	const QVector<SLayerData> &layers = m_SceneData->layers();
	for (int i = 0; i < layers.size(); i++) {
		const SLayerData &layer = layers[i];
		QStandardItem *item = new QStandardItem();
		QString atlas_name = QFileInfo(layer.atlas_meta_full_path).baseName();
		item->setText(QString("Layer %1: %2").arg(i + 1).arg(atlas_name));
		item->setData(layer.atlas_meta_full_path, Qt::UserRole);
		item->setData(i, Qt::UserRole + 1); // Store original index
		item->setEditable(false);
		m_LayerModel->appendRow(item);
	}
	if (m_LayerModel->rowCount() > 0) {
		m_LayerView->selectionModel()->select(m_LayerModel->index(0, 0), QItemSelectionModel::SelectCurrent);
	}
	update_button_states();
}

void SQSceneLayerWidget::on_add_layer_clicked() { emit add_layer_requested(); }
void SQSceneLayerWidget::on_remove_layer_clicked() {
	if (!m_SceneData || !m_LayerView->selectionModel()->hasSelection())
		return;
	QModelIndex index = m_LayerView->selectionModel()->currentIndex();
	if (!index.isValid())
		return;
	int layer_index = m_LayerModel->itemFromIndex(index)->data(Qt::UserRole + 1).toInt();
	m_SceneData->remove_layer(layer_index);
	refresh_layers();
}

void SQSceneLayerWidget::on_move_layer_up_clicked() {
	if (!m_SceneData || !m_LayerView->selectionModel()->hasSelection())
		return;
	QModelIndex index = m_LayerView->selectionModel()->currentIndex();
	if (!index.isValid() || index.row() <= 0)
		return;
	int layer_index = m_LayerModel->itemFromIndex(index)->data(Qt::UserRole + 1).toInt();
	if (m_SceneData->move_layer(layer_index, layer_index - 1)) {
		refresh_layers();
		m_LayerView->selectionModel()->select(m_LayerModel->index(index.row() - 1, 0), QItemSelectionModel::SelectCurrent);
		emit layers_reordered();
	}
}

void SQSceneLayerWidget::on_move_layer_down_clicked() {
	if (!m_SceneData || !m_LayerView->selectionModel()->hasSelection())
		return;
	QModelIndex index = m_LayerView->selectionModel()->currentIndex();
	if (!index.isValid() || index.row() >= m_LayerModel->rowCount() - 1)
		return;
	int layer_index = m_LayerModel->itemFromIndex(index)->data(Qt::UserRole + 1).toInt();
	if (m_SceneData->move_layer(layer_index, layer_index + 1)) {
		refresh_layers();
		m_LayerView->selectionModel()->select(m_LayerModel->index(index.row() + 1, 0), QItemSelectionModel::SelectCurrent);
		emit layers_reordered();
	}
}

void SQSceneLayerWidget::on_selection_changed(const QItemSelection &selected, const QItemSelection &deselected) {
	if (selected.indexes().isEmpty())
		return;
	QModelIndex index = selected.indexes().first();
	if (index.isValid()) {
		int layer_index = m_LayerModel->itemFromIndex(index)->data(Qt::UserRole + 1).toInt();
		emit layer_selection_changed(layer_index);
	}
	update_button_states();
}

void SQSceneLayerWidget::on_context_menu_requested(const QPoint &pos) {
	QModelIndex index = m_LayerView->indexAt(pos);
	if (!index.isValid())
		return;
	QMenu menu(this);
	QAction *move_up_action = menu.addAction("Move Up");
	QAction *move_down_action = menu.addAction("Move Down");
	menu.addSeparator();
	QAction *remove_action = menu.addAction("Remove Layer");
	connect(move_up_action, &QAction::triggered, this, &SQSceneLayerWidget::on_move_layer_up_clicked);
	connect(move_down_action, &QAction::triggered, this, &SQSceneLayerWidget::on_move_layer_down_clicked);
	connect(remove_action, &QAction::triggered, this, &SQSceneLayerWidget::on_remove_layer_clicked);
	menu.exec(m_LayerView->viewport()->mapToGlobal(pos));
}

void SQSceneLayerWidget::update_button_states() {
	bool has_selection = m_LayerView->selectionModel()->hasSelection();
	QModelIndex index = m_LayerView->selectionModel()->currentIndex();
	m_RemoveButton->setEnabled(has_selection);
	m_UpButton->setEnabled(has_selection && index.row() > 0);
	m_DownButton->setEnabled(has_selection && index.row() < m_LayerModel->rowCount() - 1);
}
