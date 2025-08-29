#include "entity_inspector.h"
#include "components/component.h"
#include "components/transform_component.h"
#include <QHeaderView>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

SQEntityInspector::SQEntityInspector(QWidget *parent) : QWidget(parent), m_AddComponentButton(new QPushButton) {
	auto main_layout = new QVBoxLayout(this);
	main_layout->setContentsMargins(0, 0, 0, 0);
	main_layout->setSpacing(0);
	setLayout(main_layout);
	m_AddComponentButton->setText("+");
	m_AddComponentButton->setSizePolicy(QSizePolicy::Policy::Minimum, QSizePolicy::Policy::Minimum);
	setContextMenuPolicy(Qt::ActionsContextMenu);
	connect(m_AddComponentButton, &QPushButton::pressed, this, [this]() { show_add_component_menu(); });
}

SQEntityInspector::~SQEntityInspector() {}

result<> SQEntityInspector::set_entity(SEntity *entity) {
	m_CurrentEntity = entity;
	clear_layout();
	if (!entity) {
		return make_error("Entity given is null.");
	}
	QTreeWidget *component_tree = new QTreeWidget(this);
	component_tree->setColumnCount(2);
	QStringList headers;
	headers << QStringLiteral("Component") << QStringLiteral("Value");
	component_tree->setHeaderLabels(headers);
	component_tree->header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
	component_tree->header()->setSectionResizeMode(1, QHeaderView::Stretch);
	component_tree->setRootIsDecorated(false);
	component_tree->setIndentation(12);
	component_tree->setAllColumnsShowFocus(true);
	component_tree->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	QTreeWidgetItem *name_tree = entity->name_component().create_tree_widget_item();
	component_tree->addTopLevelItem(name_tree);
	entity->name_component().populate_tree_widget(component_tree, name_tree);
	QTreeWidgetItem *transform_tree = entity->transform().create_tree_widget_item();
	component_tree->addTopLevelItem(transform_tree);
	entity->transform().populate_tree_widget(component_tree, transform_tree);
	for (auto &&comp : entity->components()) {
		QTreeWidgetItem *component_item = comp->create_tree_widget_item();
		component_tree->addTopLevelItem(component_item);
		comp->populate_tree_widget(component_tree, component_item);
	}
	layout()->addWidget(component_tree);
	layout()->addWidget(m_AddComponentButton);
	component_tree->expandAll();
	return result<>::success;
}

void SQEntityInspector::set_entities(const QVector<SEntity *> &entities) {
	SEntity *entity = nullptr;
	if (entities.size() > 0) {
		entity = entities.first();
	}
	set_entity(entity);
}

void SQEntityInspector::show_add_component_menu() {
	if (!m_CurrentEntity)
		return;
	QMenu menu(this);
	menu.addAction("Spritebook", [=]() {
		std::unique_ptr<SComponent> comp = SComponent::factory(EComponentType::Spritebook);
		m_CurrentEntity->add_component(std::move(comp));
		set_entity(m_CurrentEntity);
	});
	menu.exec(QCursor::pos());
}

void SQEntityInspector::clear_layout() {
	if (QLayout *lyt = layout()) {
		QLayoutItem *item;
		while ((item = lyt->takeAt(0)) != nullptr) {
			// Remove widget from the layout without deleting it
			if (QWidget *w = item->widget()) {
				w->setParent(nullptr);
			}
			delete item; // only delete the layout item wrapper
		}
	}
}
