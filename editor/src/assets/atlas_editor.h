#pragma once

#include <QWidget>

class QTableView;
class SQFileSystemModel;
class QAction;
class SQAssetFilterProxyModel;
class SAtlas;
class QComboBox;
class SQImageViewer;

class SQAtlasEditor final : public QWidget {
	Q_OBJECT
  public:
	explicit SQAtlasEditor(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQAtlasEditor();

  private:
	void setup_ui();

  private slots:
	void on_current_atlas_changed(int index);
	void on_new_atlas_requested();
	void on_add_texture_request();

  private:
	SQAssetFilterProxyModel *m_Model;
    QComboBox* m_AtlasSelector;
    SQImageViewer* m_ImageViewer;
	QAction *m_NewAtlasAction;
	QAction* m_AddTextureToCurrentAtlasAction;
	SAtlas* m_CurrentAtlas;
};
