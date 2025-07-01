#pragma once

#include <QDockWidget>

class SQSceneEditor;
class SQFileSystemModel;

class SQSceneEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQSceneEditorDock(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQSceneEditorDock();
	inline SQSceneEditor *editor() { return m_Editor; }

  private:
	SQSceneEditor *m_Editor;
};
