#pragma once

#include <QDockWidget>

class SQFileSystemModel;
class SQAtlasEditor;

class SQAtlasEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQAtlasEditorDock(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQAtlasEditorDock();

  private:
	SQAtlasEditor *m_AtlasEditor;
};