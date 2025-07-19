#include "component_field.h"
#include <QDoubleSpinBox>
#include <QHBoxLayout>

SQComponentField::SQComponentField(QVariant init_value, bool is_readonly, QWidget *parent) : QWidget(parent), m_Data(init_value), m_IsReadonly(is_readonly) {}

void SQComponentField::set_value(QVariant data) {
	if (!m_IsReadonly) {
		m_Data = data;
		emit value_changed(m_Data);
	}
}

SQFloatField::SQFloatField(bool readonly, double minimum, double maximum, double step, QVariant init_value, QWidget *parent) : SQComponentField(init_value, readonly, parent) {
	QHBoxLayout *layout = new QHBoxLayout;
	QDoubleSpinBox *spinbox = new QDoubleSpinBox;
	spinbox->setDisabled(is_readonly());
	spinbox->setMinimum(minimum);
	spinbox->setMaximum(maximum);
	spinbox->setSingleStep(step);
	connect(spinbox, &QDoubleSpinBox::valueChanged, this, &SQFloatField::on_value_changed);
	layout->addWidget(spinbox);
	setLayout(layout);
}

void SQFloatField::on_value_changed(double val) { set_value(val); }

SQVector2Field::SQVector2Field(bool readonly, double step, QVariant init_value) : SQComponentField(init_value, readonly) {
	QHBoxLayout *layout = new QHBoxLayout;
	QDoubleSpinBox *spinbox_x = new QDoubleSpinBox;
	spinbox_x->setDisabled(is_readonly());
	spinbox_x->setSingleStep(step);
	connect(spinbox_x, &QDoubleSpinBox::valueChanged, this, &SQVector2Field::on_value_changed_x);
	layout->addWidget(spinbox_x);
	QDoubleSpinBox *spinbox_y = new QDoubleSpinBox;
	spinbox_y->setDisabled(is_readonly());
	spinbox_y->setSingleStep(step);
	connect(spinbox_y, &QDoubleSpinBox::valueChanged, this, &SQVector2Field::on_value_changed_y);
	layout->addWidget(spinbox_y);
	setLayout(layout);
}

void SQVector2Field::on_value_changed_x(double val) {
	QVector2D value = get_value().value<QVector2D>();
	value.setX(val);
	set_value(value);
}

void SQVector2Field::on_value_changed_y(double val) {
	QVector2D value = get_value().value<QVector2D>();
	value.setY(val);
	set_value(value);
}

SQVector3Field::SQVector3Field(bool readonly, double step, QVariant init_value) : SQComponentField(init_value, readonly) {
	QHBoxLayout *layout = new QHBoxLayout;
	QDoubleSpinBox *spinbox_x = new QDoubleSpinBox;
	spinbox_x->setDisabled(is_readonly());
	spinbox_x->setSingleStep(step);
	connect(spinbox_x, &QDoubleSpinBox::valueChanged, this, &SQVector3Field::on_value_changed_x);
	layout->addWidget(spinbox_x);
	QDoubleSpinBox *spinbox_y = new QDoubleSpinBox;
	spinbox_y->setDisabled(is_readonly());
	spinbox_y->setSingleStep(step);
	connect(spinbox_y, &QDoubleSpinBox::valueChanged, this, &SQVector3Field::on_value_changed_y);
	layout->addWidget(spinbox_y);
	QDoubleSpinBox *spinbox_z = new QDoubleSpinBox;
	spinbox_z->setDisabled(is_readonly());
	spinbox_z->setSingleStep(step);
	connect(spinbox_z, &QDoubleSpinBox::valueChanged, this, &SQVector3Field::on_value_changed_z);
	layout->addWidget(spinbox_z);
	setLayout(layout);
}

void SQVector3Field::on_value_changed_x(double val) {
	QVector3D value = get_value().value<QVector3D>();
	value.setX(val);
	set_value(value);
}

void SQVector3Field::on_value_changed_y(double val) {
	QVector3D value = get_value().value<QVector3D>();
	value.setY(val);
	set_value(value);
}

void SQVector3Field::on_value_changed_z(double val) {
	QVector3D value = get_value().value<QVector3D>();
	value.setZ(val);
	set_value(value);
}