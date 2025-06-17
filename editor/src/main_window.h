#include <QMainWindow>

class QCloseEvent;
class SLevelDock;
class SAssetBrowserDock;
class SQAtlasEditorDock;
class SFileSystemModel;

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
  	SFileSystemModel* m_FSModel;
	SLevelDock *m_LevelDock;
    SAssetBrowserDock* m_AssetBrowser;
    SQAtlasEditorDock* m_AtlasEditor;
};