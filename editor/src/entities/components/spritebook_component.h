#pragma once

#include "component.h"

class QAbstractItemModel;

class SSpritebookComponent : public SComponent {
  public:
	explicit SSpritebookComponent();
	~SSpritebookComponent();
	inline const char *component_name() const override { return "Spritebook"; }
	EComponentType component_type() const override { return EComponentType::Spritebook; }
	QTreeWidgetItem *create_tree_widget_item() override;
	const QUuid &uuid() const override;

  private:
	QAbstractItemModel *m_AtlasFilterModel;
};
