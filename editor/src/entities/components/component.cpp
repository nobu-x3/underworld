#include "component.h"
#include "component_field.h"

SComponent::SComponent() : m_Guid(QUuid::createUuid()), m_Layout(new QGridLayout) {}

void SComponent::serialize(QDataStream &stream) const {
	stream << component_type();
	stream << m_Guid;
	for (auto &&field : m_ComponentFields) {
		field->serialize(stream);
	}
}

void SComponent::deserialize(QDataStream &data_stream) {
	data_stream >> m_Guid;
	for (auto &&field : m_ComponentFields) {
		field->deserialize(data_stream);
	}
}
