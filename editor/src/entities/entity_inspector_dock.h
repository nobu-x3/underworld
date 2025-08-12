#pragma once

#include <QDockWidget>

class SQEntityInspector;
class SQLogicLayerSceneHierarchy;
class SLogicLayer;

class SQLogicLayerEditorDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQLogicLayerEditorDock(QWidget *parent = nullptr);
	~SQLogicLayerEditorDock();
	inline SQEntityInspector *inspector() { return m_Inspector; }
	inline SQLogicLayerSceneHierarchy *hierachy() { return m_Hierarchy; }

  public slots:
	void on_logic_layer_changed(SLogicLayer *layer);
	void on_layer_selection_about_to_change();

  private:
	SQEntityInspector *m_Inspector;
	SQLogicLayerSceneHierarchy *m_Hierarchy;
};
