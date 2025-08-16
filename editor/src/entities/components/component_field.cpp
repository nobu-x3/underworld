#include "component_field.h"
#include "../../editor_file_system.h"
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QLineEdit>
#include <qcombobox.h>

SQComponentField::SQComponentField(QVariant init_value, bool is_readonly, QWidget *parent) : QWidget(parent), m_Data(std::move(init_value)), m_IsReadonly(is_readonly) {
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
}

void SQComponentField::set_value(QVariant data) {
	if (!m_IsReadonly) {
		m_Data = data;
		emit value_changed(m_Data);
	}
}

SQIntField::SQIntField(bool is_readonly, quint64 min, quint64 max, int step, QVariant init_value, QWidget *parent)
	: SQComponentField(init_value, is_readonly, parent), m_Spin(new QSpinBox) {
	QHBoxLayout *layout = new QHBoxLayout;
	m_Spin->setDisabled(is_readonly);
	m_Spin->setMinimum(min);
	m_Spin->setMaximum(max);
	m_Spin->setSingleStep(step);
	m_Spin->setValue(init_value.toInt());
	connect(m_Spin, &QSpinBox::valueChanged, this, &SQIntField::on_value_changed);
	layout->addWidget(m_Spin);
	setLayout(layout);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
}
void SQIntField::serialize(QDataStream &data_stream) const { data_stream << m_Data.toInt(); }

void SQIntField::deserialize(QDataStream &data_stream) {
	int val;
	data_stream >> val;
	set_value(val);
	m_Spin->setValue(val);
}

void SQIntField::on_value_changed(int val) { set_value(val); }

SQFloatField::SQFloatField(bool readonly, double minimum, double maximum, double step, QVariant init_value, QWidget *parent)
	: SQComponentField(init_value, readonly, parent), m_Spin(new QDoubleSpinBox) {
	QHBoxLayout *layout = new QHBoxLayout;
	m_Spin->setDisabled(is_readonly());
	m_Spin->setMinimum(minimum);
	m_Spin->setMaximum(maximum);
	m_Spin->setSingleStep(step);
	m_Spin->setValue(init_value.toDouble());
	connect(m_Spin, &QDoubleSpinBox::valueChanged, this, &SQFloatField::on_value_changed);
	layout->addWidget(m_Spin);
	setLayout(layout);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
}

void SQFloatField::on_value_changed(double val) { set_value(val); }

void SQFloatField::serialize(QDataStream &data_stream) const { data_stream << m_Data.toFloat(); }

void SQFloatField::deserialize(QDataStream &data_stream) {
	float val;
	data_stream >> val;
	set_value(val);
	m_Spin->setValue(val);
}

