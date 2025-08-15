#pragma once

#include "components/name_component.h"
#include "components/transform_component.h"
#include <QUuid>
#include <vector>

class SEntity final {
  public:
	explicit SEntity(const QUuid &parent_id = QUuid());
	SEntity(SEntity &&other) noexcept;
	SEntity &operator=(SEntity &&other) noexcept;
	SEntity(const SEntity &) = delete;
	SEntity &operator=(const SEntity &) = delete;
	~SEntity();
	inline const QUuid &id() const { return m_Guid; }
	inline const QUuid &parent() const { return m_ParentGuid; }
	inline SNameComponent &name_component() { return m_NameComponent; }
	inline STransform2DComponent &transform() { return m_TransformComponent; }
	inline std::vector<SEntity> &children() { return m_Children; }
	inline const std::vector<std::unique_ptr<SComponent>> &components() const { return m_Components; }
	void add_child(SEntity entity);
	void add_component(std::unique_ptr<SComponent> comp);
	QString name() const;
	const SComponent *find_component(const QUuid &id) const;
	bool has_component(EComponentType type) const;
	void update();
	void serialize(QDataStream &out) const;
	void deserialize(QDataStream &in);
	quint64 children_count_recursive() const;

  private:
	QUuid m_Guid;
	QUuid m_ParentGuid;
	SNameComponent m_NameComponent;
	STransform2DComponent m_TransformComponent;
	std::vector<std::unique_ptr<SComponent>> m_Components;
	std::vector<SEntity> m_Children;
};
