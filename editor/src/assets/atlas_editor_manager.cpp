#include "atlas_editor_manager.h"
#include "../editor_file_system.h"
#include "file_system_model.h"
#include <QBuffer>
#include <QColor>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

import core;

bool SAtlas::generate_atlas() {
	constexpr int MAX_SIZE = 4096;
	constexpr int PADDING = 1;
	for (auto &img : images) {
		if (img.format() != QImage::Format_ARGB32) {
			img = img.convertToFormat(QImage::Format_ARGB32);
		}
	}
	meta.subtexture_rects.resize(images.size());
	if (images.empty()) { // empty atlas
		atlas = QPixmap(1, 1);
		atlas.fill(Qt::transparent);
		return true;
	}
	QVector<QPair<int, QImage>> indexed_images{};
	indexed_images.reserve(images.size());
	for (int i = 0; i < images.size(); ++i) {
		indexed_images.append(qMakePair(i, images[i]));
	}
	std::sort(indexed_images.begin(), indexed_images.end(), [](const QPair<int, QImage> &a, const QPair<int, QImage> &b) {
		int ha = a.second.height();
		int hb = b.second.height();
		if (ha == hb)
			return a.second.width() > a.second.width();
		return ha > hb;
	});
	QVector<QString> sorted_metas{};
	sorted_metas.reserve(meta.texture_metas.size());
	for (const auto &[ind, img] : indexed_images) {
		sorted_metas.append(meta.texture_metas[ind]);
	}
	meta.texture_metas = std::move(sorted_metas);
	images.clear();
	images.reserve(indexed_images.size());
	for (const auto &[ind, img] : indexed_images) {
		images.append(std::move(img));
	}
	int total_width = 0, total_height = 0, curry = 0, currx = 0, curr_row_height = 0;
	for (int i = 0; i < images.size(); ++i) { // dimensions and positions
		const QImage &img = images[i];
		int w = img.width() + 2 * PADDING;
		int h = img.height() + 2 * PADDING;
		if (currx + w > MAX_SIZE) {
			curry += curr_row_height;
			currx = 0;
			curr_row_height = 0;
			if (curry > MAX_SIZE) {
				core::Logger::Error("Atlas size cannot exceed maximum size (%d).", MAX_SIZE);
				return false;
			}
		}
		curr_row_height = std::max(h, curr_row_height);
		meta.subtexture_rects[i] = {currx + PADDING, curry + PADDING, img.width(), img.height()};
		currx += w;
		total_width = std::max(total_width, currx);
		total_height = std::max(total_height, curry + curr_row_height);
	}
	QImage atlas_image{total_width, total_height, QImage::Format_ARGB32};
	atlas_image.fill(Qt::transparent);
	for (int i = 0; i < images.size(); ++i) { // blit images with padding
		const QImage &img = images[i];
		const QRect &rect = meta.subtexture_rects[i];
		for (int y = 0; y < img.height(); ++y) { // copy img content
			const uchar *src = img.constScanLine(y);
			uchar *dst = atlas_image.scanLine(rect.y() + y) + rect.x() * 4;
			std::memcpy(dst, src, img.bytesPerLine());
		}
		// create padding with boundary checks
		int minX = rect.x();
		int maxX = rect.x() + img.width() - 1;
		int minY = rect.y();
		int maxY = rect.y() + img.height() - 1;
		// top
		if (minY > 0) {
			for (int x = minX; x <= maxX; ++x) {
				if (x >= 0 && x < total_width) {
					QRgb pixel = img.pixel(x - minX, 0);
					atlas_image.setPixel(x, minY - 1, pixel);
				}
			}
		}
		// bottom
		if (maxY < total_height - 1) {
			for (int x = minX; x <= maxX; ++x) {
				if (x >= 0 && x < total_width) {
					QRgb pixel = img.pixel(x - minX, img.height() - 1);
					atlas_image.setPixel(x, maxY + 1, pixel);
				}
			}
		}
		// left
		if (minX > 0) {
			for (int y = minY; y <= maxY; ++y) {
				if (y >= 0 && y < total_height) {
					QRgb pixel = img.pixel(0, y - minY);
					atlas_image.setPixel(minX - 1, y, pixel);
				}
			}
		}
		// right
		if (maxX < total_width - 1) {
			for (int y = minY; y <= maxY; ++y) {
				if (y >= 0 && y < total_height) {
					QRgb pixel = img.pixel(img.width() - 1, y - rect.y());
					atlas_image.setPixel(rect.x() + img.width(), y, pixel);
				}
			}
		}
	}
	atlas = QPixmap::fromImage(atlas_image);
	return true;
}

