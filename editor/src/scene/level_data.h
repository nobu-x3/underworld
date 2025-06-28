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
	void clear();

	const QVector<SSceneTextureReference> &textures() const;
	bool save(const QString &file_path);
	bool load(const QString &file_path);
	inline const QString &get_full_path() const { return m_FullPath; }
	static std::optional<SSceneData> load_from_path(const QString &file_path);

  private:
	QVector<SSceneTextureReference> m_Textures{};
	QString m_FullPath;
};
