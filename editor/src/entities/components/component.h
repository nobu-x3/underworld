#pragma once

#include <QGridLayout>
#include <QUuid>
#include <QVector>

#include "component_field.h"

class QTreeWidgetItem;
class QTreeWidget;

enum class EComponentType { Name, Transform, Spritebook };

class SComponent {
  public:
	SComponent();
	virtual const QUuid &uuid() const = 0;
	virtual const char *component_name() const = 0;
	virtual EComponentType component_type() const = 0;
	virtual QTreeWidgetItem *create_tree_widget_item() = 0;
	virtual void populate_tree_widget(QTreeWidget *tree, QTreeWidgetItem *item);
	inline virtual QGridLayout *layout() { return m_Layout; }
	virtual void serialize(QDataStream &stream) const;
	virtual void deserialize(QDataStream &);
	static std::unique_ptr<SComponent> factory(EComponentType type, QDataStream &in);
	static std::unique_ptr<SComponent> factory(EComponentType type);
	inline const QVector<SQComponentField *> &component_fields() const { return m_ComponentFields; }

  protected:
	QGridLayout *m_Layout;
	QVector<SQComponentField *> m_ComponentFields;
};
