#include "entity.h"
#include "components/component.h"
#include "components/component_field.h"
#include "components/transform_component.h"

SEntity::SEntity(const QUuid &parent_id) : m_Guid(QUuid::createUuid()), m_ParentGuid(parent_id), m_TransformComponent(), m_NameComponent() {}

SEntity::SEntity(SEntity &&other) noexcept
	: m_Guid(std::move(other.m_Guid)), m_ParentGuid(std::move(other.m_ParentGuid)), m_NameComponent(std::move(other.m_NameComponent)),
	  m_TransformComponent(std::move(other.m_TransformComponent)), m_Components(std::move(other.m_Components)), m_Children(std::move(other.m_Children)) {}

SEntity &SEntity::operator=(SEntity &&other) noexcept {
	m_Guid = std::move(other.m_Guid);
	m_ParentGuid = std::move(other.m_ParentGuid);
	m_NameComponent = std::move(other.m_NameComponent);
	m_TransformComponent = std::move(other.m_TransformComponent);
	m_Components = std::move(other.m_Components);
	m_Children = std::move(other.m_Children);
	return *this;
}

SEntity::~SEntity() {}

QString SEntity::name() const {
	SQComponentField *comp_field = m_NameComponent.component_fields()[0];
	if (comp_field) {
		QVariant value = comp_field->get_value();
		return value.toString();
	}
	return QString();
}

void SEntity::add_child(SEntity entity) { m_Children.push_back(std::move(entity)); }

void SEntity::add_component(std::unique_ptr<SComponent> comp) { m_Components.push_back(std::move(comp)); }

const SComponent *SEntity::find_component(const QUuid &id) const {
	if (m_NameComponent.uuid() == id)
		return &m_NameComponent;
	if (m_TransformComponent.uuid() == id)
		return &m_TransformComponent;
	auto it = std::find_if(m_Components.begin(), m_Components.end(), [id](const std::unique_ptr<SComponent> &comp) { return comp->uuid() == id; });
	if (it == m_Components.end())
		return nullptr;
	return (*it).get();
}

bool SEntity::has_component(EComponentType type) const {
	if (type == EComponentType::Transform || type == EComponentType::Name)
		return true;
	auto it = std::find_if(m_Components.begin(), m_Components.end(), [type](const std::unique_ptr<SComponent> &comp) { return comp->component_type() == type; });
	return it != m_Components.end();
}

void SEntity::update() {}

void SEntity::serialize(QDataStream &out) const {
	out << m_Guid;
	m_NameComponent.serialize(out);
	m_TransformComponent.serialize(out);
	out << static_cast<quint64>(m_Components.size());
	for (const std::unique_ptr<SComponent> &comp : m_Components) {
		comp->serialize(out);
	}
	out << static_cast<quint64>(m_Children.size());
	for (const SEntity &child : m_Children) {
		child.serialize(out);
	}
}

void SEntity::deserialize(QDataStream &in) {
	in >> m_Guid;
	EComponentType type;
	in >> type;
	m_NameComponent.deserialize(in);
	in >> type;
	m_TransformComponent.deserialize(in);
	quint64 comps_count;
	in >> comps_count;
	m_Components.reserve(comps_count);
	for (quint64 i = 0; i < comps_count; ++i) {
		EComponentType type;
		in >> type;
		std::unique_ptr<SComponent> comp = SComponent::factory(type, in);
		m_Components.push_back(std::move(comp));
	}
	quint64 children_count;
	in >> children_count;
	m_Children.reserve(children_count);
	for (quint64 i = 0; i < children_count; ++i) {
		SEntity child{m_Guid};
		child.deserialize(in);
		m_Children.push_back(std::move(child));
	}
}

quint64 SEntity::children_count_recursive() const {
	quint64 children_count = m_Children.size();
	for (auto &&child : m_Children) {
		children_count += child.children_count_recursive();
	}
	return children_count;
}
