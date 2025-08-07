#pragma once

#include <QGridLayout>
#include <QUuid>
#include <QVector>

#include "component_field.h"

enum class EComponentType {
	Transform,
};

class SComponent {
  public:
	SComponent();
	inline const QUuid &id() const { return m_Guid; }
	virtual const char *component_name() const = 0;
	virtual EComponentType component_type() const = 0;
	inline virtual QGridLayout *layout() { return m_Layout; }
	virtual void serialize(QDataStream &stream) const;
	virtual void deserialize(QDataStream &);
	static std::unique_ptr<SComponent> factory(EComponentType type, QDataStream &in);
	inline const QVector<SQComponentField *> &component_fields() const { return m_ComponentFields; }

  protected:
	QGridLayout *m_Layout;
	QVector<SQComponentField *> m_ComponentFields;
	QUuid m_Guid;
};