static SEditorAtlasManager mgr{};

SEditorAtlasManager &SEditorAtlasManager::instance() { return mgr; }

SEditorAtlasManager::SEditorAtlasManager() {}

SEditorAtlasManager::~SEditorAtlasManager() {}

void SEditorAtlasManager::init() {
	if (SQFileSystemModel::instance().is_loaded())
		create_atlas_cache();
	else
		connect(&SQFileSystemModel::instance(), &SQFileSystemModel::loading_finished, this, [=]() { create_atlas_cache(); });
}

#pragma pack(push, 1)
struct AtlasFileHeader {
	quint32 magic;
	quint16 version;
	quint16 texture_count;
	quint32 rect_count;
	quint32 png_size;
};
#pragma pack(pop)

constexpr quint32 ATLAS_MAGIC = 0x41544C53; // "ATLS"
constexpr quint16 ATLAS_VERSION = 1;

// TODO: make this multithreaded
void SEditorAtlasManager::create_atlas_cache() {
	for (int i = 0; i < SQFileSystemModel::instance().rowCount(); ++i) {
		QModelIndex type_index = SQFileSystemModel::instance().index(i, EFileModelField::TYPE);
		if (!type_index.isValid()) {
			core::Logger::Error("SEditorAtlasManager::create_atlas_cache - error getting asset type.");
			continue;
		}
		EAssetType asset_type = type_index.data(SQFileSystemModel::RawDataRole).value<EAssetType>();
		if (asset_type != EAssetType::Atlas)
			continue;
		QModelIndex full_path_index = SQFileSystemModel::instance().index(i, EFileModelField::PATH);
		if (!full_path_index.isValid()) {
			core::Logger::Error("SEditorAtlasManager::create_atlas_cache - error getting atlas path.");
			continue;
		}
		QString full_path = full_path_index.data().toString();
		if (full_path.isEmpty()) {
			core::Logger::Error("SEditorAtlasManager::create_atlas_cache - empty atlas path.");
			continue;
		}
		// Load atlas using new serialization format
		std::optional<SAtlas> loaded_atlas = SAtlas::load(full_path);
		if (!loaded_atlas) {
			core::Logger::Error("SEditorAtlasManager::create_atlas_cache - error loading atlas: %s", full_path.toLocal8Bit().data());
			continue;
		}
		m_AtlasCache.insert(full_path, std::move(*loaded_atlas));
	}
}

