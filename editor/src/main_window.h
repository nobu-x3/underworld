#include <QMainWindow>

class QCloseEvent;
class SQLevelDock;
class SQAssetBrowserDock;
class SQAtlasEditorDock;
class SQSceneEditorDock;
class SQFileSystemModel;
class SQSceneLayerEditorDock;
class SQAtlasBrushPickerDock;

class SQMainWindow : public QMainWindow {
	Q_OBJECT
  public:
	SQMainWindow(QWidget *parent = nullptr, Qt::WindowFlags flags = Qt::WindowFlags());
	~SQMainWindow();

  protected:
	void closeEvent(QCloseEvent *evt) override;

  private:
	void create_menus();
	void init_docks();
	void read_settings();
	void write_settings();

  private:
	SQFileSystemModel *m_FSModel;
	SQLevelDock *m_LevelDock;
	SQAssetBrowserDock *m_AssetBrowser;
	SQAtlasEditorDock *m_AtlasEditor;
	SQSceneEditorDock *m_SceneEditor;
	SQSceneLayerEditorDock *m_SceneLayerEditor;
    SQAtlasBrushPickerDock* m_AtlasBrushPicker;
};
