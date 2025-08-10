#pragma once

#include "../editor_core.h"
#include "entity.h"
#include <QWidget>

class SComponent;

class SQEntityInspector : public QWidget {
	Q_OBJECT
  public:
	explicit SQEntityInspector(QWidget *parent = nullptr);
	~SQEntityInspector();
	result<> set_entity(SEntity *entity);

  public slots:
	void set_entities(const QVector<SEntity *> &entities);

  private:
	void clear_layout();

  private:
	std::vector<SComponent *> m_Components;
};
