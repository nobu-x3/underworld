#pragma once

#include <QWidget>

class SComponent;

class SQEntityInspector : public QWidget {
	Q_OBJECT
  public:
	explicit SQEntityInspector(QWidget *parent = nullptr);
	~SQEntityInspector();

  private:
	SComponent *m_TestComponent;
};