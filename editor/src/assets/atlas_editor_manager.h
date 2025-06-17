#pragma once

#include <QObject>
#include <QPixmap>
#include <QMap>

class SQFileSystemModel;

struct SAtlasMeta {
    QString full_path = "";
    int texture_count = 0;
    QVector<QString> texture_metas = {};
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

    const SAtlas& create_new_empty_atlas(const QString& atlas_full_path);
    const SAtlas& get_atlas(const QString& atlas_meta_full_path);

  private:
    void init_impl(SQFileSystemModel *model);
	void create_atlas_cache();

  private:
	SQFileSystemModel *m_Model;
    QMap<QString, SAtlas> m_AtlasCache;
};