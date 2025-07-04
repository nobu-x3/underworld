#include "atlas_editor_manager.h"
#include "../editor_file_system.h"
#include "file_system_model.h"
#include "memory/sfmemory.h"
#include <QBuffer>
#include <QColor>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <logger.h>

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
				SFERROR("Atlas size cannot exceed maximum size (%d).", MAX_SIZE);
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
			sfmemcpy(dst, src, img.bytesPerLine());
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

void SEditorAtlasManager::init(SQFileSystemModel *model) {
	if (model->is_loaded())
		init_impl(model);
	else
		connect(model, &SQFileSystemModel::loading_finished, this, [=]() { init_impl(model); });
}

void SEditorAtlasManager::init_impl(SQFileSystemModel *model) {
	m_Model = model;
	create_atlas_cache();
}

struct AtlasFileHeader {
	quint32 magic;
	quint16 version;
	quint32 texture_count;
	quint32 rect_count;
	quint32 png_size;
};

constexpr quint32 ATLAS_MAGIC = 0x41544C53; // "ATLS"
constexpr quint16 ATLAS_VERSION = 1;

// TODO: make this multithreaded
void SEditorAtlasManager::create_atlas_cache() {
	QVector<QImage> atlas_images{};
	QVector<SAtlasMeta> atlas_metas{};
	QVector<QString> meta_paths{};
	QMap<QString, QVector<QImage>> atlas_image_map{};
	for (int i = 0; i < m_Model->rowCount(); ++i) {
		QModelIndex type_index = m_Model->index(i, EFileModelField::TYPE);
		if (!type_index.isValid()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - there was an error with the model while getting asset type.");
			continue;
		}
		EAssetType asset_type = type_index.data(SQFileSystemModel::RawDataRole).value<EAssetType>();
		if (asset_type != EAssetType::Atlas)
			continue;
		QModelIndex full_path_index = m_Model->index(i, EFileModelField::PATH);
		if (!full_path_index.isValid()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - there was an error with the model while getting atlas' full path.");
			continue;
		}
		QString full_path = full_path_index.data().toString();
		if (full_path.isEmpty()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model - empty atlas path.");
			continue;
		}
		QFile atlas_file{full_path};
		if (!atlas_file.exists()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model - no atlas at path %s.", full_path.toLocal8Bit().data());
			continue;
		}
		QImage img{full_path};
		if (img.isNull()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model - cannot parse image at path %s.", full_path.toLocal8Bit().data());
			continue;
		}
		QModelIndex meta_full_path_index = m_Model->index(i, EFileModelField::META_PATH);
		if (!meta_full_path_index.isValid()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - there was an error with the model while getting atlas meta's full path at path %s.", full_path.data());
			continue;
		}
		QString meta_full_path = meta_full_path_index.data().toString();
		SAtlasMeta atlas_meta{};
		if (!SAtlasMeta::read(meta_full_path, atlas_meta)) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - error while parsing atlas meta at path %s.", full_path.toLocal8Bit().data());
			continue;
		}
		QVector<QImage> textures{};
		textures.reserve(atlas_meta.textures_count);
		for (auto &&path : atlas_meta.texture_metas) {
			QString full_path = get_abs_path_from_base(path);
			full_path.replace(".meta", "");
			QImage img{full_path};
			if (img.isNull()) {
				SFERROR("SEditorAtlasManager::create_atlas_cache - error while getting image at path %s.", full_path.toLocal8Bit().data());
				break;
			}
			textures.emplace_back(std::move(img));
		}
		atlas_images.emplace_back(std::move(img));
		atlas_image_map.insert(meta_full_path, std::move(textures));
		meta_paths.emplace_back(meta_full_path);
		atlas_metas.push_back(std::move(atlas_meta));
	}
	if (atlas_metas.size() != atlas_images.size()) {
		SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model file, number of atlas metas and atlas images is not equal");
		return;
	}
	for (int i = 0; i < atlas_images.size(); ++i) {
		const QImage &image = atlas_images[i];
		const SAtlasMeta &atlas_meta = atlas_metas[i];
		const QVector<QImage> &textures = atlas_image_map[meta_paths[i]];
		SAtlas atlas{QPixmap::fromImage(image), textures, std::move(atlas_meta)};
		m_AtlasCache.insert(atlas_meta.full_path, std::move(atlas));
	}
}

