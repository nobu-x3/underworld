#include "component.h"
#include "component_field.h"
#include "logger.h"
#include "name_component.h"
#include "transform_component.h"
#include <QTreeWidget>

SComponent::SComponent() : m_Layout(new QGridLayout) {}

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

std::unique_ptr<SComponent> SComponent::factory(EComponentType type, QDataStream &in) {
	switch (type) {
	case EComponentType::Transform: {
		std::unique_ptr<SComponent> transform = std::make_unique<STransform2DComponent>();
		transform->deserialize(in);
		return std::move(transform);
	}
	case EComponentType::Name: {
		std::unique_ptr<SComponent> name = std::make_unique<SNameComponent>();
		name->deserialize(in);
		return std::move(name);
	}
	default:
		SFFATAL("Unknown component type.");
		return nullptr;
	}
}
