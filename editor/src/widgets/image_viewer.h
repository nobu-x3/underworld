#pragma once

#include <QPixmap>
#include <QPoint>
#include <QWidget>

class QWheelEvent;
class QPaintEvent;
class QDoubleSpinBox;
class QHBoxLayout;
class QMouseEvent;

class SQImageViewer : public QWidget {
	Q_OBJECT
  public:
	explicit SQImageViewer(QWidget *parent = nullptr);
	~SQImageViewer();
	void set_pixmap(const QPixmap &pm, bool should_reset = true);
	inline QHBoxLayout *get_controls_layout() const { return m_ControlsLayout; }

  protected:
	virtual void wheelEvent(QWheelEvent *event) override;
	virtual void paintEvent(QPaintEvent *event) override;
	virtual void mousePressEvent(QMouseEvent *event) override;
	virtual void mouseReleaseEvent(QMouseEvent *event) override;
	virtual void mouseMoveEvent(QMouseEvent *event) override;
	QPoint get_drawing_position() const;
	void update_display();
	QPointF widget_to_image(const QPoint &widgetPos) const;

  private slots:
	inline void zoom_in() { zoom(1.25f); }
	inline void zoom_out() { zoom(0.8f); }
	inline void rotate_left() { rotate(-15.f); }
	inline void rotate_right() { rotate(15.f); }

	void reset_view();
	void set_rotation(double degrees);
	void set_zoom(double factor);

  private:
	void setup_ui();
	void zoom(double factor);
	void rotate(double degrees);

  signals:
	void view_changed(double rotation, double scale);

  private:
	QDoubleSpinBox *m_ZoomSpin;
	QDoubleSpinBox *m_RotationSpin;
	QHBoxLayout *m_ControlsLayout;

  protected:
	QPixmap m_Original;
	QPixmap m_Display;
	QPoint m_PanOffset;
	QPoint m_LastPanPos;
	double m_Rotation;
	double m_Scale;
	bool m_IsPanning;
};
