#include "scene_data.h"
#include "../editor_file_system.h"
#include <QDataStream>
#include <QDebug>
#include <QFile>
#include <logger.h>

void SSceneData::add_texture(const SSceneTextureReference &ref) {
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const SSceneTextureReference &existing) { return existing.position.intersects(ref.position); });
	m_Textures.erase(it, m_Textures.end());
	m_Textures.append(ref);
}

void SSceneData::remove_texture(const QPointF &position) {
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const SSceneTextureReference &ref) { return ref.position.contains(position); });
	m_Textures.erase(it, m_Textures.end());
}

void SSceneData::remove_texture(const SSceneTextureReference &ref_to_remove) {
	auto it = std::remove_if(m_Textures.begin(), m_Textures.end(), [&](const SSceneTextureReference &ref) {
		return ref.position == ref_to_remove.position && ref.texture_index == ref_to_remove.texture_index && ref.atlas_meta_path == ref_to_remove.atlas_meta_path;
	});
	m_Textures.erase(it, m_Textures.end());
}

void SSceneData::clear() {
	m_Textures.clear();
	m_AtlasMetaFullPaths.clear();
}

const QVector<SSceneTextureReference> &SSceneData::textures() const { return m_Textures; }

bool SSceneData::save(const QString &file_path) {
	QFile file(file_path);
	if (!file.open(QIODevice::WriteOnly)) {
		qWarning() << "Could not open scene file for writing:" << file_path;
		return false;
	}
	QDataStream out(&file);
	out.setVersion(QDataStream::Qt_6_3);
	out << static_cast<quint32>(0x4C564C45); // "LVLE" magic number
	out << static_cast<quint16>(1);			 // Version
	out << static_cast<quint32>(m_Textures.size());
	for (const auto &ref : m_Textures) {
		out << ref.atlas_meta_path;
		out << ref.texture_index;
		out << ref.position;
	}
	out << static_cast<quint32>(m_AtlasMetaFullPaths.size());
	for (const auto &full_path : m_AtlasMetaFullPaths) {
		QString meta_base_path = get_base_path_from_abs(full_path);
		quint16 len = static_cast<quint16>(meta_base_path.size());
		out << len;
		QByteArray buffer{len, Qt::Uninitialized};
		buffer.setRawData(meta_base_path.toLocal8Bit().data(), len);
        out.writeRawData(buffer.data(), len);
	}
	file.close();
	m_FullPath = file_path;
	return true;
}

std::optional<SSceneData> SSceneData::load_from_path(const QString &file_path) {
	SSceneData data{};
	if (!data.load(file_path))
		return std::nullopt;
	return data;
}

bool SSceneData::load(const QString &file_path) {
	QFile file(file_path);
	if (!file.open(QIODevice::ReadOnly)) {
		SFWARN("Could not open level file: %s", file_path.data());
		return false;
	}
	QDataStream in(&file);
	in.setVersion(QDataStream::Qt_6_3);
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
	for (quint32 i = 0; i < texture_count; ++i) {
		SSceneTextureReference ref;
		in >> ref.atlas_meta_path;
		in >> ref.texture_index;
		in >> ref.position;
		m_Textures.append(ref);
	}
	quint32 atlas_count;
	in >> atlas_count;
	for (quint32 i = 0; i < atlas_count; ++i) {
		quint16 len;
		in >> len;
        qDebug() << len;
		QByteArray buffer{len, Qt::Uninitialized};
		in.readRawData(buffer.data(), len);
		QString meta_base_path{buffer};
        qDebug() << meta_base_path;
		QString meta_full_path = get_abs_path_from_base(meta_base_path);
		m_AtlasMetaFullPaths.push_back(meta_full_path);
	}
	file.close();
	m_FullPath = file_path;
	return true;
}

void SSceneData::add_atlas(const QString &atlas_meta_full_path) {
	if (auto &&it = std::find(m_AtlasMetaFullPaths.begin(), m_AtlasMetaFullPaths.end(), atlas_meta_full_path); it == m_AtlasMetaFullPaths.end()) {
		m_AtlasMetaFullPaths.push_back(atlas_meta_full_path);
	}
}

void SSceneData::remove_atlas(const QString &atlas_meta_full_path) {
	if (auto &&it = std::find(m_AtlasMetaFullPaths.begin(), m_AtlasMetaFullPaths.end(), atlas_meta_full_path); it != m_AtlasMetaFullPaths.end()) {
		m_AtlasMetaFullPaths.erase(it);
	}
}

void SSceneData::clear_atlases() { m_AtlasMetaFullPaths.clear(); }
