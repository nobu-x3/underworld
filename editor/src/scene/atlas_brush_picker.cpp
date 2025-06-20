#include "atlas_brush_picker.h"
#include "../assets/atlas_editor_manager.h"
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>

constexpr QRgb INACTIVE_TEXTURE_BORDER_COLOR = qRgb(53, 132, 47);
constexpr QRgb ACTIVE_TEXTURE_BORDER_COLOR = qRgb(19, 252, 2);
constexpr int THICKNESS = 1;

SQAtlasBrushPicker::SQAtlasBrushPicker(QWidget *parent) : SQImageViewer(parent), m_CurrentlySelectedImageIndex(-1) { setLayout(get_controls_layout()); }

SQAtlasBrushPicker::~SQAtlasBrushPicker() {}

void SQAtlasBrushPicker::set_atlas(SAtlas *atlas) {
	m_CurrentAtlas = atlas;
	if (!m_CurrentAtlas)
		return;
	QImage display_image = atlas->atlas.toImage();
	for (int i = 0; i < m_CurrentAtlas->images.size(); ++i) {
		const QImage &img = m_CurrentAtlas->images[i];
		const QRect &rect = m_CurrentAtlas->meta.subtexture_rects[i];
		// top & bottom
		for (int x = rect.x(); x <= rect.x() + rect.width(); ++x) {
			for (int t = 0; t < THICKNESS; ++t) {
				QPoint top_pt{x - 1, rect.y() - t - 1};
				QPoint bot_pt{x - 1, rect.y() + rect.height() + t};
				display_image.setPixel(top_pt, INACTIVE_TEXTURE_BORDER_COLOR);
				display_image.setPixel(bot_pt, INACTIVE_TEXTURE_BORDER_COLOR);
			}
		}
		// left & right
		for (int y = rect.y(); y <= rect.y() + rect.height(); ++y) {
            for(int t = 0; t < THICKNESS; ++t) {
                QPoint left_pt{rect.x() - t - 1, y};
                QPoint right_pt{rect.x() + rect.width() + t, y};
                display_image.setPixel(left_pt, INACTIVE_TEXTURE_BORDER_COLOR);
                display_image.setPixel(right_pt, INACTIVE_TEXTURE_BORDER_COLOR);
            }
		}
	}
	set_pixmap(QPixmap::fromImage(display_image));
}

void SQAtlasBrushPicker::paintEvent(QPaintEvent *event) {
	QPainter painter{this};
	painter.setRenderHint(QPainter::SmoothPixmapTransform);
	QPoint drawing_pos = get_drawing_position();
	painter.drawPixmap(drawing_pos, m_Display);
}

void SQAtlasBrushPicker::mousePressEvent(QMouseEvent *event) {
	if (event->button() == Qt::RightButton) {
		m_IsPanning = true;
		m_LastPanPos = event->pos();
		setCursor(Qt::ClosedHandCursor);
	}
	QWidget::mousePressEvent(event);
}

void SQAtlasBrushPicker::mouseReleaseEvent(QMouseEvent *event) {
	if (event->button() == Qt::RightButton) {
		m_IsPanning = false;
		setCursor(Qt::ArrowCursor);
	}
	QWidget::mouseReleaseEvent(event);
}
