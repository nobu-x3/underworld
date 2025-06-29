#pragma once

#include <QWidget>

class SSceneData;
class QStandardItemModel;
class QListView;
class QToolButton;
class QItemSelection;

class SQSceneLayerWidget : public QWidget {
    Q_OBJECT
public:
    explicit SQSceneLayerWidget(QWidget* parent = nullptr);
    ~SQSceneLayerWidget();

    void set_scene_data(SSceneData* scene_data);
    void refresh_layers();

signals:
    void layer_selection_changed(int layer_index);
    void layers_reordered();
    void add_layer_requested();

private slots:
    void on_add_layer_clicked();
    void on_remove_layer_clicked();
    void on_move_layer_up_clicked();
    void on_move_layer_down_clicked();
    void on_selection_changed(const QItemSelection& selected, const QItemSelection& deselected);
    void on_context_menu_requested(const QPoint& pos);

private:
    void setup_ui();
    void update_button_states();

    SSceneData* m_SceneData = nullptr;
    QStandardItemModel* m_LayerModel;
    QListView* m_LayerView;
    QToolButton* m_AddButton;
    QToolButton* m_RemoveButton;
    QToolButton* m_UpButton;
    QToolButton* m_DownButton;
};
