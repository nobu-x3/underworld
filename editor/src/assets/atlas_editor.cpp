#include "atlas_editor.h"
#include "../editor_file_system.h"
#include "../widgets/image_viewer.h"
#include "asset_filter_proxy.h"
#include "asset_select_dialog.h"
#include "atlas_editor_manager.h"
#include "file_system_model.h"
#include <QComboBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QTabBar>
#include <QTableView>
#include <QToolBar>
#include <QVBoxLayout>

SQAtlasEditor::SQAtlasEditor(SQFileSystemModel *model, QWidget *parent) : QWidget(parent), m_CurrentAtlas(nullptr) {
	m_ImageViewer = new SQImageViewer(this);
	m_Model = new SQAssetFilterProxyModel(model, this);
	m_Model->set_asset_filter_type(EAssetFilterType::Atlas);
	m_AtlasSelector = new QComboBox(this);
	m_EditCurrentAtlasTextures = new QAction("Edit");
	m_NewAtlasAction = new QAction("New");
	auto &&setup_models = [=] {
		connect(m_AtlasSelector, &QComboBox::currentIndexChanged, this, &SQAtlasEditor::on_current_atlas_changed);
		m_AtlasSelector->setModel(m_Model);
		connect(m_NewAtlasAction, &QAction::triggered, [this](bool) { on_new_atlas_requested(); });
		connect(m_EditCurrentAtlasTextures, &QAction::triggered, [this](bool) { on_add_texture_request(); });
	};
	if (model->is_loaded())
		setup_models();
	else
		connect(model, &SQFileSystemModel::loading_finished, [this, setup_models]() { setup_models(); });
	QWidget *image_viewer_controls = new QWidget;
	image_viewer_controls->setLayout(m_ImageViewer->get_controls_layout());
	QToolBar *tool_bar = new QToolBar(this);
	tool_bar->setMovable(false);
	tool_bar->setFloatable(false);
	tool_bar->addWidget(m_AtlasSelector);
	tool_bar->addAction(m_EditCurrentAtlasTextures);
	tool_bar->addWidget(image_viewer_controls);
	QWidget *spacer = new QWidget();
	spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	tool_bar->addWidget(spacer);
	tool_bar->addAction(m_NewAtlasAction);
	QVBoxLayout *main_layout = new QVBoxLayout();
	main_layout->setContentsMargins(0, 0, 0, 0); // Remove margins
	main_layout->setSpacing(0);					 // Remove spacing
	main_layout->addWidget(tool_bar);
	main_layout->addWidget(m_ImageViewer, 1);
	setLayout(main_layout);
}

SQAtlasEditor::~SQAtlasEditor() {}

void SQAtlasEditor::on_current_atlas_changed(int index) {
	QModelIndex path_index = m_Model->index(index, EFileModelField::PATH);
	if (!path_index.isValid())
		return;
	QString path = path_index.data().toString();
	if (path.isEmpty())
		return;
	m_CurrentAtlas = SEditorAtlasManager::instance().get_atlas(path);
	if (!m_CurrentAtlas)
		return;
	m_ImageViewer->set_pixmap(m_CurrentAtlas->atlas);
}

void SQAtlasEditor::on_new_atlas_requested() {
	QString path = QFileDialog::getSaveFileName(this, "Create atlas", get_project_full_path());
	if (path.isEmpty())
		return;
	QFileInfo fi{path};
	SEditorAtlasManager::instance().create_new_empty_atlas(fi.absoluteFilePath());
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
	QStringList texture_full_paths = SQAssetSelectDialog::show(metas, &model, result, QAbstractItemView::MultiSelection, this);
	if (result == QDialog::Accepted) {
		QString atlas_full_path = get_abs_path_from_base(m_CurrentAtlas->meta.base_path);
		SEditorAtlasManager::instance().change_atlas_textures(atlas_full_path, std::move(texture_full_paths));
		m_ImageViewer->set_pixmap(m_CurrentAtlas->atlas);
	}
}
