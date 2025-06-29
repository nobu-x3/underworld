#pragma once

#include <QWidget>

class SQAtlasBrushPicker;
class SQFileSystemModel;
class SQAssetFilterProxyModel;
class SQSceneDrawer;
class QComboBox;
class SAtlas;
class QImage;
class QDockWidget;
class SSceneData;
class SQSceneLayerWidget;

class SQSceneEditor : public QWidget {
	Q_OBJECT
  public:
	SQSceneEditor(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQSceneEditor();

  private slots:
	void on_current_scene_changed(int ind);
	void on_new_scene_requested();
	void on_scene_save_requested();
	void on_brush_changed(SAtlas *atlas, int index);
    void on_edit_current_scenes_atlases_requested();

  private:
	SQSceneDrawer *m_SceneDrawer;
	SQAtlasBrushPicker *m_AtlasBrushPicker;
    SQSceneLayerWidget* m_SceneLayerWidget;
	SQAssetFilterProxyModel *m_Model;
	QComboBox *m_SceneSelector;
	QAction *m_NewSceneAction;
	QAction *m_EditSceneAtlases;
	QAction *m_SaveSceneAction;
	SSceneData *m_CurrentScene;
	QImage *m_CurrentImage;
};
