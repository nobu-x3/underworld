#include "entity.h"
#include "components/transform_component.h"

SEntity::SEntity(const QUuid& parent_id) : m_Guid(QUuid::createUuid()), m_ParentGuid(parent_id), m_TransformComponent() {}

SEntity::~SEntity() {}

const SComponent *SEntity::find_component(const QUuid& id) const {
	if (m_TransformComponent.id() == id)
		return &m_TransformComponent;
	auto it = std::find_if(m_Components.begin(), m_Components.end(), [id](const SComponent &comp) { return comp.id() == id; });
	if (it == m_Components.end())
		return nullptr;
	return &(*it);
}

bool SEntity::has_component(EComponentType type) const {
	if (type == EComponentType::Transform)
		return true;
	auto it = std::find_if(m_Components.begin(), m_Components.end(), [type](const SComponent &comp) { return comp.component_type() == type; });
	return it != m_Components.end();
}

void SEntity::update() {}
