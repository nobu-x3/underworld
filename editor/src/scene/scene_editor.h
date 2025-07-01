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
	void on_brush_changed(SAtlas *atlas, int index);

  private slots:
	void on_current_scene_changed(int ind);
	void on_new_scene_requested();
	void on_scene_save_requested();
	void on_edit_current_scene_atlases_requested();

  signals:
	void scene_selected(QString full_path);

  private:
	SQSceneDrawer *m_SceneDrawer;
	SQAssetFilterProxyModel *m_Model;
	QComboBox *m_SceneSelector;
	QAction *m_NewSceneAction;
	QAction *m_EditSceneAtlases;
	QAction *m_SaveSceneAction;
	SSceneData *m_CurrentScene;
	QImage *m_CurrentImage;
};
