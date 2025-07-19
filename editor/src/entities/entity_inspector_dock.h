#pragma once

#include <QDockWidget>

class SQEntityInspector;

class SQEntityInspectorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQEntityInspectorDock(QWidget *parent = nullptr);
	~SQEntityInspectorDock();
	inline SQEntityInspector *inspector() { return m_Editor; }

  private:
	SQEntityInspector *m_Editor;
};
