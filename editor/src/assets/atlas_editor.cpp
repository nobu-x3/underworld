#include "atlas_editor.h"
#include "asset_filter_proxy.h"
#include "file_system_model.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>
#include <QHeaderView>

SAtlasEditor::SAtlasEditor(SFileSystemModel *model, QWidget *parent) : QWidget(parent) {
	m_TableView = new QTableView();
	SQAssetFilterProxyModel *texture_proxy_model = new SQAssetFilterProxyModel(model, this);
	texture_proxy_model->set_asset_filter_type(EAssetFilterType::Texture);
	SQAssetFilterProxyModel *atlas_proxy_model = new SQAssetFilterProxyModel(model, this);
	atlas_proxy_model->set_asset_filter_type(EAssetFilterType::Atlas);
	QComboBox *atlas_selector = new QComboBox(this);
	auto &&setup_models = [=] {
		m_TableView->setColumnHidden(EFileModelField::PATH, true);
        m_TableView->verticalHeader()->hide();
		m_TableView->setColumnHidden(EFileModelField::THUMBNAIL, true);
        m_TableView->setColumnHidden(EFileModelField::TYPE, true);
        m_TableView->setShowGrid(false);
		m_TableView->setModel(texture_proxy_model);
		atlas_selector->setModel(atlas_proxy_model);
	};
	setup_models();
	connect(model, &SFileSystemModel::loading_finished, [this, setup_models]() { setup_models(); });
	connect(atlas_selector, &QComboBox::currentIndexChanged, this, &SAtlasEditor::on_current_atlas_changed);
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

SAtlasEditor::~SAtlasEditor() {}

void SAtlasEditor::on_current_atlas_changed(int index) {}

void SAtlasEditor::on_new_atlas_requested() {}

void SAtlasEditor::on_current_atlas_saved() {}