#pragma once
#include "level_data.h"
#include <QObject>

class SQFileSystemModel;

class SEditorSceneManager : public QObject {
	Q_OBJECT
  public:
	SEditorSceneManager();
	~SEditorSceneManager();
	static SEditorSceneManager &instance();
	void init(SQFileSystemModel *model);
	void change_atlases(const QString &level_full_path, const QStringList &atlas_full_paths);
	SSceneData *create_new_empty_scene(const QString &level_full_path);
	SSceneData *get_scene(const QString &level_full_path);

  private:
	void init_impl(SQFileSystemModel *model);
	void create_level_cache();

  private:
	SQFileSystemModel *m_Model;
	QMap<QString, SSceneData> m_LevelCache;
};
