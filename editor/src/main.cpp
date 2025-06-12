#include <QApplication>
#include "main_window.h"

int main(int argc, char **argv) {
    QApplication app {argc, argv};
    SQMainWindow main_window {nullptr};
    main_window.show();
    return app.exec();
}
