#pragma once

#include <QDockWidget>

class SQSceneLayerEditor;
class SQFileSystemModel;

class SQSceneLayerEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQSceneLayerEditorDock(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQSceneLayerEditorDock();
	inline SQSceneLayerEditor *editor() { return m_Editor; }

  private:
	SQSceneLayerEditor *m_Editor;
};
