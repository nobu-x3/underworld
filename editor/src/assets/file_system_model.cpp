#include "file_system_model.h"
#include <QDirIterator>
#include <QFileInfo>
#include <QRunnable>
#include <QThreadPool>

EAssetType get_assetpath_from_path(const QString &path) {
	if (path.endsWith(".jpg") || path.endsWith(".png") || path.endsWith(".dds"))
		return EAssetType::Texture;
	if (path.endsWith(".atlas"))
		return EAssetType::Atlas;
	return EAssetType::Unknown;
}

class LoadAssetModelTask final : public QRunnable {
  public:
	SFileSystemModel *model;
	QString project_path;

	LoadAssetModelTask(SFileSystemModel *fs_model, QStringView project_path) : QRunnable(), model(fs_model), project_path(project_path.toString()) {}

	void run() override {
		QDir dir = {project_path};
		QString abs_path = dir.absolutePath();
		dir.setFilter(QDir::Files | QDir::NoDotAndDotDot | QDir::NoSymLinks);
		QDirIterator it = {dir, QDirIterator::Subdirectories};
		while (it.hasNext()) {
			QString path = it.next();
			EAssetType type = get_assetpath_from_path(path);
			const QFileInfo &file_info = it.fileInfo();
			int row_count = model->rowCount();
			if (model->insertRow(row_count)) {
				QModelIndex name_index = model->index(row_count, EFileModelField::NAME);
				QModelIndex path_index = model->index(row_count, EFileModelField::PATH);
				QModelIndex type_index = model->index(row_count, EFileModelField::TYPE);
				model->setData(type_index, QVariant::fromValue(type));
				model->setData(name_index, file_info.fileName());
				model->setData(path_index, file_info.absoluteFilePath());
			}
		}
		model->on_model_loading_finished();
	}
};

SFileSystemModel::SFileSystemModel(QObject *parent) : QAbstractItemModel(parent) {
	m_Names.reserve(64);
	m_Paths.reserve(64);
	m_AssetTypes.reserve(64);
}

SFileSystemModel::~SFileSystemModel() {}

void SFileSystemModel::init_model(QStringView project_path) {
	LoadAssetModelTask *load_task = new LoadAssetModelTask(this, project_path);
	QThreadPool::globalInstance()->start(load_task);
}

int SFileSystemModel::columnCount(const QModelIndex &parent) const { return EFileModelField::COUNT; }

QVariant SFileSystemModel::data(const QModelIndex &index, int role) const {
	if (!index.isValid() || index.column() >= EFileModelField::COUNT || index.column() < 0)
		return QVariant();
	int col = index.column();
	int row = index.row();
	switch (col) {
	case EFileModelField::TYPE:
		return QVariant::fromValue(m_AssetTypes[row]);
	case EFileModelField::PATH:
		return m_Paths[row];
	case EFileModelField::NAME:
		return m_Names[row];
	}
	return QVariant();
}

bool SFileSystemModel::insertRows(int row, int count, const QModelIndex &parent) {
	auto &&names_it = m_Names.begin();
	auto &&paths_it = m_Paths.begin();
	auto &&types_it = m_AssetTypes.begin();
	for (int i = 0; i < row; ++i) {
		++names_it;
		++paths_it;
		++types_it;
	}
	for (int i = 0; i < count; ++i) {
		m_Names.insert(names_it, "");
		m_Paths.insert(paths_it, "");
		m_AssetTypes.insert(types_it, EAssetType::Unknown);
	}
	return true;
}

QModelIndex SFileSystemModel::index(int row, int column, const QModelIndex &parent) const {
	if (column >= EFileModelField::COUNT || column < 0 || row > rowCount() || row < 0)
		return createIndex(-1, -1, nullptr);
	return createIndex(row, column);
}

QModelIndex SFileSystemModel::parent(const QModelIndex &index) const { return createIndex(-1, -1); }

int SFileSystemModel::rowCount(const QModelIndex &parent) const { return m_Names.count(); }

bool SFileSystemModel::setData(const QModelIndex &index, const QVariant &value, int role) {
	if (!index.isValid())
		return false;
	int column = index.column();
	int row = index.row();
	if (column >= EFileModelField::COUNT || column < 0 || row > rowCount() || row < 0)
		return false;
	if (column == EFileModelField::NAME) {
		QString value_str = value.toString();
		const char* c_str = value_str.toLatin1();
		m_Names[row] = value.toString();
	} else if (column == EFileModelField::PATH) {
		m_Paths[row] = value.toString();
	} else if (column == EFileModelField::TYPE) {
		m_AssetTypes[row] = value.value<EAssetType>();
	}
	return true;
}

void SFileSystemModel::on_model_loading_finished() { emit loading_finished(); }