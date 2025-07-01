#pragma once

#include <QDockWidget>

class SQSceneLayerEditor;

class SQSceneLayerEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQSceneLayerEditorDock(QWidget *parent = nullptr);
	~SQSceneLayerEditorDock();
	inline SQSceneLayerEditor *editor() { return m_Editor; }

  private:
	SQSceneLayerEditor *m_Editor;
};
