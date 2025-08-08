#include "entity_inspector.h"
#include "components/transform_component.h"
#include <QLabel>
#include <QVBoxLayout>

SQEntityInspector::SQEntityInspector(QWidget *parent) : QWidget(parent) { setLayout(new QVBoxLayout); }

SQEntityInspector::~SQEntityInspector() {}

result<> SQEntityInspector::set_entity(SEntity *entity) {
	clear_layout();
	if (!entity) {
		return make_error("Entity given is null.");
	}
	QVBoxLayout *inspector_layout = static_cast<QVBoxLayout *>(layout());
	inspector_layout->addLayout(entity->transform().layout());
	return result<>::success;
}

void SQEntityInspector::clear_layout() {
	QLayoutItem *item = nullptr;
	while ((item = layout()->takeAt(0)) != nullptr) {
		if (item->layout()) {
			item->layout()->setParent(nullptr);
		}
		delete item;
	}
}
