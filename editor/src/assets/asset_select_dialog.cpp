#include "asset_select_dialog.h"
#include "asset_delegate.h"
#include "asset_filter_proxy.h"
#include "file_system_model.h"
#include <QAbstractItemModel>
#include <QHBoxLayout>
#include <QVBoxLayout>

SQAssetSelectDialog::SQAssetSelectDialog(const QStringList &selected_metas, SQAssetFilterProxyModel *model, QAbstractItemView::SelectionMode selection_mode, QWidget *parent)
	: QDialog(parent), m_ListView(this), m_AcceptButton("Accept"), m_CancelButton("Cancel") {
	m_ListView.setModel(model);
	m_ListView.setViewMode(QListView::ViewMode::IconMode);
	m_ListView.setFlow(QListView::Flow::LeftToRight);
	m_ListView.setMovement(QListView::Static);
	m_ListView.setResizeMode(QListView::Adjust);
	m_ListView.setWrapping(true);
	m_ListView.setGridSize(QSize(128, 128));
	m_ListView.setSpacing(8);
	m_ListView.setUniformItemSizes(true);
	m_ListView.setItemDelegate(new SQAssetDelegate(&m_ListView));
	m_ListView.setModelColumn(EFileModelField::NAME);
	m_ListView.setSelectionMode(selection_mode);
	QItemSelectionRange selection_range{};
	for (int i = 0; i < model->rowCount(); ++i) {
		QModelIndex meta_index = model->index(i, EFileModelField::META_PATH);
		if (!meta_index.isValid())
			continue;
		const QString meta_path = meta_index.data().toString();
		auto &&it = std::find(selected_metas.begin(), selected_metas.end(), meta_path);
		if (it != selected_metas.end()) {
			QModelIndex name_index = model->index(i, EFileModelField::NAME);
			m_ListView.selectionModel()->select(name_index, QItemSelectionModel::SelectionFlag::Select);
		}
	}
	connect(&m_AcceptButton, &QPushButton::pressed, this, &QDialog::accept);
	connect(&m_CancelButton, &QPushButton::pressed, this, &QDialog::reject);
	QHBoxLayout *button_layout = new QHBoxLayout();
	QWidget *spacer = new QWidget();
	spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	button_layout->addWidget(spacer);
	button_layout->addWidget(&m_AcceptButton);
	button_layout->addWidget(&m_CancelButton);
	QVBoxLayout *main_layout = new QVBoxLayout();
	main_layout->addWidget(&m_ListView);
	main_layout->addLayout(button_layout);
	setLayout(main_layout);
}

SQAssetSelectDialog::~SQAssetSelectDialog() {}

QStringList SQAssetSelectDialog::show(const QStringList &selected_metas, SQAssetFilterProxyModel *model, int &result, QAbstractItemView::SelectionMode selection_mode,
									  QWidget *parent) {
	SQAssetSelectDialog dlg{selected_metas, model, selection_mode, parent};
	result = dlg.exec();
	QItemSelection selection = model->mapSelectionToSource(dlg.m_ListView.selectionModel()->selection());
	QModelIndexList selected_indices = selection.indexes();
	QStringList full_paths{};
	for (auto &&index : selected_indices) {
		QAbstractItemModel *src_model = model->sourceModel();
		QModelIndex full_path_index = src_model->index(index.row(), EFileModelField::PATH);
		full_paths.push_back(full_path_index.data().toString());
	}
	full_paths.removeDuplicates();
	return full_paths;
}
