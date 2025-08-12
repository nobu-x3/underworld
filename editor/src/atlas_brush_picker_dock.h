#pragma once

#include <QDockWidget>

class SQAtlasBrushPicker;
class SQFileSystemModel;

class SQAtlasBrushPickerDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQAtlasBrushPickerDock(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQAtlasBrushPickerDock();
	inline SQAtlasBrushPicker *editor() { return m_Editor; }

  public slots:
	void on_layer_selection_about_to_change();
	void on_tilemap_layer_selection_changed(QString atlas_full_path, int layer_index);

  private:
	SQAtlasBrushPicker *m_Editor;
};