SQVector2Field::SQVector2Field(bool readonly, double step, QVariant init_value, double min, double max, QWidget *parent)
	: SQComponentField(init_value, readonly, parent), m_XSpin(new QDoubleSpinBox), m_YSpin(new QDoubleSpinBox) {
	QHBoxLayout *layout = new QHBoxLayout;
	m_XSpin->setDisabled(is_readonly());
	m_XSpin->setSingleStep(step);
	m_XSpin->setMinimum(min);
	m_XSpin->setMaximum(max);
	connect(m_XSpin, &QDoubleSpinBox::valueChanged, this, &SQVector2Field::on_value_changed_x);
	layout->addWidget(m_XSpin);
	m_YSpin->setDisabled(is_readonly());
	m_YSpin->setSingleStep(step);
	m_YSpin->setMinimum(min);
	m_YSpin->setMaximum(max);
	connect(m_YSpin, &QDoubleSpinBox::valueChanged, this, &SQVector2Field::on_value_changed_y);
	layout->addWidget(m_YSpin);
	setLayout(layout);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	m_XSpin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	m_YSpin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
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
	m_XSpin->setValue(x);
	m_YSpin->setValue(y);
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

SQVector3Field::SQVector3Field(bool readonly, double step, QVariant init_value)
	: SQComponentField(init_value, readonly), m_XSpin(new QDoubleSpinBox), m_YSpin(new QDoubleSpinBox), m_ZSpin(new QDoubleSpinBox(this)) {
	QHBoxLayout *layout = new QHBoxLayout;
	QDoubleSpinBox *m_XSpin = new QDoubleSpinBox;
	m_XSpin->setDisabled(is_readonly());
	m_XSpin->setSingleStep(step);
	connect(m_XSpin, &QDoubleSpinBox::valueChanged, this, &SQVector3Field::on_value_changed_x);
	layout->addWidget(m_XSpin);
	QDoubleSpinBox *m_YSpin = new QDoubleSpinBox;
	m_YSpin->setDisabled(is_readonly());
	m_YSpin->setSingleStep(step);
	connect(m_YSpin, &QDoubleSpinBox::valueChanged, this, &SQVector3Field::on_value_changed_y);
	layout->addWidget(m_YSpin);
	QDoubleSpinBox *m_ZSpin = new QDoubleSpinBox;
	m_ZSpin->setDisabled(is_readonly());
	m_ZSpin->setSingleStep(step);
	connect(m_ZSpin, &QDoubleSpinBox::valueChanged, this, &SQVector3Field::on_value_changed_z);
	layout->addWidget(m_ZSpin);
	setLayout(layout);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	m_XSpin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	m_YSpin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
	m_ZSpin->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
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
	m_XSpin->setValue(x);
	m_YSpin->setValue(y);
	m_ZSpin->setValue(z);
}

SQStringEdit::SQStringEdit(bool is_readonly, QVariant init_value, QWidget *parent) : SQComponentField(init_value, is_readonly, parent), m_LineEdit(new QLineEdit) {
	m_LineEdit->setReadOnly(is_readonly);
	auto layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	connect(m_LineEdit, &QLineEdit::textChanged, this, &SQStringEdit::on_value_changed);
	layout->addWidget(m_LineEdit);
	setLayout(layout);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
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
	// This is dumb but I don't know how to do it otherwise. I'm getting garbage if I'm passing buf.data() to value constructor without size.
	QVector<QChar> qchar_arr{};
	qchar_arr.reserve(size);
	for (char c : buf) {
		qchar_arr.push_back(c);
	}
	QString value{qchar_arr.data(), static_cast<qsizetype>(size)};
	set_value(value);
	m_LineEdit->setText(value);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void SQStringEdit::on_value_changed(const QString &val) { set_value(val); }

SQDropdownField::SQDropdownField(QAbstractItemModel *model, SerializationMode mode, bool is_readonly, QVariant init_value, QWidget *parent)
	: SQComponentField(init_value, is_readonly, parent), m_ComboBox(new QComboBox), m_SerializationMode(mode) {
	m_ComboBox->setModel(model);
	if (init_value.isValid() && !init_value.toString().isEmpty()) {
		int idx = m_ComboBox->findText(init_value.toString());
		if (idx >= 0)
			m_ComboBox->setCurrentIndex(idx);
	}
	set_value(init_value);
	m_ComboBox->setEnabled(!is_readonly);
	auto layout = new QHBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(6);
	connect(m_ComboBox, &QComboBox::currentTextChanged, this, &SQDropdownField::on_value_changed);
	layout->addWidget(m_ComboBox);
	setLayout(layout);
}

void SQDropdownField::serialize(QDataStream &data_stream) const {
	QString val = get_value().toString();
	switch (m_SerializationMode) {
	case SerializationMode::BasePath:
		val = get_base_path_from_name(val);
		break;
	case SerializationMode::FullPath:
		val = get_abs_path_from_base(get_base_path_from_name(val));
		break;
	case SerializationMode::Raw:
		break;
	}
	data_stream << static_cast<quint64>(val.size());
	data_stream.writeRawData(val.toUtf8().data(), val.toUtf8().size());
}

void SQDropdownField::deserialize(QDataStream &data_stream) {
	quint64 size;
	data_stream >> size;
	QVector<char> buf;
	buf.resize(size);
	data_stream.readRawData(buf.data(), size);
	// This is dumb but I don't know how to do it otherwise. I'm getting garbage if I'm passing buf.data() to value constructor without size.
	QVector<QChar> qchar_arr{};
	qchar_arr.reserve(size);
	for (char c : buf) {
		qchar_arr.push_back(c);
	}
	QString value{qchar_arr.data(), static_cast<qsizetype>(size)};
	switch (m_SerializationMode) {
	case SerializationMode::BasePath:
	case SerializationMode::FullPath:
		value = get_asset_name(value);
		break;
	case SerializationMode::Raw:
		break;
	}
	set_value(value);
	int index = m_ComboBox->findData(value, Qt::DisplayRole);
	m_ComboBox->setCurrentIndex(index);
	setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void SQDropdownField::on_value_changed(const QString &val) { set_value(val); }
