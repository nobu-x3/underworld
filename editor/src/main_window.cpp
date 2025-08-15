#include "main_window.h"
#include "asset_browser_dock.h"
#include "assets/atlas_editor_manager.h"
#include "assets/file_system_model.h"
#include "atlas_brush_picker_dock.h"
#include "atlas_editor_dock.h"
#include "editor_file_system.h"
#include "entities/entity_inspector_dock.h"
#include "scene/atlas_brush_picker.h"
#include "scene/scene_editor.h"
#include "scene/scene_editor_manager.h"
#include "scene/scene_layer_editor.h"
#include "scene_editor_dock.h"
#include "scene_layer_editor_dock.h"
#include <QMenu>
#include <QMenuBar>
#include <QResizeEvent>
#include <QSettings>
#include <QTimer>
#include <logger.h>
#include <memory/sfmemory.h>
#include <qnamespace.h>

constexpr auto SETTINGS_MAINWINDOW_GEOMETRY = "mainWindow/geometry";
constexpr auto SETTINGS_MAINWINDOW_STATE = "mainWindow/state";

SQMainWindow::SQMainWindow(QWidget *parent, Qt::WindowFlags flags) : QMainWindow(parent, flags) {
	memory_system_config mem_cfg = {MEGABYTES(256)};
	SFTRACE("Main window");
	if (!sfmem_initialize_system(mem_cfg)) {
		SFFATAL("Failed to initialize memory system.");
		exit(1);
	}
	SQFileSystemModel::instance().init_model(get_project_full_path());
	SEditorAtlasManager::instance().init();
	SEditorSceneManager::instance().init();
	init_docks();
	create_menus();
	read_settings();
}

SQMainWindow::~SQMainWindow() {
	write_settings();
	sfmem_shutdown_system();
}

void SQMainWindow::init_docks() {
	auto *fs_model = &SQFileSystemModel::instance();
	m_AssetBrowser = new SQAssetBrowserDock(fs_model, this);
	addDockWidget(Qt::BottomDockWidgetArea, m_AssetBrowser);
	m_AtlasEditor = new SQAtlasEditorDock(fs_model, this);
	addDockWidget(Qt::RightDockWidgetArea, m_AtlasEditor);
	m_SceneEditor = new SQSceneEditorDock(fs_model, this);
	addDockWidget(Qt::TopDockWidgetArea, m_SceneEditor);
	m_SceneLayerEditor = new SQSceneLayerEditorDock(fs_model, this);
	addDockWidget(Qt::RightDockWidgetArea, m_SceneLayerEditor);
	m_AtlasBrushPicker = new SQAtlasBrushPickerDock(fs_model, this);
	addDockWidget(Qt::RightDockWidgetArea, m_AtlasBrushPicker);
	connect(m_AtlasBrushPicker->editor(), &SQAtlasBrushPicker::brush_changed, m_SceneEditor->editor(), &SQSceneEditor::on_brush_changed);
	connect(m_SceneEditor->editor(), &SQSceneEditor::scene_selected, m_SceneLayerEditor->editor(), &SQSceneLayerEditor::on_new_scene_selected);
	connect(m_SceneLayerEditor->editor(), &SQSceneLayerEditor::logic_layer_selection_changed, m_AtlasBrushPicker, &SQAtlasBrushPickerDock::on_layer_selection_about_to_change);
	connect(m_SceneLayerEditor->editor(), &SQSceneLayerEditor::tilemap_layer_selection_changed, m_AtlasBrushPicker, &SQAtlasBrushPickerDock::on_tilemap_layer_selection_changed);
	connect(m_SceneLayerEditor->editor(), &SQSceneLayerEditor::tilemap_layer_selection_changed, m_SceneEditor->editor(), &SQSceneEditor::on_layer_index_changed);
	m_AtlasBrushPicker->editor()->set_atlas(nullptr);
	m_SceneLayerEditor->editor()->set_scene_data(m_SceneEditor->editor()->current_scene_data());
	m_LogicLayerEditorDock = new SQLogicLayerEditorDock(this);
	connect(m_SceneLayerEditor->editor(), &SQSceneLayerEditor::logic_layer_selection_changed, m_LogicLayerEditorDock, &SQLogicLayerEditorDock::on_logic_layer_changed);
	connect(m_SceneLayerEditor->editor(), &SQSceneLayerEditor::layer_selection_about_to_change, m_LogicLayerEditorDock,
			&SQLogicLayerEditorDock::on_layer_selection_about_to_change);
	addDockWidget(Qt::LeftDockWidgetArea, m_LogicLayerEditorDock);
}

void SQMainWindow::create_menus() {
	QAction *asset_browser_action = m_AssetBrowser->toggleViewAction();
	asset_browser_action->setText(tr("Asset Browser"));
	QAction *atlas_dock_action = m_AtlasEditor->toggleViewAction();
	atlas_dock_action->setText(tr("Atlas Editor"));
	QAction *scene_editor_action = new QAction("Scene Editor", this);
	scene_editor_action->setCheckable(true);
	scene_editor_action->setChecked(m_SceneEditor->toggleViewAction()->isChecked());
	connect(scene_editor_action, &QAction::triggered, this, [this, scene_editor_action](bool is_checked) {
		if (m_SceneEditor->toggleViewAction()->isChecked() != is_checked)
			m_SceneEditor->toggleViewAction()->trigger();
		if (m_SceneLayerEditor->toggleViewAction()->isChecked() != is_checked)
			m_SceneLayerEditor->toggleViewAction()->trigger();
		if (m_AtlasBrushPicker->toggleViewAction()->isChecked() != is_checked)
			m_AtlasBrushPicker->toggleViewAction()->trigger();
		scene_editor_action->setChecked(is_checked);
	});
	QAction *logic_layer_action = m_LogicLayerEditorDock->toggleViewAction();
	logic_layer_action->setText(tr("Logic Layer Editor"));
	QMenu *view_menu = menuBar()->addMenu(tr("&View"));
	view_menu->addAction(asset_browser_action);
	view_menu->addAction(atlas_dock_action);
	view_menu->addAction(scene_editor_action);
	view_menu->addAction(logic_layer_action);
}

void SQMainWindow::write_settings() {
	QSettings settings("Sapfire", "UnderworldEditor");
	settings.setValue(SETTINGS_MAINWINDOW_GEOMETRY, saveGeometry());
	settings.setValue(SETTINGS_MAINWINDOW_STATE, saveState());
}

void SQMainWindow::read_settings() {
	QSettings settings("Sapfire", "UnderworldEditor");
	restoreGeometry(settings.value(SETTINGS_MAINWINDOW_GEOMETRY).toByteArray());
	restoreState(settings.value(SETTINGS_MAINWINDOW_STATE).toByteArray());
}

void SQMainWindow::closeEvent(QCloseEvent *event) {
	write_settings();
	QMainWindow::closeEvent(event);
}
