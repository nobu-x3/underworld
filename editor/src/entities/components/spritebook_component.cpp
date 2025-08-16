#include "spritebook_component.h"
#include "../../assets/asset_filter_proxy.h"
#include "../../assets/file_system_model.h"
#include "component_field.h"
#include <QAbstractItemModel>
#include <QTreeWidgetItem>

SSpritebookComponent::SSpritebookComponent() : SComponent() {
	SQAssetFilterProxyModel *filter_model = new SQAssetFilterProxyModel(&SQFileSystemModel::instance());
	filter_model->set_asset_filter_type(EAssetFilterType::Atlas);
	m_AtlasFilterModel = filter_model;
	SQDropdownField *atlas_dropdown = new SQDropdownField(m_AtlasFilterModel, SQDropdownField::SerializationMode::BasePath);
	atlas_dropdown->setObjectName("Atlas");
	m_ComponentFields.push_back(atlas_dropdown);
	SQIntField *speed_input = new SQIntField(false, 0, 120, 1, 1);
	speed_input->setObjectName("Rate");
	m_ComponentFields.push_back(speed_input);
}

SSpritebookComponent::~SSpritebookComponent() {}

QTreeWidgetItem *SSpritebookComponent::create_tree_widget_item() {
	QTreeWidgetItem *component_item = new QTreeWidgetItem();
	component_item->setText(0, component_name());
	component_item->setFlags(component_item->flags() | Qt::ItemIsSelectable | Qt::ItemIsEnabled);
	return component_item;
}

const QUuid &SSpritebookComponent::uuid() const {
	static QUuid uuid{"dc55528e-4ab4-4c42-a8cc-0adb7a01be90"};
	return uuid;
}
