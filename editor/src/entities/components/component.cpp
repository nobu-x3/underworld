#include "component.h"
#include "component_field.h"

SComponent::SComponent() {
    m_Layout = new QGridLayout();
}

void SComponent::serialize(QDataStream &stream) const {
    stream << component_type();
	for (auto &&field : m_ComponentFields) {
		field->serialize(stream);
	}
}

void SComponent::deserialize(QDataStream &data_stream) {
	for (auto &&field : m_ComponentFields) {
		field->deserialize(data_stream);
	}
}