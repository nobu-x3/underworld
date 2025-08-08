#include "scene_layer_editor.h"
#include "../assets/asset_filter_proxy.h"
#include "../assets/asset_select_dialog.h"
#include "../assets/file_system_model.h"
#include "scene_data.h"
#include "scene_editor_manager.h"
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

SQSceneLayerEditor::SQSceneLayerEditor(SQFileSystemModel *model, QWidget *parent) : QWidget(parent), m_Model(model), m_SceneData(nullptr) { setup_ui(); }

SQSceneLayerEditor::~SQSceneLayerEditor() {}

void SQSceneLayerEditor::setup_ui() {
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
	connect(m_LayerView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &SQSceneLayerEditor::on_selection_changed);
	connect(m_LayerView, &QListView::customContextMenuRequested, this, &SQSceneLayerEditor::on_context_menu_requested);
	QHBoxLayout *button_layout = new QHBoxLayout();
	button_layout->setContentsMargins(0, 0, 0, 0);
	button_layout->setSpacing(2);
	QAction *add_tilemap_layer_action = new QAction;
	add_tilemap_layer_action->setText("Tilemap");
	connect(add_tilemap_layer_action, &QAction::triggered, this, &SQSceneLayerEditor::on_add_tilemap_layer_clicked);
	QAction *add_logic_layer_action = new QAction;
	add_logic_layer_action->setText("Logic");
	connect(add_logic_layer_action, &QAction::triggered, this, &SQSceneLayerEditor::on_add_logic_layer_clicked);
	QMenu *add_ctx_menu = new QMenu;
	add_ctx_menu->addAction(add_tilemap_layer_action);
	add_ctx_menu->addAction(add_logic_layer_action);
	m_AddButton = new QToolButton(this);
	m_AddButton->setPopupMode(QToolButton::InstantPopup);
	m_AddButton->setMenu(add_ctx_menu);
	m_AddButton->setText("+");
	/* m_AddButton->setIcon(QIcon(":/icons/add.png")); */
	m_AddButton->setToolTip("Add new layer");
	m_AddButton->setFixedSize(24, 24);
	m_RemoveButton = new QToolButton(this);
	m_RemoveButton->setText("-");
	/* m_RemoveButton->setIcon(QIcon(":/icons/remove.png")); */
	m_RemoveButton->setToolTip("Remove selected layer");
	m_RemoveButton->setFixedSize(24, 24);
	connect(m_RemoveButton, &QToolButton::clicked, this, &SQSceneLayerEditor::on_remove_layer_clicked);
	m_UpButton = new QToolButton(this);
	m_UpButton->setText("↑");
	/* m_UpButton->setIcon(QIcon(":/icons/up.png")); */
	m_UpButton->setToolTip("Move layer up");
	m_UpButton->setFixedSize(24, 24);
	connect(m_UpButton, &QToolButton::clicked, this, &SQSceneLayerEditor::on_move_layer_up_clicked);
	m_DownButton = new QToolButton(this);
	m_DownButton->setText("↓");
	/* m_DownButton->setIcon(QIcon(":/icons/down.png")); */
	m_DownButton->setToolTip("Move layer down");
	m_DownButton->setFixedSize(24, 24);
	connect(m_DownButton, &QToolButton::clicked, this, &SQSceneLayerEditor::on_move_layer_down_clicked);
	button_layout->addWidget(m_AddButton);
	button_layout->addWidget(m_RemoveButton);
	button_layout->addStretch();
	button_layout->addWidget(m_UpButton);
	button_layout->addWidget(m_DownButton);
	main_layout->addLayout(button_layout);
	main_layout->addWidget(m_LayerView);
	update_button_states();
}

void SQSceneLayerEditor::set_scene_data(SSceneData *scene_data) {
	m_SceneData = scene_data;
	refresh_layers();
}

void SQSceneLayerEditor::refresh_layers() {
	if (!m_SceneData)
		return;
	m_LayerModel->clear();
	const std::vector<std::shared_ptr<ILayer>> &layers = m_SceneData->layers();
	for (int i = 0; i < layers.size(); i++) {
		const auto *layer = layers[i].get();
		QStandardItem *item = new QStandardItem();
		switch (layer->layer_type()) {
		case ELayerType::Logic: {
			const auto *logic_layer = static_cast<const SLogicLayer *>(layer);
			item->setText(QString("Layer %1: Logic").arg(i + 1));
			// item->setData(tilemap->atlas_full_path, Qt::UserRole);
			break;
		}
		case ELayerType::Tilemap: {
			const auto *tilemap = static_cast<const STilemapLayer *>(layer);
			QString atlas_name = QFileInfo(tilemap->atlas_full_path).baseName();
			item->setText(QString("Layer %1: %2").arg(i + 1).arg(atlas_name));
			item->setData(tilemap->atlas_full_path, Qt::UserRole);
		} break;
		}
		item->setData(i, Qt::UserRole + 1); // Store original index
		item->setEditable(false);
		m_LayerModel->appendRow(item);
	}
	if (m_LayerModel->rowCount() > 0) {
		m_LayerView->selectionModel()->select(m_LayerModel->index(0, 0), QItemSelectionModel::SelectCurrent);
	}
	update_button_states();
}

