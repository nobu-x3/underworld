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

struct SLayerData {
	QString atlas_meta_full_path;
	QVector<SSceneTextureReference> texture_references;
};

class SSceneData {
  public:
	void add_texture(int layer_index, const SSceneTextureReference &ref);
	void remove_texture(int layer_index, const QPointF &position);
	void remove_texture(int layer_index, const SSceneTextureReference &ref);
	void add_layer(const QString &atlas_meta_full_path);
	// This DOES NOT remove the dependant texture references!!!
	void remove_layer(const QString &atlas_meta_full_path);
	bool remove_layer(int layer_index);
	bool move_layer(int from_index, int to_index);
	void clear_layers();
	void clear();
	const QVector<SSceneTextureReference> &textures(int layer_index) const;
	inline const QVector<SLayerData> &layers() const { return m_Layers; }
	bool save(const QString &file_path);
	bool load(const QString &file_path);
	static std::optional<SSceneData> load_from_path(const QString &file_path);

	inline const QString &full_path() const { return m_FullPath; }
	QStringList atlas_meta_paths() const;

  private:
	QVector<SLayerData> m_Layers{};
	QString m_FullPath;
};
