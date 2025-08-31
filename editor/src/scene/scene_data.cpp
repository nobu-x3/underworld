#include "scene_data.h"
#include "../editor_file_system.h"
#include "../entities/entity.h"
#include <QDataStream>
#include <QDebug>
#include <QFile>

import core;

void STilemapLayer::serialize(QDataStream &stream) const {
	stream << layer_type();
	QString atlas_base_path = get_base_path_from_abs(atlas_full_path);
	quint16 len = static_cast<quint16>(atlas_base_path.size());
	stream << len;
	QByteArray buffer{len, Qt::Uninitialized};
	buffer.setRawData(atlas_base_path.toLocal8Bit().data(), len);
	stream.writeRawData(buffer.data(), len);
	stream << static_cast<quint32>(texture_references.size());
	for (const auto &ref : texture_references) {
		quint16 size = static_cast<quint16>(ref.atlas_path.size());
		stream << size;
		stream.writeRawData(ref.atlas_path.toLocal8Bit().data(), ref.atlas_path.size());
		stream << static_cast<quint32>(ref.texture_index);
		stream << ref.position.x() << ref.position.y() << ref.position.width() << ref.position.height();
	}
}

void STilemapLayer::deserialize(QDataStream &stream) {
	quint16 len;
	stream >> len;
	QByteArray buffer{len, Qt::Uninitialized};
	stream.readRawData(buffer.data(), len);
	QString atlas_base_path{buffer};
	atlas_full_path = get_abs_path_from_base(atlas_base_path);
	quint32 texture_count;
	stream >> texture_count;
	texture_references.reserve(texture_count);
	for (quint32 i = 0; i < texture_count; ++i) {
		SSceneTextureReference ref;
		quint16 size;
		stream >> size;
		QByteArray atlas_path{size, Qt::Uninitialized};
		stream.readRawData(atlas_path.data(), size);
		ref.atlas_path = atlas_path;
		quint32 texture_index;
		stream >> texture_index;
		ref.texture_index = texture_index;
		qreal x, y, width, height;
		stream >> x >> y >> width >> height;
		ref.position = {x, y, width, height};
		texture_references.push_back(ref);
	}
}

void SLogicLayer::serialize(QDataStream &out) const {
	out << layer_type();
	quint64 entity_count = entities.size();
	for (auto &&entity : entities) {
		entity_count += entity.children_count_recursive();
	}
	out << entity_count;
	out << static_cast<quint64>(entities.size());
	for (const SEntity &entity : entities) {
		entity.serialize(out);
	}
}

void SLogicLayer::deserialize(QDataStream &in) {
	quint64 total_entity_count;
	in >> total_entity_count;
	quint64 top_entity_count;
	in >> top_entity_count;
	entities.reserve(top_entity_count);
	QUuid id{0};
	for (quint64 i = 0; i < top_entity_count; ++i) {
		SEntity entity{id};
		entity.deserialize(in);
		entities.push_back(std::move(entity));
	}
}

SSceneData::SSceneData(SSceneData &&other) noexcept : m_Layers(std::move(other.m_Layers)), m_FullPath(std::move(other.m_FullPath)) {}

SSceneData &SSceneData::operator=(SSceneData &&other) {
	m_Layers = std::move(other.m_Layers);
	m_FullPath = std::move(other.m_FullPath);
	return *this;
}

SSceneData::SSceneData(const SSceneData &other) : m_Layers(other.m_Layers), m_FullPath(other.m_FullPath) {}

SSceneData &SSceneData::operator=(const SSceneData &other) {
	m_Layers = other.m_Layers;
	m_FullPath = other.m_FullPath;
	return *this;
}

void SSceneData::add_texture(int layer_index, const SSceneTextureReference &ref) {
	if (layer_index < 0 || layer_index >= m_Layers.size()) {
		core::Logger::Warning("Check layer index. Given index: %d, size: %d", layer_index, m_Layers.size());
		return;
	}
	if (m_Layers[layer_index]->layer_type() != ELayerType::Tilemap)
		return;
	auto &&textures = dynamic_cast<STilemapLayer *>(m_Layers[layer_index].get());
	auto it = std::remove_if(textures->texture_references.begin(), textures->texture_references.end(),
							 [&](const SSceneTextureReference &existing) { return existing.position.intersects(ref.position); });
	textures->texture_references.erase(it, textures->texture_references.end());
	textures->texture_references.append(ref);
}

