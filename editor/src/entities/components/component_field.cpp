#include "component_field.h"
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <qtypes.h>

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

void SQFloatField::serialize(QDataStream &data_stream) const { data_stream << m_Data.toFloat(); }

void SQFloatField::deserialize(QDataStream &data_stream) {
	float val;
	data_stream >> val;
	set_value(val);
}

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

void SQVector2Field::serialize(QDataStream &data_stream) const {
	QVector2D vec = get_value().value<QVector2D>();
	data_stream << vec.x();
	data_stream << vec.y();
}

void SQVector2Field::deserialize(QDataStream &data_stream) {
	float x, y;
	data_stream >> x;
	data_stream >> y;
	QVector2D vec{x, y};
	set_value(vec);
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

void SQVector3Field::serialize(QDataStream &data_stream) const {
	QVector3D vec = get_value().value<QVector3D>();
	data_stream << vec.x();
	data_stream << vec.y();
	data_stream << vec.z();
}

void SQVector3Field::deserialize(QDataStream &data_stream) {
	float x, y, z;
	data_stream >> x;
	data_stream >> y;
	data_stream >> z;
	QVector3D vec{x, y, z};
	set_value(vec);
}

SQStringEdit::SQStringEdit(bool is_readonly, QVariant init_value, QWidget *parent) : SQComponentField(init_value, is_readonly, parent) {
	QLineEdit *line_edit = new QLineEdit(this);
	line_edit->setReadOnly(is_readonly);
	connect(line_edit, &QLineEdit::textChanged, this, &SQStringEdit::on_value_changed);
}

void SQStringEdit::serialize(QDataStream &data_stream) const {
	QString val = get_value().toString();
	data_stream << static_cast<quint64>(val.size());
	data_stream.writeRawData(val.toUtf8().data(), val.size());
}

void SQStringEdit::deserialize(QDataStream &data_stream) {
	quint64 size;
	data_stream >> size;
	QVector<char> buf;
	buf.resize(size);
	data_stream.readRawData(buf.data(), size);
	QString value{buf.data()};
	set_value(value);
}

void SQStringEdit::on_value_changed(const QString &val) { set_value(val); }
