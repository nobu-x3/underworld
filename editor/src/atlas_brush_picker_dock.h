#pragma once

#include <QDockWidget>

class SQAtlasBrushPicker;
class SQFileSystemModel;

class SQAtlasBrushPickerDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQAtlasBrushPickerDock(SQFileSystemModel* model, QWidget *parent = nullptr);
	~SQAtlasBrushPickerDock();

  private:
	SQAtlasBrushPicker *m_Editor;
};
