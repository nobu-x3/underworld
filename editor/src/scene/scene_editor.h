#pragma once

#include <QWidget>

class SQFileSystemModel;
class SQAssetFilterProxyModel;
class SQSceneDrawer;
class QComboBox;
class SAtlas;
class QImage;
class QDockWidget;
class SSceneData;

class SQSceneEditor : public QWidget {
	Q_OBJECT
  public:
	SQSceneEditor(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQSceneEditor();

	inline SSceneData *current_scene_data() const { return m_CurrentScene; }

  public slots:
	void on_brush_changed(SAtlas *atlas, int texture_index);
	void on_layer_index_changed(QString, int index);

  private slots:
	void on_current_scene_changed(int ind);
	void on_new_scene_requested();
	void on_scene_save_requested();
	void on_edit_current_scene_atlases_requested();

  signals:
	void scene_selected(QString full_path);

  private:
	SQSceneDrawer *m_SceneDrawer{nullptr};
	SQAssetFilterProxyModel *m_Model{nullptr};
	QComboBox *m_SceneSelector{nullptr};
	QAction *m_NewSceneAction{nullptr};
	QAction *m_EditSceneAtlases{nullptr};
	QAction *m_SaveSceneAction{nullptr};
	SSceneData *m_CurrentScene{nullptr};
	QImage *m_CurrentImage{nullptr};
};
