#pragma once

#include <QWidget>

class SQAtlasBrushPicker;
class SQFileSystemModel;
class SQAssetFilterProxyModel;
class SQLevelDrawer;
class QComboBox;
class SAtlas;
class QImage;
class QDockWidget;

class SQSceneEditor : public QWidget {
	Q_OBJECT
  public:
	SQSceneEditor(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQSceneEditor();

  private slots:
	void on_current_scene_changed(int ind);
	void on_new_scene_requested();
	void on_brush_changed(SAtlas *atlas, int index);

  private:
	SQAtlasBrushPicker *m_AtlasBrushPicker;
	SQLevelDrawer *m_LevelDrawer;
	SQAssetFilterProxyModel *m_Model;
	QComboBox *m_AtlasSelector;
	QAction *m_NewAtlasAction;
	QAction *m_EditSceneAtlases;
	SAtlas *m_CurrentAtlas;
	QImage *m_CurrentImage;
};
