#include "file_system_model.h"
#include <QApplication>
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
			QFileInfo fi = it.fileInfo();
			names.append(fi.fileName());
			paths.append(fi.absoluteFilePath());
			types.append(type);
		}
		SFileSystemModel *m = model;
		QMetaObject::invokeMethod(
			QApplication::instance(),
			[m, names = std::move(names), paths = std::move(paths), types = std::move(types), thumbnails = std::move(thumbnails)]() {
				int row = m->rowCount();
				m->beginInsertRows(QModelIndex(), row, row + names.size() - 1);
				m->m_Names.append(names);
				m->m_Paths.append(paths);
				m->m_AssetTypes.append(types);
				m->endInsertRows();
				m->on_model_loading_finished();
			},
			Qt::QueuedConnection);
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

QVariant SFileSystemModel::headerData(int section, Qt::Orientation orientation, int role) const {
	if (orientation == Qt::Orientation::Horizontal) {
		if (role == Qt::DisplayRole) {
			if (section >= EFileModelField::COUNT || section < 0)
				return QVariant();
			switch (section) {
			case EFileModelField::NAME:
				return QVariant("Name");
			case EFileModelField::PATH:
				return QVariant("Path");
			case EFileModelField::TYPE:
				return QVariant("Type");
			}
		}
	}
	return QAbstractItemModel::headerData(section, orientation, role);
}

QVariant get_type_variant(EAssetType type) {
	switch (type) {
	case EAssetType::Texture:
		return "Texture";
	case EAssetType::Atlas:
		return "Atlas";
	default:
		return "Unknown";
	}
}

QVariant SFileSystemModel::data(const QModelIndex &index, int role) const {
	if (!index.isValid() || index.column() >= EFileModelField::COUNT || index.column() < 0)
		return QVariant();
	int col = index.column();
	int row = index.row();
	if (role == Qt::DisplayRole) {
	switch (col) {
	case EFileModelField::TYPE:
			return get_type_variant(m_AssetTypes[row]);
	case EFileModelField::PATH:
		return m_Paths[row];
	case EFileModelField::NAME:
		return m_Names[row];
	}
	return QVariant();
}

bool SFileSystemModel::insertRows(int row, int count, const QModelIndex &parent) {
	beginInsertRows(QModelIndex(), row, row + count - 1);
	auto &&names_it = m_Names.begin() + row;
	auto &&paths_it = m_Paths.begin() + row;
	auto &&types_it = m_AssetTypes.begin() + row;
	for (int i = 0; i < count; ++i) {
		m_Names.insert(names_it, "");
		m_Paths.insert(paths_it, "");
		m_AssetTypes.insert(types_it, EAssetType::Unknown);
	}
	endInsertRows();
	return true;
}

QModelIndex SFileSystemModel::index(int row, int column, const QModelIndex &parent) const {
	if (parent.isValid() || // No child items
		row < 0 || row >= rowCount() || column < 0 || column >= columnCount()) {
		return QModelIndex(); // Invalid index
	}
	return createIndex(row, column);
}

QModelIndex SFileSystemModel::parent(const QModelIndex &index) const { return QModelIndex(); }

int SFileSystemModel::rowCount(const QModelIndex &parent) const {
	if (parent.isValid()) // Child items have 0 rows
		return 0;
	return m_Names.count();
}

int SFileSystemModel::columnCount(const QModelIndex &parent) const {
	if (parent.isValid()) // Child items have 0 columns
		return 0;
	return EFileModelField::COUNT;
}

bool SFileSystemModel::setData(const QModelIndex &index, const QVariant &value, int role) {
	if (!index.isValid())
		return false;
	int column = index.column();
	int row = index.row();
	if (column >= EFileModelField::COUNT || column < 0 || row > rowCount() || row < 0)
		return false;
	bool changed = false;
	if (column == EFileModelField::NAME) {
		m_Names[row] = value.toString();
		changed = true;
	} else if (column == EFileModelField::PATH) {
		m_Paths[row] = value.toString();
		changed = true;
	} else if (column == EFileModelField::TYPE) {
		m_AssetTypes[row] = value.value<EAssetType>();
		changed = true;
	}
	if (changed)
		emit dataChanged(index, index, {role});
	return changed;
}

void SFileSystemModel::on_model_loading_finished() { emit loading_finished(); }