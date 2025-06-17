#include <QDockWidget>

class SQLevelView;

class SQLevelDock : public QDockWidget {
	Q_OBJECT
  public:
	explicit SQLevelDock(QWidget *parent = nullptr);
	~SQLevelDock();

  private:
	SQLevelView *m_LevelView;
};