#include "component.h"
#include "component_field.h"

void SComponent::serialize(QDataStream &stream) const {
	QDataStream data_stream{};
	for (auto &&field : m_ComponentFields) {
		field->serialize(stream);
	}
}

void SComponent::deserialize(QDataStream &data_stream) {
	for (auto &&field : m_ComponentFields) {
		field->deserialize(data_stream);
	}
}