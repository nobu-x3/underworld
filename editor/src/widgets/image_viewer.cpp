#include "image_viewer.h"
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPushButton>
#include <QWheelEvent>
#include <qnamespace.h>

SQImageViewer::SQImageViewer(QWidget *parent) : QWidget(parent), m_Rotation(0.f), m_Scale(1.f), m_IsPanning(false) { setup_ui(); }

SQImageViewer::~SQImageViewer() {}

void SQImageViewer::set_pixmap(const QPixmap &pm, bool should_reset) {
	m_Original = pm;
	m_Display = pm;
	if (should_reset) {
		m_Rotation = 0.f;
		m_Scale = 1.f;
		m_PanOffset = {0, 0};
	}
	update_display();
}

void SQImageViewer::wheelEvent(QWheelEvent *event) {
	double zoomFactor = 1.1;
	if (event->angleDelta().y() < 0) {
		zoomFactor = 1.0 / zoomFactor;
	}
	zoom(zoomFactor);
	event->accept();
}

void SQImageViewer::paintEvent(QPaintEvent *event) {
	QPainter painter{this};
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	QPoint drawing_pos = get_drawing_position();
	painter.drawPixmap(drawing_pos, m_Display);
}

void SQImageViewer::mousePressEvent(QMouseEvent *event) {
	if (event->button() == Qt::LeftButton) {
		m_IsPanning = true;
		m_LastPanPos = event->pos();
		setCursor(Qt::ClosedHandCursor);
	}
	QWidget::mousePressEvent(event);
}

void SQImageViewer::mouseReleaseEvent(QMouseEvent *event) {
	if (event->button() == Qt::LeftButton) {
		m_IsPanning = false;
		setCursor(Qt::ArrowCursor);
	}
	QWidget::mouseReleaseEvent(event);
}

void SQImageViewer::mouseMoveEvent(QMouseEvent *event) {
	if (m_IsPanning) {
		QPoint delta = event->pos() - m_LastPanPos;
		m_LastPanPos = event->pos();
		m_PanOffset += delta;
		update();
	}
	QWidget::mouseMoveEvent(event);
}

void SQImageViewer::reset_view() {
	m_Rotation = 0.0;
	m_RotationSpin->setValue(m_Rotation);
	m_Scale = 1.0;
	m_ZoomSpin->setValue(m_Scale);
	update_display();
}

void SQImageViewer::set_rotation(double degrees) {
	m_Rotation = degrees;
	update_display();
}

void SQImageViewer::set_zoom(double factor) {
	m_Scale = factor;
	update_display();
}

void SQImageViewer::setup_ui() {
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
	m_RotationSpin = new QDoubleSpinBox(this);
	m_RotationSpin->setRange(-360.f, 360.f);
	m_RotationSpin->setSingleStep(15.f);
	m_RotationSpin->setValue(0.f);
	m_RotationSpin->setPrefix("Rotate: ");
	m_RotationSpin->setSuffix("°");
	connect(zoom_in_btn, &QPushButton::clicked, this, &SQImageViewer::zoom_in);
	connect(zoom_out_btn, &QPushButton::clicked, this, &SQImageViewer::zoom_out);
	connect(reset_btn, &QPushButton::clicked, this, &SQImageViewer::reset_view);
	connect(rot_left_btn, &QPushButton::clicked, this, &SQImageViewer::rotate_left);
	connect(rot_right_btn, &QPushButton::clicked, this, &SQImageViewer::rotate_right);
	connect(m_ZoomSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SQImageViewer::set_zoom);
	connect(m_RotationSpin, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, &SQImageViewer::set_rotation);
	m_ControlsLayout = new QHBoxLayout;
	m_ControlsLayout->addWidget(zoom_in_btn);
	m_ControlsLayout->addWidget(zoom_out_btn);
	m_ControlsLayout->addWidget(m_ZoomSpin);
	m_ControlsLayout->addWidget(rot_left_btn);
	m_ControlsLayout->addWidget(rot_right_btn);
	m_ControlsLayout->addWidget(m_RotationSpin);
	m_ControlsLayout->addWidget(reset_btn);
}

void SQImageViewer::zoom(double factor) {
	m_Scale *= factor;
	m_Scale = qBound(0.1, m_Scale, 10.0);
	m_ZoomSpin->setValue(m_Scale);
	update_display();
}

void SQImageViewer::rotate(double degrees) {
	m_Rotation += degrees;
	m_Rotation = fmod(m_Rotation, 360.f);
	if (m_Rotation < 0)
		m_Rotation += 360.f;
	m_RotationSpin->setValue(m_Rotation);
	update_display();
}

void SQImageViewer::update_display() {
	if (m_Original.isNull())
		return;
	QTransform transform{};
	transform.scale(m_Scale, m_Scale);
	transform.rotate(m_Rotation);
	m_Display = m_Original.transformed(transform, Qt::SmoothTransformation);
	update();
	emit view_changed(m_Rotation, m_Scale);
}

QPoint SQImageViewer::get_drawing_position() const {
	QPoint center_offset = rect().center() - m_Display.rect().center();
	return center_offset + m_PanOffset;
}

QPointF SQImageViewer::widget_to_image(const QPoint &widgetPos) const {
	QPoint drawingPos = get_drawing_position();
	QPointF imagePos = widgetPos - drawingPos;
	imagePos /= m_Scale; // Adjust for zoom
	return imagePos;
}
