#pragma once
#include "level_data.h"
#include <QObject>

class SQFileSystemModel;

class SSceneEditorManager : public QObject {
	Q_OBJECT
  public:
	SSceneEditorManager();
	~SSceneEditorManager();
	static SSceneEditorManager &instance();
	void init(SQFileSystemModel *model);
	void change_atlases(const QString &level_full_path, const QStringList &atlas_full_paths);
	SLevelData *create_new_empty_level(const QString &level_full_path);
	SLevelData *get_level(const QString &level_full_path);

  private:
	void init_impl(SQFileSystemModel *model);
	void create_level_cache();

  private:
	SQFileSystemModel *m_Model;
	QMap<QString, SLevelData> m_LevelCache;
};