void SQSceneLayerEditor::on_add_tilemap_layer_clicked() {
	if (!m_SceneData)
		return;
	int result;
	SQAssetFilterProxyModel model{m_Model};
	model.set_asset_filter_type(EAssetFilterType::Atlas);
	QStringList selected_atlases = SQAssetSelectDialog::show({}, &model, result, QAbstractItemView::SingleSelection);
	if (result == SQAssetSelectDialog::Accepted && selected_atlases.size() == 1) {
		m_SceneData->add_tilemap_layer(selected_atlases[0]);
		refresh_layers();
	}
}

void SQSceneLayerEditor::on_add_logic_layer_clicked() {
	if (!m_SceneData)
		return;
	m_SceneData->add_empty_logic_layer();
	refresh_layers();
}

void SQSceneLayerEditor::on_remove_layer_clicked() {
	if (!m_SceneData || !m_LayerView->selectionModel()->hasSelection())
		return;
	QModelIndex index = m_LayerView->selectionModel()->currentIndex();
	if (!index.isValid())
		return;
	int layer_index = m_LayerModel->itemFromIndex(index)->data(Qt::UserRole + 1).toInt();
	m_SceneData->remove_layer(layer_index);
	refresh_layers();
}

void SQSceneLayerEditor::on_move_layer_up_clicked() {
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

void SQSceneLayerEditor::on_move_layer_down_clicked() {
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

void SQSceneLayerEditor::on_selection_changed(const QItemSelection &selected, const QItemSelection &deselected) {
	if (selected.indexes().isEmpty()) {
		emit tilemap_layer_selection_changed("", -1);
		return;
	}
	QModelIndex index = selected.indexes().first();
	if (index.isValid()) {
		int layer_index = m_LayerModel->itemFromIndex(index)->data(Qt::UserRole + 1).toInt();
		emit layer_selection_about_to_change();
		ILayer *layer = m_SceneData->layers()[layer_index].get();
		switch (layer->layer_type()) {
		case ELayerType::Logic: {
			auto *logic_layer = static_cast<SLogicLayer *>(layer);
			emit logic_layer_selection_changed(logic_layer);
		} break;
		case ELayerType::Tilemap: {
			auto *tilemap = static_cast<STilemapLayer *>(layer);
			emit tilemap_layer_selection_changed(tilemap->atlas_full_path, layer_index);
		} break;
		}
	}
	update_button_states();
}

void SQSceneLayerEditor::on_context_menu_requested(const QPoint &pos) {
	QModelIndex index = m_LayerView->indexAt(pos);
	if (!index.isValid())
		return;
	QMenu menu(this);
	QAction *move_up_action = menu.addAction("Move Up");
	QAction *move_down_action = menu.addAction("Move Down");
	menu.addSeparator();
	QAction *remove_action = menu.addAction("Remove Layer");
	connect(move_up_action, &QAction::triggered, this, &SQSceneLayerEditor::on_move_layer_up_clicked);
	connect(move_down_action, &QAction::triggered, this, &SQSceneLayerEditor::on_move_layer_down_clicked);
	connect(remove_action, &QAction::triggered, this, &SQSceneLayerEditor::on_remove_layer_clicked);
	menu.exec(m_LayerView->viewport()->mapToGlobal(pos));
}

void SQSceneLayerEditor::update_button_states() {
	bool is_null = m_SceneData == nullptr;
	m_AddButton->setEnabled(!is_null);
	m_RemoveButton->setEnabled(!is_null);
	m_DownButton->setEnabled(!is_null);
	m_UpButton->setEnabled(!is_null);
	if (is_null)
		return;
	bool has_selection = m_LayerView->selectionModel()->hasSelection();
	QModelIndex index = m_LayerView->selectionModel()->currentIndex();
	m_RemoveButton->setEnabled(has_selection);
	m_UpButton->setEnabled(has_selection && index.row() > 0);
	m_DownButton->setEnabled(has_selection && index.row() < m_LayerModel->rowCount() - 1);
}

void SQSceneLayerEditor::on_new_scene_selected(QString full_path) { set_scene_data(SEditorSceneManager::instance().get_scene(full_path)); }
