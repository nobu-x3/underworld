#pragma once

#include <QDockWidget>

class SQSceneLayerEditor;

class SQSceneLayerEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQSceneLayerEditorDock(QWidget *parent = nullptr);
	~SQSceneLayerEditorDock();

  private:
	SQSceneLayerEditor *m_Editor;
};
