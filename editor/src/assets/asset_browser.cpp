#include "asset_browser.h"
#include "../editor_file_system.h"
#include "asset_delegate.h"
#include "file_system_model.h"
#include <QContextMenuEvent>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListView>
#include <QMenu>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

import core;

SQAssetBrowser::SQAssetBrowser(SQFileSystemModel *model, QWidget *parent) : QWidget(parent), m_FSModel(model), m_HasFinishedLoading(false), m_CurrentViewType(ViewType::Loading) {
	QHBoxLayout *views_layout = new QHBoxLayout();
	m_LoadingLabel = new QLabel("Loading...");
	m_ListView = new QListView();
	m_ListView->setViewMode(QListView::ViewMode::IconMode);
	m_ListView->setFlow(QListView::Flow::LeftToRight);
	m_ListView->setMovement(QListView::Static);
	m_ListView->setResizeMode(QListView::Adjust);
	m_ListView->setWrapping(true);
	m_ListView->setGridSize(QSize(128, 128));
	m_ListView->setSpacing(8);
	m_ListView->setUniformItemSizes(true);
	m_ListView->setItemDelegate(new SQAssetDelegate(m_ListView));
	m_ListView->setModelColumn(EFileModelField::NAME);
	m_ListView->setVisible(false);
	m_TableView = new QTableView();
	m_TableView->verticalHeader()->hide();
	m_TableView->hideColumn(EFileModelField::PATH);
	m_TableView->setShowGrid(false);
	m_TableView->setColumnHidden(EFileModelField::PATH, true);
	m_TableView->setColumnHidden(EFileModelField::THUMBNAIL, true);
	m_TableView->setColumnHidden(EFileModelField::META_PATH, true);
	m_TableView->setVisible(false);
	views_layout->addWidget(m_LoadingLabel);
	views_layout->addWidget(m_ListView);
	views_layout->addWidget(m_TableView);
	QHBoxLayout *button_layout = new QHBoxLayout();
	m_ViewSwitchButton = new QPushButton("L");
	m_ViewSwitchButton->setSizePolicy(QSizePolicy::Policy::Fixed, QSizePolicy::Policy::Preferred);
	m_ViewSwitchButton->setFixedSize(32, 32);
	m_ViewSwitchButton->setVisible(false);
	button_layout->addWidget(m_ViewSwitchButton);
	button_layout->setAlignment(Qt::AlignmentFlag::AlignLeft);
	connect(m_ViewSwitchButton, &QPushButton::pressed, [this]() {
		switch (m_CurrentViewType) {
		case ViewType::List:
			set_view_type(ViewType::Table);
			break;
		case ViewType::Table:
			set_view_type(ViewType::List);
		case ViewType::Loading:
			break;
		}
	});
	button_layout->setSizeConstraint(QLayout::SetMinimumSize);
	QVBoxLayout *view_with_buttons_layout = new QVBoxLayout();
	view_with_buttons_layout->addLayout(views_layout);
	view_with_buttons_layout->addLayout(button_layout);
	QHBoxLayout *main_layout = new QHBoxLayout();
	main_layout->addLayout(view_with_buttons_layout);
	setLayout(main_layout);
	set_view_type(ViewType::Loading);
	if (m_FSModel->is_loaded())
		on_loading_finished();
	else
		connect(m_FSModel, &SQFileSystemModel::loading_finished, this, &SQAssetBrowser::on_loading_finished);
	// Actions
	m_ImportAssetAction = new QAction{"Import new asset"};
	connect(m_ImportAssetAction, &QAction::triggered, [this](bool) { import_new_asset(); });
}

SQAssetBrowser::~SQAssetBrowser() {}

void SQAssetBrowser::on_loading_finished() {
	m_HasFinishedLoading = true;
	m_ViewSwitchButton->setVisible(true);
	m_ListView->setModel(m_FSModel);
	m_TableView->setModel(m_FSModel);
	m_TableView->resizeColumnsToContents();
	m_TableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
	m_TableView->setColumnHidden(EFileModelField::PATH, true);
	m_TableView->setColumnHidden(EFileModelField::THUMBNAIL, true);
	m_TableView->setColumnHidden(EFileModelField::META_PATH, true);
	set_view_type(ViewType::List);
}

void SQAssetBrowser::set_view_type(ViewType type) {
	if (!m_HasFinishedLoading)
		return;
	m_LoadingLabel->setVisible(type == ViewType::Loading);
	m_CurrentViewType = type;
	m_TableView->setVisible(type == ViewType::Table);
	m_ListView->setVisible(type == ViewType::List);
	m_ViewSwitchButton->setText(type == ViewType::Table ? "L" : "T");
}

QModelIndexList SQAssetBrowser::get_selected_assets() const {
	if (!m_HasFinishedLoading)
		return {};
	if (m_CurrentViewType == ViewType::Loading)
		return {};
	QVector<QModelIndex> selected_indices{};
	if (m_CurrentViewType == ViewType::Table) {
		return m_TableView->selectionModel()->selectedIndexes();
	}
	return m_ListView->selectionModel()->selectedIndexes();
}

void SQAssetBrowser::contextMenuEvent(QContextMenuEvent *event) {
	QMenu context_menu{this};
	context_menu.addAction(m_ImportAssetAction);
	context_menu.exec(mapToGlobal(event->pos()));
}

void SQAssetBrowser::import_new_asset() {
	core::Logger::Trace("Import new asset requested");
	QString from_path = QFileDialog::getOpenFileName(this, tr("Import asset"), "", "Textures (*.png *.bmp *.jpg *.dds);;Text files (*.txt);;Atlases (*.atlas);;Shaders (*.spv)");
	QString to_path =
		QFileDialog::getSaveFileName(this, "Copy asset", get_project_full_path(), "Textures (*.png *.bmp *.jpg *.dds);;Text files (*.txt);;Atlases (*.atlas);;Shaders (*.spv)");
	QFile::copy(from_path, to_path);
	m_FSModel->import_asset(to_path);
}
