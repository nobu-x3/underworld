#pragma once

#include <QWidget>

class SQEntityInspector : public QWidget {
	Q_OBJECT
  public:
	explicit SQEntityInspector(QWidget *parent = nullptr);
	~SQEntityInspector();
};