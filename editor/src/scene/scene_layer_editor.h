#pragma once

#include <QWidget>

class SSceneData;
class QStandardItemModel;
class QListView;
class QToolButton;
class QItemSelection;
class SQFileSystemModel;
class SLogicLayer;

class SQSceneLayerEditor : public QWidget {
	Q_OBJECT
  public:
	explicit SQSceneLayerEditor(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQSceneLayerEditor();

	void set_scene_data(SSceneData *scene_data);
	void refresh_layers();

  public slots:
	void on_new_scene_selected(QString full_path);

  signals:
	void layer_selection_about_to_change();
	void tilemap_layer_selection_changed(QString atlas_full_path, int layer_index);
	void logic_layer_selection_changed(SLogicLayer *logic_layer);
	void layers_reordered();

  private slots:
	void on_add_tilemap_layer_clicked();
	void on_add_logic_layer_clicked();
	void on_remove_layer_clicked();
	void on_move_layer_up_clicked();
	void on_move_layer_down_clicked();
	void on_selection_changed(const QItemSelection &selected, const QItemSelection &deselected);
	void on_context_menu_requested(const QPoint &pos);

  private:
	void setup_ui();
	void update_button_states();

  private:
	SQFileSystemModel *m_Model = nullptr;
	SSceneData *m_SceneData = nullptr;
	QStandardItemModel *m_LayerModel = nullptr;
	QListView *m_LayerView = nullptr;
	QToolButton *m_AddButton = nullptr;
	QToolButton *m_RemoveButton = nullptr;
	QToolButton *m_UpButton = nullptr;
	QToolButton *m_DownButton = nullptr;
};
