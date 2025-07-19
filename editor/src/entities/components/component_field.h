#pragma once

#include <QVariant>
#include <QVector3D>
#include <QWidget>

class SQComponentField : public QWidget {
	Q_OBJECT
  public:
	explicit SQComponentField(QVariant init_value, bool is_readonly = false, QWidget *parent = nullptr);
	inline void set_readonly(bool is_ro) { m_IsReadonly = is_ro; }
	inline bool is_readonly() const { return m_IsReadonly; }
	virtual void set_value(QVariant);
	inline virtual QVariant get_value() const { return m_Data; }
  signals:
	emit void value_changed(QVariant);

  private:
	bool m_IsReadonly;
	QVariant m_Data;
};

class SQFloatField : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQFloatField(bool is_readonly = false, double minimum = 0.f, double maximum = 100.f, double step = 0.5f, QVariant init_value = 0.f,
						 QWidget *parent = nullptr);
  private slots:
	void on_value_changed(double val);
};

class SQVector2Field : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQVector2Field(bool is_readonly = false, double step = 0.5f, QVariant init_value = QVector2D(0.5f, 0.5f));
  private slots:
	void on_value_changed_x(double val);
	void on_value_changed_y(double val);
};

class SQVector3Field : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQVector3Field(bool is_readonly = false, double step = 0.5f, QVariant init_value = QVector3D(0.f, 0.f, 0.f));

  private slots:
	void on_value_changed_x(double val);
	void on_value_changed_y(double val);
	void on_value_changed_z(double val);
};