// TODO: to refactor this when I abstract textures for editor
void SEditorAtlasManager::change_atlas_textures(const QString &atlas_full_path, const QStringList &textures_full_path) {
	SAtlas &atlas = m_AtlasCache[atlas_full_path];
	const QString atlas_base_path = get_base_path_from_abs(atlas.meta.base_path);
	// Find textures that are no longer dependent on this atlas
	QStringList deps_to_remove{};
	deps_to_remove.reserve(atlas.meta.texture_metas.size());
	QStringList new_texture_metas{};
	new_texture_metas.reserve(textures_full_path.size());
	for (auto &&texture_full_path : textures_full_path) {
		const QString new_texture_meta = QString("%1.meta").arg(texture_full_path);
		new_texture_metas.emplace_back(std::move(new_texture_meta));
	}
	for (auto &&texture_meta_before : atlas.meta.texture_metas) {
		auto &&it = std::find(new_texture_metas.begin(), new_texture_metas.end(), texture_meta_before);
		if (it == new_texture_metas.end()) {
			const QString full_path = get_abs_path_from_base(texture_meta_before);
			deps_to_remove.push_back(std::move(full_path));
		}
	}
	// Update textures that no longer depend on this atlas
	for (auto &&dep : deps_to_remove) {
		QFile tex_meta_file{dep};
		if (!tex_meta_file.exists()) {
			core::Logger::Error("Given texture does not have meta file - given path %s", dep.toLocal8Bit().data());
			return;
		}
		if (!tex_meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
			core::Logger::Error("Could not open meta file at path %s.", dep.toLocal8Bit().data());
			return;
		}
		QByteArray meta_contents = tex_meta_file.readAll();
		tex_meta_file.close();
		QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
		if (meta_json_doc.isNull()) {
			core::Logger::Error("Corrupted meta file, could not convert to JSON at path %s.", dep.toLocal8Bit().data());
			return;
		}
		QJsonObject meta_json = meta_json_doc.object();
		QJsonValue tex_deps_json_val = meta_json["deps"];
		if (!tex_deps_json_val.isArray()) {
			core::Logger::Error("\"deps\" in meta file must be an array! %s.", dep.data());
			return;
		}
		QJsonArray texture_metas_json_array = tex_deps_json_val.toArray();
		auto &&it = std::find(texture_metas_json_array.begin(), texture_metas_json_array.end(), atlas_base_path);
		if (it == texture_metas_json_array.end()) {
			core::Logger::Warning("You most likely manually removed the dependency in texture meta at path %s to atlas at path %s.", dep.toLocal8Bit().data(),
								  atlas_full_path.toLocal8Bit().data());
			continue;
		}
		texture_metas_json_array.erase(it);
		meta_json["deps"] = texture_metas_json_array;
		tex_meta_file.open(QFile::OpenModeFlag::WriteOnly);
		tex_meta_file.write(QJsonDocument(meta_json).toJson());
		tex_meta_file.close();
	}
	atlas.images.clear();
	atlas.meta.texture_metas.clear();
	atlas.meta.subtexture_rects.clear();
	atlas.meta.textures_count = textures_full_path.size();
	QVector<QImage> texture_images{};
	for (auto &&texture_full_path : textures_full_path) {
		const QImage texture_image{texture_full_path};
		if (texture_image.isNull()) {
			core::Logger::Error("Cannot add empty texture to atlas - given path %s", texture_full_path.toLocal8Bit().data());
			return;
		}
		// Add the basename of atlas to dependencies of this texture
		const QString tex_meta_full_path = QString("%1.meta").arg(texture_full_path);
		QFile tex_meta_file{tex_meta_full_path};
		if (!tex_meta_file.exists()) {
			core::Logger::Error("Given texture does not have meta file - given path %s", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		if (!tex_meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
			core::Logger::Error("Could not open meta file at path %s.", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		QByteArray meta_contents = tex_meta_file.readAll();
		tex_meta_file.close();
		QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
		if (meta_json_doc.isNull()) {
			core::Logger::Error("Corrupted meta file, could not convert to JSON at path %s.", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		QJsonObject meta_json = meta_json_doc.object();
		QJsonValue tex_deps_json_val = meta_json["deps"];
		if (!tex_deps_json_val.isArray()) {
			core::Logger::Error("\"deps\" in meta file must be an array! %s.", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		QJsonArray texture_metas_json_array = tex_deps_json_val.toArray();
		auto &&it = std::find(texture_metas_json_array.begin(), texture_metas_json_array.end(), atlas_base_path);
		if (it == texture_metas_json_array.end()) {
			texture_metas_json_array.push_back(atlas_base_path);
			meta_json["deps"] = texture_metas_json_array;
			tex_meta_file.open(QFile::OpenModeFlag::WriteOnly);
			tex_meta_file.write(QJsonDocument(meta_json).toJson());
			tex_meta_file.close();
		} else {
			core::Logger::Warning(
				"You most likely manually edited texture meta at path %s to add dependency to atlas at path %s. We'll proceed with the change but we no longer guarantee "
				"correctness - it's undefined behaviour, please fix it asap.",
				tex_meta_full_path.toLocal8Bit().data(), atlas_full_path.toLocal8Bit().data());
		}
		// Add texture to atlas meta
		const QString tex_meta_base_path = get_base_path_from_abs(tex_meta_full_path);
		atlas.meta.texture_metas.append(std::move(tex_meta_base_path));
		texture_images.push_back(texture_image);
	}
	// Write back
	atlas.images.append(std::move(texture_images));
	atlas.generate_atlas();
	atlas.save(atlas_full_path);
}

SAtlas *SEditorAtlasManager::get_atlas_from_model_row(int row) {
	QModelIndex index = SQFileSystemModel::instance().index(row, EFileModelField::META_PATH);
	QString meta_path = index.data().toString();
	return &m_AtlasCache[meta_path];
}

SAtlas *SEditorAtlasManager::create_new_empty_atlas(const QString &atlas_full_path) {
	SAtlas atlas = {};
	atlas.meta.base_path = get_base_path_from_abs(atlas_full_path);
	atlas.save(atlas_full_path);
	m_AtlasCache.insert(atlas_full_path, std::move(atlas));
	SQFileSystemModel::instance().import_asset(std::move(atlas_full_path));
	return &m_AtlasCache[atlas_full_path];
}

SAtlas *SEditorAtlasManager::get_atlas(const QString &atlas_base_path) {
	QString atlas_full_path = get_abs_path_from_base(atlas_base_path);
	if (!m_AtlasCache.contains(atlas_full_path))
		return nullptr;
	return &m_AtlasCache[atlas_full_path];
}

bool SAtlas::save(const QString &path) const {
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		core::Logger::Error("Failed to open atlas file for writing: %s", path.toLocal8Bit().data());
		return false;
	}
	QDataStream out(&file);
	out.setVersion(QDataStream::Qt_6_3);
	out.setByteOrder(QDataStream::LittleEndian);
	QByteArray png_data;
	QBuffer buffer(&png_data);
	buffer.open(QIODevice::WriteOnly);
	atlas.save(&buffer, "PNG");
	buffer.close();
	AtlasFileHeader header{ATLAS_MAGIC, ATLAS_VERSION, static_cast<quint16>(meta.textures_count), static_cast<quint32>(meta.subtexture_rects.size()),
						   static_cast<quint32>(png_data.size())};
	out.writeRawData(reinterpret_cast<const char *>(&header), sizeof(header));
	for (const QString &path : meta.texture_metas) {
		QByteArray utf8 = path.toUtf8();
		quint32 len = static_cast<quint32>(utf8.size());
		out << len;
		out.writeRawData(utf8.constData(), len);
	}
	for (const QRect &rect : meta.subtexture_rects) {
		out << static_cast<qint32>(rect.x()) << static_cast<qint32>(rect.y()) << static_cast<qint32>(rect.width()) << static_cast<qint32>(rect.height());
	}
	out.writeRawData(png_data.constData(), png_data.size());
	file.close();
	return true;
}

std::optional<SAtlas> SAtlas::load(const QString &path) {
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly)) {
		core::Logger::Error("Failed to open atlas file: %s", path.toLocal8Bit().data());
		return std::nullopt;
	}
	QDataStream in(&file);
	in.setVersion(QDataStream::Qt_6_3);
	in.setByteOrder(QDataStream::LittleEndian);
	AtlasFileHeader header;
	int len = sizeof(header);
	int bytes_read = in.readRawData(reinterpret_cast<char *>(&header), sizeof(header));
	if (bytes_read != len) {
		core::Logger::Error("Invalid atlas header size: %s", path.toLocal8Bit().data());
		file.close();
		return std::nullopt;
	}
	if (header.magic != ATLAS_MAGIC) {
		core::Logger::Error("Invalid atlas magic number: %s", path.toLocal8Bit().data());
		file.close();
		return std::nullopt;
	}
	if (header.version != ATLAS_VERSION) {
		core::Logger::Error("Unsupported atlas version: %d in %s", header.version, path.toLocal8Bit().data());
		file.close();
		return std::nullopt;
	}
	SAtlas atlas{};
	atlas.meta.textures_count = header.texture_count;
	atlas.meta.base_path = get_base_path_from_abs(path);
	for (quint16 i = 0; i < header.texture_count; i++) {
		quint32 len;
		in >> len;
		QByteArray buffer(len, Qt::Uninitialized);
		if (in.readRawData(buffer.data(), len) != len) {
			core::Logger::Error("Failed to read texture path: %s", path.toLocal8Bit().data());
			file.close();
			return std::nullopt;
		}
		const QString texture_meta_path = QString::fromUtf8(buffer);
		QString texture_full_path = get_abs_path_from_base(texture_meta_path);
		texture_full_path.remove(".meta");
		QImage img{texture_full_path};
		if (img.isNull()) {
			core::Logger::Error("Image at path ", texture_full_path.toLocal8Bit().data(), " is null.");
			continue;
		}
		atlas.meta.texture_metas.append(std::move(texture_meta_path));
		atlas.images.append(std::move(img));
	}
	atlas.meta.subtexture_rects.reserve(header.texture_count);
	for (quint32 i = 0; i < header.rect_count; i++) {
		qint32 x, y, w, h;
		in >> x >> y >> w >> h;
		atlas.meta.subtexture_rects.append(QRect(x, y, w, h));
	}
	QByteArray png_data(header.png_size, Qt::Uninitialized);
	int read_png_bytes = in.readRawData(png_data.data(), header.png_size);
	if (read_png_bytes != static_cast<int>(header.png_size)) {
		core::Logger::Error("Failed to read PNG data: %s", path.toLocal8Bit().data());
		file.close();
		return std::nullopt;
	}
	if (header.png_size > 0) {
		atlas.atlas.loadFromData(png_data, "PNG");
		if (atlas.atlas.isNull()) {
			core::Logger::Error("Failed to load atlas image: %s", path.toLocal8Bit().data());
			file.close();
			return std::nullopt;
		}
	}
	file.close();
	return atlas;
}
