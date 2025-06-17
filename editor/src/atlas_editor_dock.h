#pragma once

#include <QDockWidget>

class SFileSystemModel;
class SAtlasEditor;

class SQAtlasEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQAtlasEditorDock(SFileSystemModel *model, QWidget *parent = nullptr);
	~SQAtlasEditorDock();

  private:
	SAtlasEditor *m_AtlasEditor;
};