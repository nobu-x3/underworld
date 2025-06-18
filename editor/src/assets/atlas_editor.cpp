#include "atlas_editor.h"
#include "../editor_file_system.h"
#include "asset_filter_proxy.h"
#include "atlas_editor_manager.h"
#include "file_system_model.h"
#include "texture_select_dialog.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTabBar>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>
#include <qfiledialog.h>

SQAtlasEditor::SQAtlasEditor(SQFileSystemModel *model, QWidget *parent) : QWidget(parent), m_CurrentAtlas(nullptr) {
	m_TableView = new QTableView();
	m_Model = new SQAssetFilterProxyModel(model, this);
	m_Model->set_asset_filter_type(EAssetFilterType::Atlas);
	m_AtlasSelector = new QComboBox(this);
	auto &&setup_models = [=] {
		m_TableView->setColumnHidden(EFileModelField::PATH, true);
		m_TableView->verticalHeader()->hide();
		m_TableView->setColumnHidden(EFileModelField::THUMBNAIL, true);
		m_TableView->setColumnHidden(EFileModelField::TYPE, true);
		m_TableView->setColumnHidden(EFileModelField::META_PATH, true);
		m_TableView->setShowGrid(false);
		// m_TableView->setModel(texture_proxy_model);
		m_AtlasSelector->setModel(m_Model);
	};
	setup_models();
	connect(model, &SQFileSystemModel::loading_finished, [this, setup_models]() { setup_models(); });
	connect(m_AtlasSelector, &QComboBox::currentIndexChanged, this, &SQAtlasEditor::on_current_atlas_changed);
	m_NewAtlasAction = new QAction("New");
	connect(m_NewAtlasAction, &QAction::triggered, [this](bool) { on_new_atlas_requested(); });
	m_AddTextureToCurrentAtlasAction = new QAction("Add texture");
	connect(m_AddTextureToCurrentAtlasAction, &QAction::triggered, [this](bool) { on_add_texture_request(); });
	QToolBar *tool_bar = new QToolBar(this);
	tool_bar->setMovable(false);
	tool_bar->setFloatable(false);
	tool_bar->addWidget(m_AtlasSelector);
	tool_bar->addAction(m_AddTextureToCurrentAtlasAction);
	QWidget *spacer = new QWidget();
	spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	tool_bar->addWidget(spacer);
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
	QModelIndex meta_path_index = m_Model->index(index, EFileModelField::META_PATH);
	QString meta_path = meta_path_index.data().toString();
	m_CurrentAtlas = SEditorAtlasManager::instance().get_atlas(meta_path);
}

void SQAtlasEditor::on_new_atlas_requested() {
	QString path = QFileDialog::getSaveFileName(this, "Create atlas", get_project_full_path());
	if (path.isEmpty())
		return;
	QFileInfo fi{path};
	m_CurrentAtlas = SEditorAtlasManager::instance().create_new_empty_atlas(fi.absoluteFilePath());
}

void SQAtlasEditor::on_add_texture_request() {
	if (!m_CurrentAtlas)
		return;
	QStringList metas{};
	for (auto &&base_path : m_CurrentAtlas->meta.texture_metas) {
		metas.emplace_back(get_abs_path_from_base(base_path));
	}
	SQAssetFilterProxyModel model{static_cast<SQFileSystemModel *>(m_Model->sourceModel()), this};
	model.set_asset_filter_type(EAssetFilterType::Texture);
	int result;
	QStringList texture_full_paths = SQTextureSelectDialog::show(metas, &model, result, this);
	if (result == QDialog::Accepted)
		SEditorAtlasManager::instance().change_atlas_textures(m_CurrentAtlas->meta.full_path, std::move(texture_full_paths));
}
