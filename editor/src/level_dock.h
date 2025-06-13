#include <QDockWidget>

class SLevelView;

class SLevelDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SLevelDock(QWidget *parent = nullptr);
	~SLevelDock();

  private:
	SLevelView *m_LevelView;
};