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

  private:
	void clear_layout();

  private:
	std::vector<SComponent *> m_Components;
};
