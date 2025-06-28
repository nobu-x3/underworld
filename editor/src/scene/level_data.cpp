// level_data.cpp
#include "level_data.h"
#include <QDataStream>
#include <QDebug>
#include <QFile>
#include <logger.h>

void SLevelData::add_texture(const SLevelTextureReference &ref) {
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const SLevelTextureReference &existing) { return existing.position.intersects(ref.position); });
	m_Textures.erase(it, m_Textures.end());
	m_Textures.append(ref);
}

void SLevelData::remove_texture(const QPointF &position) {
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const SLevelTextureReference &ref) { return ref.position.contains(position); });
	m_Textures.erase(it, m_Textures.end());
}

void SLevelData::remove_texture(const SLevelTextureReference &ref_to_remove) {
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const SLevelTextureReference &ref) {
		return ref.position == ref_to_remove.position && ref.texture_index == ref_to_remove.texture_index && ref.atlas_meta_path == ref_to_remove.atlas_meta_path;
	});
	m_Textures.erase(it, m_Textures.end());
}

void SLevelData::clear() { m_Textures.clear(); }

const QVector<SLevelTextureReference> &SLevelData::textures() const { return m_Textures; }

bool SLevelData::save(const QString &file_path) {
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

std::optional<SLevelData> load_from_path(const QString &file_path) {
	SLevelData data{};
	if (!data.load(file_path))
		return std::nullopt;
	return data;
}

bool SLevelData::load(const QString &file_path) {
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
		SLevelTextureReference ref;
		in >> ref.atlas_meta_path;
		in >> ref.texture_index;
		in >> ref.position;
		m_Textures.append(ref);
	}
	file.close();
	return true;
}