// TODO: to refactor this when I abstract textures for editor
void SEditorAtlasManager::change_atlas_textures(const QString &atlas_meta_full_path, const QStringList &textures_full_path) {
	SAtlas &atlas = m_AtlasCache[atlas_meta_full_path];
	const QString atlas_meta_base_path = get_base_path_from_abs(atlas.meta.full_path);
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
			SFERROR("Given texture does not have meta file - given path %s", dep.toLocal8Bit().data());
			return;
		}
		if (!tex_meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
			SFERROR("Could not open meta file at path %s.", dep.toLocal8Bit().data());
			return;
		}
		QByteArray meta_contents = tex_meta_file.readAll();
		tex_meta_file.close();
		QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
		if (meta_json_doc.isNull()) {
			SFERROR("Corrupted meta file, could not convert to JSON at path %s.", dep.toLocal8Bit().data());
			return;
		}
		QJsonObject meta_json = meta_json_doc.object();
		QJsonValue tex_deps_json_val = meta_json["deps"];
		if (!tex_deps_json_val.isArray()) {
			SFERROR("\"deps\" in meta file must be an array! %s.", dep.data());
			return;
		}
		QJsonArray texture_metas_json_array = tex_deps_json_val.toArray();
		auto &&it = std::find(texture_metas_json_array.begin(), texture_metas_json_array.end(), atlas_meta_base_path);
		if (it == texture_metas_json_array.end()) {
			SFWARN("You most likely manually removed the dependency in texture meta at path %s to atlas at path %s.", dep.toLocal8Bit().data(),
				   atlas_meta_full_path.toLocal8Bit().data());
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
	atlas.meta.textures_count = 0;
	atlas.meta.subtexture_rects.clear();
	QVector<QImage> texture_images{};
	for (auto &&texture_full_path : textures_full_path) {
		const QImage texture_image{texture_full_path};
		if (texture_image.isNull()) {
			SFERROR("Cannot add empty texture to atlas - given path %s", texture_full_path.toLocal8Bit().data());
			return;
		}
		// Add the basename of atlas to dependencies of this texture
		const QString tex_meta_full_path = QString("%1.meta").arg(texture_full_path);
		QFile tex_meta_file{tex_meta_full_path};
		if (!tex_meta_file.exists()) {
			SFERROR("Given texture does not have meta file - given path %s", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		if (!tex_meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
			SFERROR("Could not open meta file at path %s.", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		QByteArray meta_contents = tex_meta_file.readAll();
		tex_meta_file.close();
		QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
		if (meta_json_doc.isNull()) {
			SFERROR("Corrupted meta file, could not convert to JSON at path %s.", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		QJsonObject meta_json = meta_json_doc.object();
		QJsonValue tex_deps_json_val = meta_json["deps"];
		if (!tex_deps_json_val.isArray()) {
			SFERROR("\"deps\" in meta file must be an array! %s.", tex_meta_full_path.toLocal8Bit().data());
			return;
		}
		QJsonArray texture_metas_json_array = tex_deps_json_val.toArray();
		auto &&it = std::find(texture_metas_json_array.begin(), texture_metas_json_array.end(), atlas_meta_base_path);
		if (it == texture_metas_json_array.end()) {
			texture_metas_json_array.push_back(atlas_meta_base_path);
			meta_json["deps"] = texture_metas_json_array;
			tex_meta_file.open(QFile::OpenModeFlag::WriteOnly);
			tex_meta_file.write(QJsonDocument(meta_json).toJson());
			tex_meta_file.close();
		} else {
			SFWARN("You most likely manually edited texture meta at path %s to add dependency to atlas at path %s. We'll proceed with the change but we no longer guarantee "
				   "correctness - it's undefined behaviour, please fix it asap.",
				   tex_meta_full_path.toLocal8Bit().data(), atlas_meta_full_path.toLocal8Bit().data());
		}
		// Add texture to atlas meta
		const QString tex_meta_base_path = get_base_path_from_abs(tex_meta_full_path);
		atlas.meta.texture_metas.append(std::move(tex_meta_base_path));
		++atlas.meta.textures_count;
		texture_images.push_back(texture_image);
	}
	// Write back
	atlas.images.append(std::move(texture_images));
	atlas.generate_atlas();
	atlas.meta.write(atlas.meta.full_path);
	const QString atlas_texture_path = QString(atlas_meta_full_path).remove(".meta");
	const QImage atlas_texture_image = atlas.atlas.toImage();
	atlas_texture_image.save(atlas_texture_path, "PNG");
}

SAtlas *SEditorAtlasManager::get_atlas_from_model_row(int row) {
	QModelIndex index = m_Model->index(row, EFileModelField::META_PATH);
	QString meta_path = index.data().toString();
	return &m_AtlasCache[meta_path];
}

SAtlas *SEditorAtlasManager::create_new_empty_atlas(const QString &atlas_full_path) {
	QImage atlas_img{QSize(1, 1), QImage::Format::Format_RGBA64};
	QByteArray ba;
	QBuffer buffer(&ba);
	buffer.open(QIODevice::WriteOnly);
	atlas_img.save(&buffer, "PNG");
	QFile atlas_file{atlas_full_path};
	atlas_file.open(QFile::OpenModeFlag::WriteOnly);
	atlas_file.write(buffer.data());
	atlas_file.close();
	const QString atlas_meta_path = QString("%1.meta").arg(atlas_full_path);
	QJsonParseError parse_error;
	QJsonDocument json_doc = QJsonDocument::fromJson("{\"textures_count\": 0, \"metas\": [], \"rects\": []}", &parse_error);
	if (parse_error.error)
		SFERROR("Parsing error: %s", parse_error.errorString().data());
	QFile meta_file{atlas_meta_path};
	meta_file.open(QFile::OpenModeFlag::WriteOnly);
	meta_file.write(json_doc.toJson());
	meta_file.close();
	SAtlas atlas = {QPixmap(), {}, {atlas_meta_path, 0, {}}};
	m_AtlasCache.insert(atlas_meta_path, std::move(atlas));
	m_Model->import_asset(std::move(atlas_full_path));
	return &m_AtlasCache[atlas_meta_path];
}

SAtlas *SEditorAtlasManager::get_atlas(const QString &atlas_meta_full_path) {
	if (!m_AtlasCache.contains(atlas_meta_full_path))
		return nullptr;
	return &m_AtlasCache[atlas_meta_full_path];
}

bool SAtlas::save(const QString &path) const {
	QFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		SFERROR("Failed to open atlas file for writing: %s", path.toLocal8Bit().data());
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
	AtlasFileHeader header{ATLAS_MAGIC, ATLAS_VERSION, static_cast<quint32>(meta.texture_metas.size()), static_cast<quint32>(meta.subtexture_rects.size()),
						   static_cast<quint32>(png_data.size())};
	out.writeRawData(reinterpret_cast<const char *>(&header), sizeof(header));
	for (const QString &path : meta.texture_metas) {
		QByteArray utf8 = path.toUtf8();
		quint16 len = static_cast<quint16>(utf8.size());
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
		SFERROR("Failed to open atlas file: %s", path.toLocal8Bit().data());
		return std::nullopt;
	}
	QDataStream in(&file);
	in.setVersion(QDataStream::Qt_6_3);
	in.setByteOrder(QDataStream::LittleEndian);
	AtlasFileHeader header;
	if (in.readRawData(reinterpret_cast<char *>(&header), sizeof(header)) != sizeof(header)) {
		SFERROR("Invalid atlas header size: %s", path.toLocal8Bit().data());
		return std::nullopt;
	}
	if (header.magic != ATLAS_MAGIC) {
		SFERROR("Invalid atlas magic number: %s", path.toLocal8Bit().data());
		return std::nullopt;
	}
	if (header.version != ATLAS_VERSION) {
		SFERROR("Unsupported atlas version: %d in %s", header.version, path.toLocal8Bit().data());
		return std::nullopt;
	}
	SAtlas atlas;
	atlas.meta.full_path = path;
	for (quint32 i = 0; i < header.texture_count; i++) {
		quint16 len;
		in >> len;
		QByteArray buffer(len, Qt::Uninitialized);
		if (in.readRawData(buffer.data(), len) != len) {
			SFERROR("Failed to read texture path: %s", path.toLocal8Bit().data());
			return std::nullopt;
		}
		atlas.meta.texture_metas.append(QString::fromUtf8(buffer));
	}
	for (quint32 i = 0; i < header.rect_count; i++) {
		qint32 x, y, w, h;
		in >> x >> y >> w >> h;
		atlas.meta.subtexture_rects.append(QRect(x, y, w, h));
	}
	QByteArray png_data(header.png_size, Qt::Uninitialized);
	if (in.readRawData(png_data.data(), header.png_size) != static_cast<int>(header.png_size)) {
		SFERROR("Failed to read PNG data: %s", path.toLocal8Bit().data());
		return std::nullopt;
	}
	atlas.atlas.loadFromData(png_data, "PNG");
	if (atlas.atlas.isNull()) {
		SFERROR("Failed to load atlas image: %s", path.toLocal8Bit().data());
		return std::nullopt;
	}
	file.close();
	return atlas;
}
