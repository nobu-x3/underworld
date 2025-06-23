#pragma once

#include <QWidget>

class QDoubleSpinBox;
class QHBoxLayout;

class SQLevelDrawer : public QWidget {
	Q_OBJECT
  public:
	explicit SQLevelDrawer(QWidget *parent = nullptr);
	~SQLevelDrawer();

  protected:
	void wheelEvent(QWheelEvent *event) override;
	void paintEvent(QPaintEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	QPoint get_drawing_position() const;
	void update_display();
	QPointF widget_to_image(const QPoint &widgetPos) const;

  private slots:
	inline void zoom_in() { zoom(1.25f); }
	inline void zoom_out() { zoom(0.8f); }

	void reset_view();
	void set_rotation(double degrees);
	void set_zoom(double factor);

  private:
	void setup_ui();
	void zoom(double factor);

  signals:
	void view_changed(double scale);

  private:
	QDoubleSpinBox *m_ZoomSpin;
	QHBoxLayout *m_ControlsLayout;

  protected:
	QPixmap m_Original;
	QPixmap m_Display;
	QPoint m_PanOffset;
	QPoint m_LastPanPos;
	double m_Scale;
	bool m_IsPanning;
};