void SSceneData::remove_texture(int layer_index, const QPointF &position) {
	if (layer_index < 0 || layer_index >= m_Layers.size()) {
		core::Logger::Warning("Check layer index. Given index: %d, size: %d", layer_index, m_Layers.size());
		return;
	}
	if (m_Layers[layer_index]->layer_type() != ELayerType::Tilemap)
		return;
	auto &&textures = dynamic_cast<STilemapLayer *>(m_Layers[layer_index].get());
	auto it = std::remove_if(textures->texture_references.begin(), textures->texture_references.end(),
							 [&](const SSceneTextureReference &ref) { return ref.position.contains(position); });
	textures->texture_references.erase(it, textures->texture_references.end());
}

void SSceneData::remove_texture(int layer_index, const SSceneTextureReference &ref_to_remove) {
	if (layer_index < 0 || layer_index >= m_Layers.size()) {
		core::Logger::Warning("Check layer index. Given index: %d, size: %d", layer_index, m_Layers.size());
		return;
	}
	if (m_Layers[layer_index]->layer_type() != ELayerType::Tilemap)
		return;
	auto &&textures = dynamic_cast<STilemapLayer *>(m_Layers[layer_index].get());
	auto it = std::remove_if(textures->texture_references.begin(), textures->texture_references.end(), [&](const SSceneTextureReference &ref) {
		return ref.position == ref_to_remove.position && ref.texture_index == ref_to_remove.texture_index && ref.atlas_path == ref_to_remove.atlas_path;
	});
	textures->texture_references.erase(it, textures->texture_references.end());
}

void SSceneData::clear() { m_Layers.clear(); }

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
		layer->serialize(out);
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
		core::Logger::Warning("Could not open level file: %s", file_path.data());
		return false;
	}
	QDataStream in(&file);
	in.setVersion(QDataStream::Qt_6_3);
	in.setByteOrder(QDataStream::LittleEndian);
	SceneHeader header;
	in.readRawData(reinterpret_cast<char *>(&header), sizeof(SceneHeader));
	if (header.magic != 0x4C564C45) { // "LVLE"
		core::Logger::Warning("Invalid level file format: %s", file_path.data());
		return false;
	}
	if (header.version != 1) {
		core::Logger::Warning("Unsupported level version: %d", header.version);
		return false;
	}
	m_Layers.clear();
	m_Layers.reserve(header.layers_size);
	for (quint32 i = 0; i < header.layers_size; ++i) {
		ELayerType layer_type;
		in >> layer_type;
		switch (layer_type) {
		case ELayerType::Logic: {
			std::shared_ptr<SLogicLayer> logic = std::make_shared<SLogicLayer>();
			logic->deserialize(in);
			m_Layers.push_back(std::move(logic));
		} break;
		case ELayerType::Tilemap: {
			std::shared_ptr<STilemapLayer> tilemap = std::make_shared<STilemapLayer>();
			tilemap->deserialize(in);
			m_Layers.push_back(std::move(tilemap));
		} break;
		}
	}
	file.close();
	m_FullPath = file_path;
	return true;
}

void SSceneData::add_tilemap_layer(const QString &atlas_full_path) {
	std::shared_ptr<STilemapLayer> layer = std::make_shared<STilemapLayer>();
	layer->atlas_full_path = atlas_full_path;
	m_Layers.push_back(std::move(layer));
}

void SSceneData::add_empty_logic_layer() { m_Layers.emplace_back(std::make_unique<SLogicLayer>()); }

void SSceneData::remove_tilemap_layer(const QString &atlas_full_path) {
	if (auto &&it = std::find_if(m_Layers.begin(), m_Layers.end(),
								 [atlas_full_path](auto &&a) {
									 auto &&tilemap = dynamic_cast<STilemapLayer *>(a.get());
									 if (!tilemap)
										 return false;
									 return tilemap->atlas_full_path == atlas_full_path;
								 });
		it != m_Layers.end()) {
		m_Layers.erase(it);
	}
}

bool SSceneData::remove_layer(int layer_index) {
	int size = m_Layers.size();
	if (layer_index < 0 || layer_index >= size)
		return false;
	m_Layers.erase(m_Layers.begin() + layer_index);
	return true;
}

bool SSceneData::move_layer(int from_index, int to_index) {
	int size = m_Layers.size();
	if (from_index < 0 || from_index >= size || to_index < 0 || to_index >= size)
		return false;
	std::swap(m_Layers[from_index], m_Layers[to_index]);
	return true;
}

void SSceneData::clear_layers() { m_Layers.clear(); }

QStringList SSceneData::atlas_base_paths() const {
	QStringList out_list{};
	out_list.reserve(m_Layers.size());
	for (auto &&layer : m_Layers) {
		if (layer->layer_type() == ELayerType::Tilemap) {
			auto &&tilemap = dynamic_cast<STilemapLayer *>(layer.get());
			out_list.push_back(tilemap->atlas_full_path);
		}
	}
	return out_list;
}
