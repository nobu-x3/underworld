#include "scene_editor_manager.h"
#include "../assets/file_system_model.h"
#include "../editor_file_system.h"
#include <logger.h>

static SEditorSceneManager mgr{};

SEditorSceneManager &SEditorSceneManager::instance() { return mgr; }

SEditorSceneManager::SEditorSceneManager() {}

SEditorSceneManager::~SEditorSceneManager() {}

void SEditorSceneManager::init(SQFileSystemModel *model) {
	if (model->is_loaded())
		init_impl(model);
	else
		connect(model, &SQFileSystemModel::loading_finished, this, [=]() { init_impl(model); });
}

void SEditorSceneManager::change_atlases(const QString &scene_full_path, const QStringList &atlas_full_paths) {
	/* if (!m_SceneCache.contains(scene_full_path)) { */
	/* 	SFERROR("Trying to change atlases in scene that is not in cache, path: %s", scene_full_path.toLocal8Bit().data()); */
	/* 	return; */
	/* } */
	/* SSceneData &scene_data = m_SceneCache[scene_full_path]; */
	/* if (atlas_full_paths.size() == 0) { */
	/* 	scene_data.clear(); */
	/* 	return; */
	/* } */
	/* QSet<QString> current_atlas_metas{}; */
	/* for (auto &&ref : scene_data.textures()) { */
	/* 	current_atlas_metas.insert(ref.atlas_meta_path); */
	/* } */
	/* QStringList atlas_meta_full_paths{}; */
	/* atlas_meta_full_paths.reserve(atlas_full_paths.size()); */
	/* QVector<SSceneTextureReference> textures_to_remove{}; */
	/* for (auto &&atlas_path : atlas_full_paths) { */
	/* 	QString atlas_meta_full_path = QString("%1.meta").arg(atlas_path); */
	/* 	QString atlas_meta_base_path = get_base_path_from_abs(atlas_meta_full_path); */
	/* 	atlas_meta_full_paths.push_back(atlas_meta_full_path); */
	/* 	if (!current_atlas_metas.contains(atlas_meta_base_path)) { */
	/* 		for (auto &&texture_ref : scene_data.textures()) { */
	/* 			if (texture_ref.atlas_meta_path == atlas_meta_full_path) { */
	/* 				textures_to_remove.push_back(texture_ref); */
	/* 			} */
	/* 		} */
	/* 	} */
	/* } */
	/* for (auto &&text_ref : textures_to_remove) { */
	/* 	scene_data.remove_texture(text_ref); */
	/* } */
	/* scene_data.clear_atlases(); */
	/* for (auto &&fp : atlas_meta_full_paths) { */
	/* 	scene_data.add_atlas(fp); */
	/* } */
}

SSceneData *SEditorSceneManager::create_new_empty_scene(const QString &scene_full_path) {
	SSceneData scene_data{};
	scene_data.save(scene_full_path);
	m_SceneCache[scene_full_path] = std::move(scene_data);
	m_Model->import_asset(scene_full_path);
	return &m_SceneCache[scene_full_path];
}

SSceneData *SEditorSceneManager::get_scene(const QString &scene_full_path) {
	if (!m_SceneCache.contains(scene_full_path))
		return nullptr;
	return &m_SceneCache[scene_full_path];
}

void SEditorSceneManager::init_impl(SQFileSystemModel *model) {
	m_Model = model;
	create_scene_cache();
}

void SEditorSceneManager::create_scene_cache() {
	for (int i = 0; i < m_Model->rowCount(); ++i) {
		QModelIndex type_index = m_Model->index(i, EFileModelField::TYPE);
		if (!type_index.isValid()) {
			SFERROR("SSceneEditorManager::create_scene_cache - there was an error with the model while getting asset type.");
			continue;
		}
		EAssetType asset_type = type_index.data(SQFileSystemModel::RawDataRole).value<EAssetType>();
		if (asset_type != EAssetType::Scene)
			continue;
		QModelIndex full_path_index = m_Model->index(i, EFileModelField::PATH);
		if (!full_path_index.isValid()) {
			SFERROR("SSceneEditorManager::create_scene_cache - there was an error with the model while getting atlas' full path.");
			continue;
		}
		QString full_path = full_path_index.data().toString();
		if (full_path.isEmpty()) {
			SFERROR("SSceneEditorManager::create_scene_cache - corrupted model - empty atlas path.");
			continue;
		}
		std::optional<SSceneData> scene_data = SSceneData::load_from_path(full_path);
		if (!scene_data) {
			SFERROR("SSceneEditorManager::create_scene_cache - failed to load scene at path %s.", full_path.toLocal8Bit().data());
			continue;
		}
		m_SceneCache[full_path] = std::move(*scene_data);
	}
}

int SEditorSceneManager::add_layer(const QString &scene_full_path, const QString &atlas_full_path) {
	if (!m_SceneCache.contains(scene_full_path))
		return -1;
	auto &&scene = m_SceneCache[scene_full_path];
	scene.add_tilemap_layer(atlas_full_path);
	return scene.layers().size() - 1;
}

bool SEditorSceneManager::remove_layer(const QString &scene_full_path, int index) {
	if (!m_SceneCache.contains(scene_full_path))
		return false;
	auto &&scene = m_SceneCache[scene_full_path];
	int size = scene.layers().size();
	return scene.remove_layer(index);
}

bool SEditorSceneManager::move_layer(const QString &scene_full_path, int from_index, int to_index) {
	if (!m_SceneCache.contains(scene_full_path))
		return false;
	auto &&scene = m_SceneCache[scene_full_path];
	int size = scene.layers().size();
	return scene.move_layer(from_index, to_index);
}
