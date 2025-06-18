#pragma once

#include <QJsonObject>
#include <QMap>
#include <QObject>
#include <QPixmap>

class SQFileSystemModel;

struct SAtlasMeta {
	QString full_path = "";
	int textures_count = 0;
	QVector<QString> texture_metas = {};
	static bool read(const QString &path, SAtlasMeta &atlas_meta);
	bool write(const QString &path);
};

struct SAtlas {
	QPixmap atlas = {};
	QVector<QImage> images = {};
	SAtlasMeta meta = {};
};

class SEditorAtlasManager : public QObject {
	Q_OBJECT
  public:
	SEditorAtlasManager();
	~SEditorAtlasManager();
	static SEditorAtlasManager &instance();
	void init(SQFileSystemModel *model);
	SAtlas *get_atlas_from_model_row(int row);
	void add_texture_to_atlas(const QString &atlas_meta_full_path, const QString &texture_full_path);
  void add_textures_to_atlas(const QString &atlas_meta_full_path, const QStringList &textures_full_path);
	const SAtlas &create_new_empty_atlas(const QString &atlas_full_path);
	SAtlas *get_atlas(const QString &atlas_meta_full_path);

  private:
	void init_impl(SQFileSystemModel *model);
	void create_atlas_cache();

  private:
	SQFileSystemModel *m_Model;
	QMap<QString, SAtlas> m_AtlasCache;
};