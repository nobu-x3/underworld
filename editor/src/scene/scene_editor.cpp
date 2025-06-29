#include "scene_editor.h"
#include "../assets/asset_filter_proxy.h"
#include "../assets/asset_select_dialog.h"
#include "../assets/atlas_editor_manager.h"
#include "../assets/file_system_model.h"
#include "../editor_file_system.h"
#include "atlas_brush_picker.h"
#include "scene_drawer.h"
#include "scene_editor_manager.h"
#include "scene_layer_editor.h"
#include <QComboBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImage>
#include <QToolBar>
#include <QVBoxLayout>

SQSceneEditor::SQSceneEditor(SQFileSystemModel *model, QWidget *parent)
	: QWidget(parent), m_SceneDrawer(new SQSceneDrawer(this)), m_AtlasBrushPicker(new SQAtlasBrushPicker(model, this)), m_SceneLayerWidget(new SQSceneLayerEditor(this)) {
	m_Model = new SQAssetFilterProxyModel(model, this);
	m_Model->set_asset_filter_type(EAssetFilterType::Scene);
	m_SceneSelector = new QComboBox(this);
	m_EditSceneAtlases = new QAction("Edit Atlases");
	m_NewSceneAction = new QAction("New Scene");
	m_SaveSceneAction = new QAction("Save Scene");
	auto &&setup_models = [=] {
		connect(m_SceneSelector, &QComboBox::currentIndexChanged, this, &SQSceneEditor::on_current_scene_changed);
		m_SceneSelector->setModel(m_Model);
		connect(m_NewSceneAction, &QAction::triggered, [this](bool) { on_new_scene_requested(); });
	};
	if (model->is_loaded())
		setup_models();
	else
		connect(model, &SQFileSystemModel::loading_finished, [this, setup_models]() { setup_models(); });
	QToolBar *tool_bar = new QToolBar(this);
	tool_bar->setMovable(false);
	tool_bar->setFloatable(false);
	tool_bar->addWidget(m_SceneSelector);
	tool_bar->addAction(m_EditSceneAtlases);
	tool_bar->addAction(m_NewSceneAction);
	tool_bar->addAction(m_SaveSceneAction);
	QVBoxLayout *main_layout = new QVBoxLayout;
	QVBoxLayout *brush_editor_layout = new QVBoxLayout;
	brush_editor_layout->setContentsMargins(0, 0, 0, 0); // Remove margins
	brush_editor_layout->setSpacing(0);					 // Remove spacing
	QWidget *atlas_controls_widget = new QWidget;
	atlas_controls_widget->setLayout(m_AtlasBrushPicker->get_controls_layout());
	QToolBar *brush_toolbar = new QToolBar(this);
	brush_toolbar->setMovable(false);
	brush_toolbar->setFloatable(false);
	brush_toolbar->addWidget(atlas_controls_widget);
	brush_editor_layout->addWidget(brush_toolbar);
	brush_editor_layout->addWidget(m_AtlasBrushPicker);
	main_layout->addWidget(tool_bar);
	main_layout->addWidget(m_SceneDrawer);
	main_layout->addLayout(brush_editor_layout);
    main_layout->addWidget(m_SceneLayerWidget);
	main_layout->setContentsMargins(0, 0, 0, 0); // Remove margins
	main_layout->setSpacing(0);					 // Remove spacing
	setLayout(main_layout);
	connect(m_AtlasBrushPicker, &SQAtlasBrushPicker::brush_changed, this, &SQSceneEditor::on_brush_changed);
	connect(m_SaveSceneAction, &QAction::triggered, this, &SQSceneEditor::on_scene_save_requested);
	connect(m_EditSceneAtlases, &QAction::triggered, this, &SQSceneEditor::on_edit_current_scenes_atlases_requested);
}

SQSceneEditor::~SQSceneEditor() {}

void SQSceneEditor::on_current_scene_changed(int index) {
	QModelIndex full_path_index = m_Model->index(index, EFileModelField::PATH);
	QString full_path = full_path_index.data().toString();
	m_CurrentScene = SEditorSceneManager::instance().get_scene(full_path);
	m_SceneDrawer->set_scene_data(m_CurrentScene);
}

void SQSceneEditor::on_scene_save_requested() {
	if (m_CurrentScene)
		m_CurrentScene->save(m_CurrentScene->full_path());
}

void SQSceneEditor::on_brush_changed(SAtlas *atlas, int index) {
	if (!atlas)
		return;
	m_SceneDrawer->set_current_texture(atlas->meta.full_path, index);
}

void SQSceneEditor::on_new_scene_requested() {
	QString path = QFileDialog::getSaveFileName(this, "Create scene", get_project_full_path());
	if (path.isEmpty())
		return;
	QFileInfo fi{path};
	SEditorSceneManager::instance().create_new_empty_scene(fi.absoluteFilePath());
}

void SQSceneEditor::on_edit_current_scenes_atlases_requested() {
	if (!m_CurrentScene)
		return;
	QStringList metas{};
	metas.reserve(m_CurrentScene->atlas_meta_paths().size());
	for (auto &&meta_path : m_CurrentScene->atlas_meta_paths()) {
		metas.push_back(meta_path);
	}
	SQAssetFilterProxyModel model{static_cast<SQFileSystemModel *>(m_Model->sourceModel()), this};
	model.set_asset_filter_type(EAssetFilterType::Atlas);
	int result;
	QStringList atlas_full_paths = SQAssetSelectDialog::show(metas, &model, result, this);
	if (result == QDialog::Accepted) {
		SEditorSceneManager::instance().change_atlases(m_CurrentScene->full_path(), std::move(atlas_full_paths));
		m_SceneDrawer->set_scene_data(m_CurrentScene);
	}
}
