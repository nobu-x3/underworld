#pragma once

#include "components/transform_component.h"
#include <QUuid>
#include <vector>

class SEntity final {
  public:
	explicit SEntity(const QUuid &parent_id);
	SEntity(SEntity &&other) noexcept;
	SEntity &operator=(SEntity &&other) noexcept;
	SEntity(const SEntity &) = delete;
	SEntity &operator=(const SEntity &) = delete;
	~SEntity();
	inline const QUuid &id() const { return m_Guid; }
	inline const QUuid &parent() const { return m_ParentGuid; }
	inline STransform2DComponent &transform() { return m_TransformComponent; }
	inline const std::vector<SEntity> &children() const { return m_Children; }
	const SComponent *find_component(const QUuid &id) const;
	bool has_component(EComponentType type) const;
	void update();
	void serialize(QDataStream &out) const;
	void deserialize(QDataStream &in);

  private:
	QUuid m_Guid;
	QUuid m_ParentGuid;
	STransform2DComponent m_TransformComponent;
	std::vector<std::unique_ptr<SComponent>> m_Components;
	std::vector<SEntity> m_Children;
};
