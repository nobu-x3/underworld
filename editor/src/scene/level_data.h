#pragma once
#include <QMap>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>
#include <optional>

struct SLevelTextureReference {
	QString atlas_meta_path;
	int texture_index; // Index in the atlas
	QRectF position;   // Position and size in the level
};

class SLevelData {
  public:
	void add_texture(const SLevelTextureReference &ref);
	void remove_texture(const QPointF &position);
    void remove_texture(const SLevelTextureReference& ref);
	void clear();

	const QVector<SLevelTextureReference> &textures() const;
	bool save(const QString &file_path);
    bool load(const QString& file_path);
	static std::optional<SLevelData> load_from_path(const QString &file_path);

  private:
	QVector<SLevelTextureReference> m_Textures{};
};
