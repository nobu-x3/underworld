#pragma once

#include <QDockWidget>

class SQSceneEditor;
class SQFileSystemModel;

class SQSceneEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQSceneEditorDock(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQSceneEditorDock();

  private:
	SQSceneEditor *m_Editor;
};
