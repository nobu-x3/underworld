#pragma once

#include "component.h"

class STransform2DComponent final : public SComponent {
  public:
	explicit STransform2DComponent();
	inline const char *component_name() const override { return "Transform2D"; }
	EComponentType component_type() const override { return EComponentType::Transform; }
	QTreeWidgetItem *create_tree_widget_item() override;
	void populate_tree_widget(QTreeWidget *tree, QTreeWidgetItem *item) override;
	const QUuid &uuid() const override;
	QVector2D position() const;
	QVector2D scale() const;
	void position(QVector2D &pos);
	void scale(QVector2D &scale);
	void rotation(float rot);
	float rotation() const;

};
