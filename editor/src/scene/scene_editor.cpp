#include "scene_editor.h"
#include "../assets/asset_filter_proxy.h"
#include "../assets/atlas_editor_manager.h"
#include "../assets/file_system_model.h"
#include "atlas_brush_picker.h"
#include "level_drawer.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QImage>
#include <QToolBar>
#include <QVBoxLayout>

SQSceneEditor::SQSceneEditor(SQFileSystemModel *model, QWidget *parent)
	: QWidget(parent), m_LevelDrawer(new SQLevelDrawer(this)), m_AtlasBrushPicker(new SQAtlasBrushPicker(model, this)) {
	m_Model = new SQAssetFilterProxyModel(model, this);
	m_Model->set_asset_filter_type(EAssetFilterType::Atlas);
	m_SceneSelector = new QComboBox(this);
	m_EditSceneAtlases = new QAction("Edit Atlases");
	m_NewSceneAction = new QAction("New Scene");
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
	main_layout->addWidget(m_LevelDrawer);
	main_layout->addLayout(brush_editor_layout);
	main_layout->setContentsMargins(0, 0, 0, 0); // Remove margins
	main_layout->setSpacing(0);					 // Remove spacing
	setLayout(main_layout);
	connect(m_AtlasBrushPicker, &SQAtlasBrushPicker::brush_changed, this, &SQSceneEditor::on_brush_changed);
}

SQSceneEditor::~SQSceneEditor() {}

void SQSceneEditor::on_current_scene_changed(int index) { }

void SQSceneEditor::on_brush_changed(SAtlas *atlas, int index) {
	if (!atlas)
		return;
	m_LevelDrawer->set_current_texture(atlas->meta.full_path, index);
}

void SQSceneEditor::on_new_scene_requested() {}
