#include <QVector>

#include "component_field.h"

enum class EComponentType {
	Transform,
};

class SComponent {
  public:
	virtual const char *component_name() const = 0;
	virtual void serialize(QDataStream &stream) const;
	virtual void deserialize(QDataStream &);
	inline const QVector<std::unique_ptr<SQComponentField>> &component_fields() const { return m_ComponentFields; }

  protected:
	QVector<std::unique_ptr<SQComponentField>> m_ComponentFields;
};