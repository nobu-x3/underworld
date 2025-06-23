// level_data.cpp
#include "level_data.h"
#include <logger.h>
#include <QDataStream>
#include <QDebug>
#include <QFile>

void LevelData::add_texture(const LevelTextureReference &ref) {
	// Remove any existing texture at this position
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const LevelTextureReference &existing) { return existing.position.intersects(ref.position); });

	m_Textures.erase(it, m_Textures.end());
	// Add new texture
	m_Textures.append(ref);
}

void LevelData::remove_texture(const QPoint &position) {
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const LevelTextureReference &ref) { return ref.position.contains(position); });

	m_Textures.erase(it, m_Textures.end());
}

void LevelData::clear() { m_Textures.clear(); }

const QVector<LevelTextureReference> &LevelData::textures() const { return m_Textures; }

bool LevelData::save(const QString &file_path) {
	QFile file(file_path);
	if (!file.open(QIODevice::WriteOnly)) {
		qWarning() << "Could not open level file for writing:" << file_path;
		return false;
	}
	QDataStream out(&file);
	out.setVersion(QDataStream::Qt_5_15);
	out << static_cast<quint32>(0x4C564C45); // "LVLE" magic number
	out << static_cast<quint16>(1);			 // Version
	out << static_cast<quint32>(m_Textures.size());
	for (const auto &ref : m_Textures) {
		out << ref.atlas_meta_path;
		out << ref.texture_index;
		out << ref.position;
	}
	file.close();
	return true;
}

bool LevelData::load(const QString &file_path) {
	QFile file(file_path);
	if (!file.open(QIODevice::ReadOnly)) {
		SFWARN("Could not open level file: %s", file_path.data());
		return false;
	}
	QDataStream in(&file);
	in.setVersion(QDataStream::Qt_5_15);
	quint32 magic;
	in >> magic;
	if (magic != 0x4C564C45) { // "LVLE"
		SFWARN("Invalid level file format: %s", file_path.data());
		return false;
	}
	quint16 version;
	in >> version;
	if (version != 1) {
		SFWARN("Unsupported level version: %d", version);
		return false;
	}
	m_Textures.clear();
	quint32 texture_count;
	in >> texture_count;
	for (quint32 i = 0; i < texture_count; i++) {
		LevelTextureReference ref;
		in >> ref.atlas_meta_path;
		in >> ref.texture_index;
		in >> ref.position;
		m_Textures.append(ref);
	}
	file.close();
	return true;
}