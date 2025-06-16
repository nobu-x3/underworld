#include "asset_browser.h"
#include "asset_delegate.h"
#include "file_system_model.h"
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListView>
#include <QPushButton>
#include <QTableView>
#include <QVBoxLayout>

SAssetBrowser::SAssetBrowser(QWidget *parent) : QWidget(parent), m_HasFinishedLoading(false), m_CurrentViewType(ViewType::Loading) {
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
	m_ListView->setItemDelegate(new SAssetDelegate(m_ListView));
	m_ListView->setModelColumn(EFileModelField::NAME);
	m_ListView->setVisible(false);
	m_TableView = new QTableView();
	m_TableView->verticalHeader()->hide();
	m_TableView->hideColumn(EFileModelField::PATH);
	m_TableView->setShowGrid(false);
	m_TableView->setColumnHidden(EFileModelField::PATH, true);
	m_TableView->setColumnHidden(EFileModelField::THUMBNAIL, true);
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
	m_FSModel = new SFileSystemModel(this);
	set_view_type(ViewType::Loading);
	connect(m_FSModel, &SFileSystemModel::loading_finished, this, &SAssetBrowser::OnLoadingFinished);
	static QString project_path = "assets/";
	m_FSModel->init_model(project_path);
}

SAssetBrowser::~SAssetBrowser() {}

void SAssetBrowser::OnLoadingFinished() {
	m_HasFinishedLoading = true;
	m_ViewSwitchButton->setVisible(true);
	m_ListView->setModel(m_FSModel);
	m_TableView->setModel(m_FSModel);
	m_TableView->resizeColumnsToContents();
	m_TableView->horizontalHeader()->setSectionResizeMode(QHeaderView::Interactive);
	m_TableView->setColumnHidden(EFileModelField::PATH, true);
	m_TableView->setColumnHidden(EFileModelField::THUMBNAIL, true);
	set_view_type(ViewType::List);
}

void SAssetBrowser::set_view_type(ViewType type) {
	if (!m_HasFinishedLoading)
		return;
	m_LoadingLabel->setVisible(type == ViewType::Loading);
	m_CurrentViewType = type;
	m_TableView->setVisible(type == ViewType::Table);
	m_ListView->setVisible(type == ViewType::List);
	m_ViewSwitchButton->setText(type == ViewType::Table ? "L" : "T");
}

void OnLoadingFinished();