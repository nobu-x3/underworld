#include "component.h"
#include "component_field.h"
#include "logger.h"
#include "transform_component.h"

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

std::unique_ptr<SComponent> SComponent::factory(EComponentType type, QDataStream &in) {
	switch (type) {
	case EComponentType::Transform: {
		std::unique_ptr<SComponent> transform = std::make_unique<STransform2DComponent>();
		transform->deserialize(in);
		return std::move(transform);
	}
	default:
		SFFATAL("Unknown component type.");
		return nullptr;
	}
}
