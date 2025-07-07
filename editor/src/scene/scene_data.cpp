#include "scene_data.h"
#include "../editor_file_system.h"
#include <QDataStream>
#include <QDebug>
#include <QFile>
#include <logger.h>
#include <qglobal.h>

void SSceneData::add_texture(int layer_index, const SSceneTextureReference &ref) {
	if (layer_index < 0 || layer_index >= m_Layers.size()) {
		SFWARN("Check layer index. Given index: %d, size: %d", layer_index, m_Layers.size());
		return;
	}
	auto &&textures = m_Layers[layer_index];
	auto it = std::remove_if(textures.texture_references.begin(), textures.texture_references.end(),
							 [&](const SSceneTextureReference &existing) { return existing.position.intersects(ref.position); });
	textures.texture_references.erase(it, textures.texture_references.end());
	textures.texture_references.append(ref);
}

void SSceneData::remove_texture(int layer_index, const QPointF &position) {
	if (layer_index < 0 || layer_index >= m_Layers.size()) {
		SFWARN("Check layer index. Given index: %d, size: %d", layer_index, m_Layers.size());
		return;
	}
	auto &&textures = m_Layers[layer_index];
	auto it =
		std::remove_if(textures.texture_references.begin(), textures.texture_references.end(), [&](const SSceneTextureReference &ref) { return ref.position.contains(position); });
	textures.texture_references.erase(it, textures.texture_references.end());
}

void SSceneData::remove_texture(int layer_index, const SSceneTextureReference &ref_to_remove) {
	if (layer_index < 0 || layer_index >= m_Layers.size()) {
		SFWARN("Check layer index. Given index: %d, size: %d", layer_index, m_Layers.size());
		return;
	}
	auto &&textures = m_Layers[layer_index];
	auto it = std::remove_if(textures.texture_references.begin(), textures.texture_references.end(), [&](const SSceneTextureReference &ref) {
		return ref.position == ref_to_remove.position && ref.texture_index == ref_to_remove.texture_index && ref.atlas_path == ref_to_remove.atlas_path;
	});
	textures.texture_references.erase(it, textures.texture_references.end());
}

void SSceneData::clear() { m_Layers.clear(); }

const QVector<SSceneTextureReference> &SSceneData::textures(int layer_index) const {
	if (layer_index < 0 || layer_index >= m_Layers.size()) {
		SFFATAL("Check layer index. Given index: %d, size: %d", layer_index, m_Layers.size());
		return m_Layers[0].texture_references;
	}
	return m_Layers[layer_index].texture_references;
}

#pragma pack(push, 1)
struct SceneHeader {
	quint32 magic;
	quint16 version;
	quint32 layers_size;
};
#pragma pack(pop)

bool SSceneData::save(const QString &file_path) {
	QFile file(file_path);
	if (!file.open(QIODevice::WriteOnly)) {
		qWarning() << "Could not open scene file for writing:" << file_path;
		return false;
	}
	QDataStream out(&file);
	out.setVersion(QDataStream::Qt_6_3);
	out.setByteOrder(QDataStream::LittleEndian);
	SceneHeader header;
	header.magic = 0x4C564C45; // "LVLE"
	header.version = 1;
	header.layers_size = static_cast<quint32>(m_Layers.size());
	out.writeRawData(reinterpret_cast<const char *>(&header), sizeof(SceneHeader));
	for (const auto &layer : m_Layers) {
		QString atlas_base_path = get_base_path_from_abs(layer.atlas_full_path);
		quint16 len = static_cast<quint16>(atlas_base_path.size());
		out << len;
		QByteArray buffer{len, Qt::Uninitialized};
		buffer.setRawData(atlas_base_path.toLocal8Bit().data(), len);
		out.writeRawData(buffer.data(), len);
		out << static_cast<quint32>(layer.texture_references.size());
		for (const auto &ref : layer.texture_references) {
			quint16 size = static_cast<quint16>(ref.atlas_path.size());
			out << size;
			out.writeRawData(ref.atlas_path.toLocal8Bit().data(), ref.atlas_path.size());
			out << static_cast<quint32>(ref.texture_index);
			out << ref.position.x() << ref.position.y() << ref.position.width() << ref.position.height();
		}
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
	in.setByteOrder(QDataStream::LittleEndian);
	SceneHeader header;
	in.readRawData(reinterpret_cast<char *>(&header), sizeof(SceneHeader));
	if (header.magic != 0x4C564C45) { // "LVLE"
		SFWARN("Invalid level file format: %s", file_path.data());
		return false;
	}
	if (header.version != 1) {
		SFWARN("Unsupported level version: %d", header.version);
		return false;
	}
	m_Layers.clear();
	m_Layers.reserve(header.layers_size);
	for (quint32 i = 0; i < header.layers_size; ++i) {
		SLayerData layer_data{};
		quint16 len;
		in >> len;
		QByteArray buffer{len, Qt::Uninitialized};
		in.readRawData(buffer.data(), len);
		QString atlas_base_path{buffer};
		layer_data.atlas_full_path = get_abs_path_from_base(atlas_base_path);
		quint32 texture_count;
		in >> texture_count;
		layer_data.texture_references.reserve(texture_count);
		for (quint32 i = 0; i < texture_count; ++i) {
			SSceneTextureReference ref;
			quint16 size;
			in >> size;
			QByteArray atlas_path{size, Qt::Uninitialized};
			in.readRawData(atlas_path.data(), size);
			ref.atlas_path = atlas_path;
			quint32 texture_index;
			in >> texture_index;
			ref.texture_index = texture_index;
			qreal x, y, width, height;
			in >> x >> y >> width >> height;
			ref.position = {x, y, width, height};
			layer_data.texture_references.push_back(ref);
		}
		m_Layers.push_back(std::move(layer_data));
	}
	file.close();
	m_FullPath = file_path;
	return true;
}

void SSceneData::add_layer(const QString &atlas_full_path) { m_Layers.push_back({atlas_full_path}); }

void SSceneData::remove_layer(const QString &atlas_full_path) {
	if (auto &&it = std::find_if(m_Layers.begin(), m_Layers.end(), [atlas_full_path](auto &&a) { return a.atlas_full_path == atlas_full_path; }); it != m_Layers.end()) {
		m_Layers.erase(it);
	}
}

bool SSceneData::remove_layer(int layer_index) {
	int size = m_Layers.size();
	if (layer_index < 0 || layer_index >= size)
		return false;
	m_Layers.removeAt(layer_index);
	return true;
}

bool SSceneData::move_layer(int from_index, int to_index) {
	int size = m_Layers.size();
	if (from_index < 0 || from_index >= size || to_index < 0 || to_index >= size)
		return false;
	m_Layers.move(from_index, to_index);
	return true;
}

void SSceneData::clear_layers() { m_Layers.clear(); }

QStringList SSceneData::atlas_base_paths() const {
	QStringList out_list{};
	out_list.reserve(m_Layers.size());
	for (auto &&layer : m_Layers) {
		out_list.push_back(layer.atlas_full_path);
	}
	return out_list;
}
