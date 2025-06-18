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
#include <logger.h>
#include <qglobal.h>
#include <qjsondocument.h>

bool SAtlasMeta::read(const QString &path, SAtlasMeta &atlas_meta) {
	if (path.isEmpty()) {
		SFERROR("SAtlasMeta::read - meta file's path is empty for atlas at path %s.", path.data());
		return false;
	}
	const QString abs_path = get_abs_path_from_base(path);
	QFile meta_file{abs_path};
	if (!meta_file.exists()) {
		SFERROR("SAtlasMeta::read - corrupted model - empty meta file at path %s does not exits.", abs_path.data());
		return false;
	}
	if (!meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
		SFERROR("SAtlasMeta::read - corrupted model - could not open meta file at path %s.", abs_path.data());
		return false;
	}
	QByteArray meta_contents = meta_file.readAll();
	meta_file.close();
	QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
	if (meta_json_doc.isNull()) {
		SFERROR("SAtlasMeta::read - corrupted meta file, could not convert to JSON at path %s.", abs_path.data());
		return false;
	}
	const QJsonObject meta_json = meta_json_doc.object();
	const QJsonValue text_count_json = meta_json["textures_count"];
	if (text_count_json.isUndefined() || text_count_json.isNull()) {
		SFERROR("SAtlasMeta::read - corrupted meta file, could not find \"textures_count\" in meta file at path %s.", abs_path.data());
		return false;
	}
	int texture_count = text_count_json.toInt();
	const QJsonValue texture_metas_json_val = meta_json["metas"];
	QVector<QString> texture_meta_paths{};
	texture_meta_paths.reserve(texture_count);
	if (texture_count > 0) {
		if (texture_metas_json_val.isNull() || texture_metas_json_val.isUndefined() || !texture_metas_json_val.isArray()) {
			SFERROR("SAtlasMeta::read - corrupted meta file, could not find \"metas\" that's an array in meta file at path %s.", abs_path.data());
			return false;
		}
		const QJsonArray texture_metas_json_array = texture_metas_json_val.toArray();
		if (texture_metas_json_array.size() != texture_count) {
			SFERROR("SAtlasMeta::read - corrupted meta file, \"textures_count\" != \"metas\".size() at path %s.", abs_path.data());
			return false;
		}
		for (int i = 0; i < texture_metas_json_array.size(); ++i) {
			texture_meta_paths.push_back(texture_metas_json_array[i].toString());
			// TODO: add checks here
		}
	}
	QVector<QImage> textures{};
	textures.reserve(texture_count);
	for (auto &&_path : texture_meta_paths) {
		QImage img{_path};
		textures.emplace_back(std::move(img));
	}
	atlas_meta = {std::move(abs_path), texture_count, std::move(texture_meta_paths)};
	return true;
}

bool SAtlasMeta::write(const QString &path) {
	if (path.isEmpty()) {
		SFERROR("SAtlasMeta::write - meta file's path is empty for atlas at path %s.", path.data());
		return false;
	}
	QFileInfo fi{path};
	const QString meta_full_path = fi.absoluteFilePath();
	QJsonObject json;
	json["textures_count"] = textures_count;
	QJsonArray metas;
	for (auto &&path : texture_metas)
		metas.append(path);
	json["metas"] = std::move(metas);
	QFile meta_file{meta_full_path};
	if (!meta_file.open(QFile::OpenModeFlag::WriteOnly)) {
		SFERROR("SAtlasMeta::write - could not open meta file at path %s.", meta_full_path.data());
		return false;
	}
	meta_file.write(QJsonDocument(json).toJson());
	meta_file.close();
	return true;
}

SEditorAtlasManager &SEditorAtlasManager::instance() {
	static SEditorAtlasManager mgr{};
	return mgr;
}

SEditorAtlasManager::SEditorAtlasManager() {}

SEditorAtlasManager::~SEditorAtlasManager() {}

void SEditorAtlasManager::init(SQFileSystemModel *model) {
	if (model->is_loaded())
		init_impl(model);
	else
		connect(model, &SQFileSystemModel::loading_finished, [=]() { init_impl(model); });
}

