#include "main_window.h"
#include <QApplication>
#include <QFile>

int main(int argc, char **argv) {
	QApplication app{argc, argv};
	QFile qss(":qdarkstyle/dark/darkstyle.qss");
	if (qss.exists()) {
		qss.open(QFile::ReadOnly | QFile::Text);
		QTextStream ts(&qss);
		app.setStyleSheet(ts.readAll());
	}
	SQMainWindow main_window{nullptr};
	main_window.show();
	return app.exec();
}
