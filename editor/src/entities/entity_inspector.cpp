#include "entity_inspector.h"
#include "components/component_field.h"
#include <QGridLayout>
#include <QLabel>

SQEntityInspector::SQEntityInspector(QWidget *parent) : QWidget(parent) {
	QGridLayout *layout = new QGridLayout;
	QLabel *float_label = new QLabel("Float Field");
	QLabel *vec2_label = new QLabel("Vec2 Field");
	QLabel *vec3_label = new QLabel("Vec3 Field");
	SQFloatField *float_field = new SQFloatField(false);
	SQVector2Field *vec2_field = new SQVector2Field(false);
	SQVector3Field *vec3_field = new SQVector3Field(false);
	layout->addWidget(float_label, 0, 0);
	layout->addWidget(vec2_label, 1, 0);
	layout->addWidget(vec3_label, 2, 0);
	layout->addWidget(float_field, 0, 1);
	layout->addWidget(vec2_field, 1, 1);
	layout->addWidget(vec3_field, 2, 1);
	setLayout(layout);
}

SQEntityInspector::~SQEntityInspector() {}