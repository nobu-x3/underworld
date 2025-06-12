#include <QMainWindow>

class SQMainWindow : public QMainWindow {
    Q_OBJECT
    public:
        SQMainWindow(QWidget *parent = nullptr, Qt::WindowFlags flags = Qt::WindowFlags());
        ~SQMainWindow();
};
