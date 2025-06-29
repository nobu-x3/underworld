#pragma once
#include <QMap>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>
#include <optional>

struct SSceneTextureReference {
	QString atlas_meta_path;
	int texture_index; // Index in the atlas
	QRectF position;   // Position and size in the level
};

class SSceneData {
  public:
	void add_texture(const SSceneTextureReference &ref);
	void remove_texture(const QPointF &position);
	void remove_texture(const SSceneTextureReference &ref);
	void add_atlas(const QString &atlas_meta_full_path);
    // This DOES NOT remove the dependant texture references!!!
	void remove_atlas(const QString &atlas_meta_full_path);
	void clear_atlases();

	void clear();

	const QVector<SSceneTextureReference> &textures() const;
	bool save(const QString &file_path);
	bool load(const QString &file_path);
	static std::optional<SSceneData> load_from_path(const QString &file_path);

	inline const QString &full_path() const { return m_FullPath; }
	inline const QVector<QString> &atlas_meta_paths() const { return m_AtlasMetaFullPaths; }


  private:
	QVector<SSceneTextureReference> m_Textures{};
	QVector<QString> m_AtlasMetaFullPaths{};
	QString m_FullPath;
};
