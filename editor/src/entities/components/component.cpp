#include "component.h"
#include "../../assets/atlas_editor_manager.h"
#include "../../assets/file_system_model.h"
#include "component_field.h"
#include "entities/components/component_base.h"
#include "logger.h"
#include "name_component.h"
#include "spritebook_component.h"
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
	} break;
	case EComponentType::Name: {
		std::unique_ptr<SComponent> name = std::make_unique<SNameComponent>();
		name->deserialize(in);
		return std::move(name);
	} break;
	case EComponentType::Spritebook: {
		std::unique_ptr<SComponent> spritebook = std::make_unique<SSpritebookComponent>();
		spritebook->deserialize(in);
		return std::move(spritebook);
	} break;
	default:
		SFFATAL("Unknown component type.");
		return nullptr;
	}
}

std::unique_ptr<SComponent> SComponent::factory(EComponentType type) {
	switch (type) {
	case EComponentType::Transform: {
		std::unique_ptr<SComponent> transform = std::make_unique<STransform2DComponent>();
		return std::move(transform);
	} break;
	case EComponentType::Name: {
		std::unique_ptr<SComponent> name = std::make_unique<SNameComponent>();
		return std::move(name);
	} break;
	case EComponentType::Spritebook: {
		std::unique_ptr<SComponent> spritebook = std::make_unique<SSpritebookComponent>();
		return std::move(spritebook);
	} break;
	}
	return nullptr;
}

void SComponent::populate_tree_widget(QTreeWidget *tree, QTreeWidgetItem *item) {
	for (SQComponentField *field : m_ComponentFields) {
		if (!field)
			continue;
		QTreeWidgetItem *child = new QTreeWidgetItem(item);
		// Use object's objectName() as the label. If you keep names elsewhere,
		// replace this with the appropriate lookup.
		QString label = field->objectName();
		if (label.isEmpty())
			label = QStringLiteral("field");
		child->setText(0, label);
		// Ensure the widget expands horizontally in the value column
		QWidget *editor = static_cast<QWidget *>(field);
		if (editor) {
			editor->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
			// setItemWidget will reparent the widget into the tree viewport and size it to the column.
			tree->setItemWidget(child, 1, editor);
			// Clear any textual value since the widget is shown.
			child->setText(1, QString());
		} else {
			// Fallback: textual representation
			QVariant v = field->get_value();
			child->setText(1, v.toString());
		}
	}
}
