#pragma once

#include "component.h"

class SNameComponent : public SComponent {
  public:
	explicit SNameComponent();
	~SNameComponent();
	inline const char *component_name() const override { return "Name"; }
	EComponentType component_type() const override { return EComponentType::Name; }
	QTreeWidgetItem *create_tree_widget_item() override;
	void populate_tree_widget(QTreeWidget *tree, QTreeWidgetItem *item) override;
	const QUuid &uuid() const override;
};
