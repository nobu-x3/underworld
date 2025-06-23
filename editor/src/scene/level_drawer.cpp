#include "level_drawer.h"

#include <QWheelEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPushButton>
#include <QDoubleSpinBox>
#include <QHBoxLayout>

SQLevelDrawer::SQLevelDrawer(QWidget *parent) : QWidget(parent), m_Scale(1.f), m_IsPanning(false) { setup_ui(); }

SQLevelDrawer::~SQLevelDrawer() {}

// void SQLevelDrawer::set_pixmap(const QPixmap &pm, bool should_reset) {
// 	m_Display = pm;
// 	if (should_reset) {
// 		m_Scale = 1.f;
// 		m_PanOffset = {0, 0};
// 	}
// 	update_display();
// }

void SQLevelDrawer::wheelEvent(QWheelEvent *event) {
	double zoomFactor = 1.1;
	if (event->angleDelta().y() < 0) {
		zoomFactor = 1.0 / zoomFactor;
	}
	zoom(zoomFactor);
	event->accept();
}

void SQLevelDrawer::paintEvent(QPaintEvent *event) {
	QPainter painter{this};
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	QPoint drawing_pos = get_drawing_position();
	painter.drawPixmap(drawing_pos, m_Display);
}

void SQLevelDrawer::mousePressEvent(QMouseEvent *event) {
	if (event->button() == Qt::LeftButton) {
		m_IsPanning = true;
		m_LastPanPos = event->pos();
		setCursor(Qt::ClosedHandCursor);
	}
	QWidget::mousePressEvent(event);
}

void SQLevelDrawer::mouseReleaseEvent(QMouseEvent *event) {
	if (event->button() == Qt::LeftButton) {
		m_IsPanning = false;
		setCursor(Qt::ArrowCursor);
	}
	QWidget::mouseReleaseEvent(event);
}

void SQLevelDrawer::mouseMoveEvent(QMouseEvent *event) {
	if (m_IsPanning) {
		QPoint delta = event->pos() - m_LastPanPos;
		m_LastPanPos = event->pos();
		m_PanOffset += delta;
		update();
	}
	QWidget::mouseMoveEvent(event);
}

void SQLevelDrawer::reset_view() {
	m_Scale = 1.0;
	m_ZoomSpin->setValue(m_Scale);
	update_display();
}

void SQLevelDrawer::set_zoom(double factor) {
	m_Scale = factor;
	update_display();
}

void SQLevelDrawer::setup_ui() {
	QPushButton *zoom_in_btn = new QPushButton("+", this);
	QPushButton *zoom_out_btn = new QPushButton("-", this);
	QPushButton *reset_btn = new QPushButton("Reset", this);
	QPushButton *rot_left_btn = new QPushButton("↺", this);
	QPushButton *rot_right_btn = new QPushButton("↻", this);
	m_ZoomSpin = new QDoubleSpinBox(this);
	m_ZoomSpin->setRange(0.1f, 10.0f);
	m_ZoomSpin->setSingleStep(0.1f);
	m_ZoomSpin->setValue(1.0f);
	m_ZoomSpin->setPrefix("Zoom: ");
	m_ZoomSpin->setSuffix("x");
	connect(zoom_in_btn, &QPushButton::clicked, this, &SQLevelDrawer::zoom_in);
	connect(zoom_out_btn, &QPushButton::clicked, this, &SQLevelDrawer::zoom_out);
	connect(reset_btn, &QPushButton::clicked, this, &SQLevelDrawer::reset_view);
	connect(m_ZoomSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SQLevelDrawer::set_zoom);
	m_ControlsLayout = new QHBoxLayout;
	m_ControlsLayout->addWidget(zoom_in_btn);
	m_ControlsLayout->addWidget(zoom_out_btn);
	m_ControlsLayout->addWidget(m_ZoomSpin);
	m_ControlsLayout->addWidget(rot_left_btn);
	m_ControlsLayout->addWidget(rot_right_btn);
	m_ControlsLayout->addWidget(reset_btn);
}

void SQLevelDrawer::zoom(double factor) {
	m_Scale *= factor;
	m_Scale = qBound(0.1, m_Scale, 10.0);
	m_ZoomSpin->setValue(m_Scale);
	update_display();
}

void SQLevelDrawer::update_display() {
	if (m_Original.isNull())
		return;
	QTransform transform{};
	transform.scale(m_Scale, m_Scale);
	m_Display = m_Original.transformed(transform, Qt::SmoothTransformation);
	update();
	emit view_changed(m_Scale);
}

QPoint SQLevelDrawer::get_drawing_position() const {
	QPoint center_offset = rect().center() - m_Display.rect().center();
	return center_offset + m_PanOffset;
}

QPointF SQLevelDrawer::widget_to_image(const QPoint &widgetPos) const {
	QPoint drawingPos = get_drawing_position();
	QPointF imagePos = widgetPos - drawingPos;
	imagePos /= m_Scale; // Adjust for zoom
	return imagePos;
}
