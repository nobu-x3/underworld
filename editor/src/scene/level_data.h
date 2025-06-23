#pragma once
#include <QMap>
#include <QPoint>
#include <QRect>
#include <QString>
#include <QVector>

struct LevelTextureReference {
	QString atlas_meta_path;
	int texture_index; // Index in the atlas
	QRect position;	   // Position and size in the level
};

class LevelData {
  public:
	void add_texture(const LevelTextureReference &ref);
	void remove_texture(const QPoint &position);
	void clear();

	const QVector<LevelTextureReference> &textures() const;
	bool save(const QString &file_path);
	bool load(const QString &file_path);

  private:
	QVector<LevelTextureReference> m_Textures;
};