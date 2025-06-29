#pragma once
#include "scene_data.h"
#include <QObject>

class SQFileSystemModel;

class SEditorSceneManager : public QObject {
	Q_OBJECT
  public:
	SEditorSceneManager();
	~SEditorSceneManager();
	static SEditorSceneManager &instance();
	void init(SQFileSystemModel *model);
	void change_atlases(const QString &scene_full_path, const QStringList &atlas_full_paths);
	SSceneData *create_new_empty_scene(const QString &scene_full_path);
	SSceneData *get_scene(const QString &scene_full_path);
	int add_layer(const QString &scene_full_path, const QString &atlas_full_path);
	bool remove_layer(const QString &scene_full_path, int index);
	bool move_layer(const QString &scene_full_path, int from_index, int to_index);

  private:
	void init_impl(SQFileSystemModel *model);
	void create_scene_cache();

  private:
	SQFileSystemModel *m_Model;
	QMap<QString, SSceneData> m_SceneCache;
};
