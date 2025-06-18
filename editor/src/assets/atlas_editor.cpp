#include "atlas_editor.h"
#include "asset_filter_proxy.h"
#include "atlas_editor_manager.h"
#include "file_system_model.h"
#include "../editor_file_system.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>
#include <qfiledialog.h>
#include <QTabBar>

SQAtlasEditor::SQAtlasEditor(SQFileSystemModel *model, QWidget *parent) : QWidget(parent) {
	m_TableView = new QTableView();
	m_Model = new SQAssetFilterProxyModel(model, this);
	m_Model->set_asset_filter_type(EAssetFilterType::Atlas);
	QComboBox *atlas_selector = new QComboBox(this);
	auto &&setup_models = [=] {
		m_TableView->setColumnHidden(EFileModelField::PATH, true);
		m_TableView->verticalHeader()->hide();
		m_TableView->setColumnHidden(EFileModelField::THUMBNAIL, true);
		m_TableView->setColumnHidden(EFileModelField::TYPE, true);
		m_TableView->setColumnHidden(EFileModelField::META_PATH, true);
		m_TableView->setShowGrid(false);
		// m_TableView->setModel(texture_proxy_model);
		atlas_selector->setModel(m_Model);
	};
	setup_models();
	connect(model, &SQFileSystemModel::loading_finished, [this, setup_models]() { setup_models(); });
	connect(atlas_selector, &QComboBox::currentIndexChanged, this, &SQAtlasEditor::on_current_atlas_changed);
	m_NewAtlasAction = new QAction("New");
	connect(m_NewAtlasAction, &QAction::triggered, [this](bool) { on_new_atlas_requested(); });
	m_SaveCurrentAtlas = new QAction("Save");
	connect(m_SaveCurrentAtlas, &QAction::triggered, [this](bool) { on_current_atlas_saved(); });
	QToolBar *tool_bar = new QToolBar(this);
	tool_bar->setMovable(false);
	tool_bar->setFloatable(false);
	tool_bar->addWidget(atlas_selector);
	QWidget *spacer = new QWidget();
	spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	tool_bar->addWidget(spacer);
	tool_bar->addAction(m_SaveCurrentAtlas);
	tool_bar->addAction(m_NewAtlasAction);
	QVBoxLayout *main_layout = new QVBoxLayout();
	main_layout->setContentsMargins(0, 0, 0, 0); // Remove margins
	main_layout->setSpacing(0);					 // Remove spacing
	main_layout->addWidget(tool_bar);
	main_layout->addWidget(m_TableView, 1);
	setLayout(main_layout);
}

SQAtlasEditor::~SQAtlasEditor() {}

void SQAtlasEditor::on_current_atlas_changed(int index) {
	QModelIndex name_index = m_Model->index(index, EFileModelField::NAME);
	QString name = name_index.data().toString();
}

void SQAtlasEditor::on_new_atlas_requested() {
	QString path = QFileDialog::getSaveFileName(this, "Create atlas", get_project_full_path());
	QFileInfo fi{path};
	SEditorAtlasManager::instance().create_new_empty_atlas(fi.absoluteFilePath());
}

void SQAtlasEditor::on_current_atlas_saved() {}