void SEditorAtlasManager::init_impl(SQFileSystemModel *model) {
	m_Model = model;
	create_atlas_cache();
}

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
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model - no atlas at path %s.", full_path.data());
			continue;
		}
		QImage img{full_path};
		if (img.isNull()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model - cannot parse image at path %s.", full_path.data());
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
			SFERROR("SEditorAtlasManager::create_atlas_cache - error while parsing atlas meta at path %s.", full_path.data());
			continue;
		}
		atlas_meta.full_path = meta_full_path;
		QVector<QImage> textures{};
		textures.reserve(atlas_meta.textures_count);
		for (auto &&path : atlas_meta.texture_metas) {
			QString path_cpy = path;
			path_cpy.replace(".meta", "");
			QImage img{path_cpy};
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
		m_AtlasCache.insert(atlas_meta.full_path, {QPixmap::fromImage(image), textures, atlas_meta});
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
			SFERROR("Given texture does not have meta file - given path %s", dep.data());
			return;
		}
		if (!tex_meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
			SFERROR("Could not open meta file at path %s.", dep.data());
			return;
		}
		QByteArray meta_contents = tex_meta_file.readAll();
		tex_meta_file.close();
		QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
		if (meta_json_doc.isNull()) {
			SFERROR("Corrupted meta file, could not convert to JSON at path %s.", dep.data());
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
			SFWARN("You most likely manually removed the dependency in texture meta at path %s to atlas at path %s.", dep.data(), atlas_meta_full_path.data());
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
	QVector<QImage> texture_images{};
	for (auto &&texture_full_path : textures_full_path) {
		const QImage texture_image{texture_full_path};
		if (texture_image.isNull()) {
			SFERROR("Cannot add empty texture to atlas - given path %s", texture_full_path.data());
			return;
		}
		// Add the basename of atlas to dependencies of this texture
		const QString tex_meta_full_path = QString("%1.meta").arg(texture_full_path);
		QFile tex_meta_file{tex_meta_full_path};
		if (!tex_meta_file.exists()) {
			SFERROR("Given texture does not have meta file - given path %s", tex_meta_full_path.data());
			return;
		}
		if (!tex_meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
			SFERROR("Could not open meta file at path %s.", tex_meta_full_path.data());
			return;
		}
		QByteArray meta_contents = tex_meta_file.readAll();
		tex_meta_file.close();
		QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
		if (meta_json_doc.isNull()) {
			SFERROR("Corrupted meta file, could not convert to JSON at path %s.", tex_meta_full_path.data());
			return;
		}
		QJsonObject meta_json = meta_json_doc.object();
		QJsonValue tex_deps_json_val = meta_json["deps"];
		if (!tex_deps_json_val.isArray()) {
			SFERROR("\"deps\" in meta file must be an array! %s.", tex_meta_full_path.data());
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
				   tex_meta_full_path.data(), atlas_meta_full_path.data());
		}
		// Add texture to atlas meta
		const QString tex_meta_base_path = get_base_path_from_abs(tex_meta_full_path);
		atlas.meta.texture_metas.push_back(std::move(tex_meta_base_path));
		++atlas.meta.textures_count;
		texture_images.push_back(texture_image);
	}
	// Write back
	atlas.meta.write(atlas.meta.full_path);
	atlas.images.append(std::move(texture_images));
}

void SEditorAtlasManager::add_texture_to_atlas(const QString &atlas_meta_full_path, const QString &texture_full_path) {
	SAtlas &atlas = m_AtlasCache[atlas_meta_full_path];
	const QImage texture_image{texture_full_path};
	if (texture_image.isNull()) {
		SFERROR("Cannot add empty texture to atlas - given path %s", texture_full_path.data());
		return;
	}
	// Add the basename of atlas to dependencies of this texture
	const QString tex_meta_full_path = QString("%1.meta").arg(texture_full_path);
	QFile tex_meta_file{tex_meta_full_path};
	if (!tex_meta_file.exists()) {
		SFERROR("Given texture does not have meta file - given path %s", tex_meta_full_path.data());
		return;
	}

	if (!tex_meta_file.open(QFile::OpenModeFlag::ReadWrite)) {
		SFERROR("Could not open meta file at path %s.", tex_meta_full_path.data());
		return;
	}
	QByteArray meta_contents = tex_meta_file.readAll();
	tex_meta_file.close();
	QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
	if (meta_json_doc.isNull()) {
		SFERROR("Corrupted meta file, could not convert to JSON at path %s.", tex_meta_full_path.data());
		return;
	}
	QJsonObject meta_json = meta_json_doc.object();
	QJsonValue tex_deps_json_val = meta_json["deps"];
	if (!tex_deps_json_val.isArray()) {
		SFERROR("\"deps\" in meta file must be an array! %s.", tex_meta_full_path.data());
		return;
	}
	QJsonArray texture_metas_json_array = tex_deps_json_val.toArray();
	const QString atlas_meta_base_path = get_base_path_from_abs(atlas.meta.full_path);
	texture_metas_json_array.push_back(std::move(atlas_meta_base_path));
	meta_json["deps"] = texture_metas_json_array;
	// Add texture to atlas meta
	const QString tex_meta_base_path = get_base_path_from_abs(tex_meta_full_path);
	atlas.meta.texture_metas.push_back(std::move(tex_meta_base_path));
	++atlas.meta.textures_count;
	// Write back
	tex_meta_file.open(QFile::OpenModeFlag::WriteOnly);
	tex_meta_file.write(QJsonDocument(meta_json).toJson());
	tex_meta_file.close();
	atlas.meta.write(atlas_meta_full_path);
	atlas.images.push_back(std::move(texture_image));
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
	QJsonDocument json_doc = QJsonDocument::fromJson("{\"textures_count\": 0, \"metas\": []}", &parse_error);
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

SAtlas *SEditorAtlasManager::get_atlas(const QString &atlas_meta_full_path) { return &m_AtlasCache[atlas_meta_full_path]; }
