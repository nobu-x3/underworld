#pragma once

#include <QVariant>
#include <QVector3D>
#include <QWidget>

class QLineEdit;
class QSpinBox;
class QDoubleSpinBox;
class QComboBox;
class QAbstractItemModel;

class SQComponentField : public QWidget {
	Q_OBJECT
  public:
	explicit SQComponentField(QVariant init_value, bool is_readonly = false, QWidget *parent = nullptr);
	virtual void serialize(QDataStream &data_stream) const = 0;
	virtual void deserialize(QDataStream &data_stream) = 0;
	inline void set_readonly(bool is_ro) { m_IsReadonly = is_ro; }
	inline bool is_readonly() const { return m_IsReadonly; }
	virtual void set_value(QVariant);
	inline virtual QVariant get_value() const {
		if (!m_Data.isValid() || m_Data.isNull())
			return QVariant();
		return m_Data;
	}
  signals:
	emit void value_changed(QVariant);

  protected:
	bool m_IsReadonly;
	QVariant m_Data;
};

class SQIntField : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQIntField(bool is_readonly = false, quint64 minimum = -100, quint64 max = 100, int step = 1, QVariant init_value = 1, QWidget *parent = nullptr);
	void serialize(QDataStream &data_stream) const override;
	void deserialize(QDataStream &data_stream) override;

  private slots:
	void on_value_changed(int val);

  private:
	QSpinBox *m_Spin;
};

class SQFloatField : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQFloatField(bool is_readonly = false, double minimum = 0.f, double maximum = 100.f, double step = 0.5f, QVariant init_value = 0.f, QWidget *parent = nullptr);
	void serialize(QDataStream &data_stream) const override;
	void deserialize(QDataStream &data_stream) override;

  private slots:
	void on_value_changed(double val);

  private:
	QDoubleSpinBox *m_Spin;
};

class SQVector2Field : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQVector2Field(bool is_readonly = false, double step = 0.5f, QVariant init_value = QVector2D(0.5f, 0.5f), double min = -1e9, double max = 1e9,
							QWidget *parent = nullptr);
	void serialize(QDataStream &data_stream) const override;
	void deserialize(QDataStream &data_stream) override;

  private slots:
	void on_value_changed_x(double val);
	void on_value_changed_y(double val);

  private:
	QDoubleSpinBox *m_XSpin;
	QDoubleSpinBox *m_YSpin;
};

class SQVector3Field : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQVector3Field(bool is_readonly = false, double step = 0.5f, QVariant init_value = QVector3D(0.f, 0.f, 0.f));
	void serialize(QDataStream &data_stream) const override;
	void deserialize(QDataStream &data_stream) override;

  private slots:
	void on_value_changed_x(double val);
	void on_value_changed_y(double val);
	void on_value_changed_z(double val);

  private:
	QDoubleSpinBox *m_XSpin;
	QDoubleSpinBox *m_YSpin;
	QDoubleSpinBox *m_ZSpin;
};

class SQStringEdit : public SQComponentField {
	Q_OBJECT
  public:
	explicit SQStringEdit(bool is_readonly = false, QVariant init_value = QString(""), QWidget *parent = nullptr);
	void serialize(QDataStream &data_stream) const override;
	void deserialize(QDataStream &data_stream) override;

  private slots:
	void on_value_changed(const QString &val);

  private:
	QLineEdit *m_LineEdit;
};

class SQDropdownField : public SQComponentField {
	Q_OBJECT
  public:
	enum class SerializationMode { BasePath, FullPath, Raw };
	explicit SQDropdownField(QAbstractItemModel *model, SerializationMode serialization_mode = SerializationMode::Raw, bool is_readonly = false, QVariant init_value = QString(""),
							 QWidget *parent = nullptr);
	void serialize(QDataStream &data_stream) const override;
	void deserialize(QDataStream &data_stream) override;

  private slots:
	void on_value_changed(const QString &val);

  private:
	QComboBox *m_ComboBox;
	SerializationMode m_SerializationMode;
};
