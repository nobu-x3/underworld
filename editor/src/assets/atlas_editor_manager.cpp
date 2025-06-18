#include "atlas_editor_manager.h"
#include "file_system_model.h"
#include <QBuffer>
#include <QColor>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonValue>
#include <QJsonObject>
#include <logger.h>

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
		if (meta_full_path.isEmpty()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - meta file's path is empty for atlas at path %s.", full_path.data());
			continue;
		}
		QFile meta_file{meta_full_path};
		if (!meta_file.exists()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model - empty meta file at path %s does not exits.", meta_full_path.data());
			continue;
		}
		if (!meta_file.open(QFile::OpenModeFlag::ReadOnly)) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted model - could not open meta file at path %s.", meta_full_path.data());
			continue;
		}
		QByteArray meta_contents = meta_file.readAll();
		meta_file.close();
		QJsonDocument meta_json_doc = QJsonDocument::fromJson(meta_contents);
		if (meta_json_doc.isNull()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted meta file, could not convert to JSON at path %s.", meta_full_path.data());
			continue;
		}
		const QJsonObject meta_json = meta_json_doc.object();
		const QJsonValue text_count_json = meta_json["textures_count"];
		if (text_count_json.isUndefined() || text_count_json.isNull()) {
			SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted meta file, could not find \"textures_count\" in meta file at path %s.", meta_full_path.data());
			continue;
		}
		int texture_count = text_count_json.toInt();
		const QJsonValue texture_metas_json_val = meta_json["metas"];
		QVector<QString> texture_meta_paths{};
		texture_meta_paths.reserve(texture_count);
		if (texture_count > 0) {
			if (texture_metas_json_val.isNull() || texture_metas_json_val.isUndefined() || !texture_metas_json_val.isArray()) {
				SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted meta file, could not find \"metas\" that's an array in meta file at path %s.", meta_full_path.data());
				continue;
			}
			const QJsonArray texture_metas_json_array = texture_metas_json_val.toArray();
			if (texture_metas_json_array.size() != texture_count) {
				SFERROR("SEditorAtlasManager::create_atlas_cache - corrupted meta file, \"textures_count\" != \"metas\".size() at path %s.", meta_full_path.data());
				continue;
			}
			for (int i = 0; i < texture_metas_json_array.size(); ++i) {
				texture_meta_paths.push_back(texture_metas_json_array[i].toString());
				// TODO: add checks here
			}
		}
		QVector<QImage> textures{};
		textures.reserve(texture_count);
		for (auto &&path : texture_meta_paths) {
			QImage img{path};
			textures.emplace_back(std::move(img));
		}
		atlas_images.emplace_back(std::move(img));
		atlas_image_map.insert(meta_full_path, std::move(textures));
		meta_paths.emplace_back(meta_full_path);
		SAtlasMeta atlas_meta{std::move(meta_full_path), texture_count, std::move(texture_meta_paths)};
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


const SAtlas &SEditorAtlasManager::create_new_empty_atlas(const QString &atlas_full_path) {
	QImage atlas_img{QSize(1, 1), QImage::Format::Format_RGBA64};
	QByteArray ba;
	QBuffer buffer(&ba);
	buffer.open(QIODevice::WriteOnly);
	atlas_img.save(&buffer, "PNG");
	QFile atlas_file{atlas_full_path};
	atlas_file.open(QFile::OpenModeFlag::WriteOnly);
	atlas_file.write(buffer.data());
	atlas_file.close();
	QString atlas_meta_path = QString("%1.meta").arg(atlas_full_path);
	QJsonParseError parse_error;
	QJsonDocument json_doc = QJsonDocument::fromJson("{\"textures_count\": 0, \"metas\": []}", &parse_error);
	if (parse_error.error)
		qDebug() << parse_error.errorString() << "\n";
	QFile meta_file{atlas_meta_path};
	meta_file.open(QFile::OpenModeFlag::WriteOnly);
	meta_file.write(json_doc.toJson());
	meta_file.close();
	SAtlas atlas = {QPixmap(), {}, {atlas_meta_path, 0, {}}};
	m_AtlasCache.insert(atlas_meta_path, std::move(atlas));
	m_Model->import_asset(atlas_full_path);
	return get_atlas(atlas_meta_path);
}

const SAtlas &SEditorAtlasManager::get_atlas(const QString &atlas_meta_full_path) { return m_AtlasCache[atlas_meta_full_path]; }