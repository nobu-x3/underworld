#include "editor_file_system.h"
#include <QDir>
#include <QDirIterator>

#define PROJECT_PATH "assets/"

QString get_project_full_path() {
	static QDir dir{PROJECT_PATH};
	return dir.absolutePath();
}

QString get_base_path_from_abs(const QString &absolute_path) {
	static QDir dir{PROJECT_PATH};
	if (dir.isRelativePath(absolute_path))
		return absolute_path;
	return dir.relativeFilePath(absolute_path);
}

QString get_abs_path_from_base(const QString &base_path) {
	static QDir dir{PROJECT_PATH};
	if (dir.isAbsolutePath(base_path))
		return base_path;
	return dir.absoluteFilePath(base_path);
}

QString get_base_path_from_name(const QString &asset_name) {
	static QDir base_dir{PROJECT_PATH};
	QDirIterator it{PROJECT_PATH, QStringList() << asset_name, QDir::Files, QDirIterator::Subdirectories};
	while (it.hasNext()) {
		QString abs_path = it.next();
		QString rel_path = base_dir.relativeFilePath(abs_path);
		rel_path = rel_path.remove("assets/");
		return rel_path;
	}
	return QString{};
}

QString get_asset_name(const QString &asset_path) {
	static QDir base_dir{PROJECT_PATH};
	QFileInfo fi{asset_path};
	return fi.fileName();
}
