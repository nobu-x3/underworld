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
	SQFileSystemModel *m_FSModel{nullptr};
	SQLevelDock *m_LevelDock{nullptr};
	SQAssetBrowserDock *m_AssetBrowser{nullptr};
	SQAtlasEditorDock *m_AtlasEditor{nullptr};
	SQSceneEditorDock *m_SceneEditor{nullptr};
	SQSceneLayerEditorDock *m_SceneLayerEditor{nullptr};
	SQAtlasBrushPickerDock *m_AtlasBrushPicker{nullptr};
};
