#include "editor_file_system.h"
#include <QDir>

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