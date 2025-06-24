#include "level_drawer.h"

#include <QActionGroup>
#include <QApplication>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPainter>
#include <QPoint>
#include <QPushButton>
#include <QRect>
#include <QStyle>
#include <QToolBar>
#include <QWheelEvent>

#include "../assets/atlas_editor_manager.h"
#include "level_data.h"

constexpr int GRID_SIZE = 32;
constexpr double MIN_ZOOM = 0.1;
constexpr double MAX_ZOOM = 10.0;
constexpr double ZOOM_FACTOR = 1.1;

SQLevelDrawer::SQLevelDrawer(QWidget *parent) : QWidget(parent) {
	setMouseTracking(true);
	setFocusPolicy(Qt::StrongFocus);
	setup_ui();
}

SQLevelDrawer::~SQLevelDrawer() {}

void SQLevelDrawer::setup_ui() {
	m_ToolBar = new QToolBar("Tools", this);
	QAction *pan_action = new QAction(QApplication::style()->standardIcon(QStyle::SP_ArrowForward), "Pan", this);
	pan_action->setCheckable(true);
	pan_action->setChecked(true);
	QAction *draw_action = new QAction(QApplication::style()->standardIcon(QStyle::SP_FileDialogDetailedView), "Draw", this);
	draw_action->setCheckable(true);
	QAction *erase_action = new QAction(QApplication::style()->standardIcon(QStyle::SP_TrashIcon), "Erase", this);
	erase_action->setCheckable(true);
	QAction *zoomin_action = new QAction("Zoom In", this);
	QAction *zoomout_action = new QAction("Zoom Out", this);
	QAction *reset_action = new QAction("Reset View", this);
	connect(pan_action, &QAction::triggered, this, [this]() {
		m_ToolMode = Pan;
		setCursor(Qt::ArrowCursor);
		emit tool_changed(Pan);
	});
	connect(draw_action, &QAction::triggered, this, [this]() {
		m_ToolMode = Draw;
		setCursor(Qt::CrossCursor);
		emit tool_changed(Draw);
	});
	connect(erase_action, &QAction::triggered, this, [this]() {
		m_ToolMode = Erase;
		setCursor(Qt::ForbiddenCursor);
		emit tool_changed(Erase);
	});
	connect(zoomin_action, &QAction::triggered, this, &SQLevelDrawer::zoom_in);
	connect(zoomout_action, &QAction::triggered, this, &SQLevelDrawer::zoom_out);
	connect(reset_action, &QAction::triggered, this, &SQLevelDrawer::reset_view);
	m_ToolActions = new QActionGroup(this);
	m_ToolActions->addAction(pan_action);
	m_ToolActions->addAction(draw_action);
	m_ToolActions->addAction(erase_action);
	m_ToolBar->addAction(pan_action);
	m_ToolBar->addAction(draw_action);
	m_ToolBar->addAction(erase_action);
	m_ToolBar->addSeparator();
	m_ToolBar->addAction(zoomin_action);
	m_ToolBar->addAction(zoomout_action);
	m_ToolBar->addAction(reset_action);
}

void SQLevelDrawer::set_level_data(SLevelData *data) {
	m_LevelData = data;
	update();
}

void SQLevelDrawer::set_current_texture(const QString &atlas_meta_path, int texture_index) {
	m_CurrentAtlasMeta = atlas_meta_path;
	m_CurrentTextureIndex = texture_index;
	SAtlas *atlas = SEditorAtlasManager::instance().get_atlas(atlas_meta_path);
	if (atlas && texture_index >= 0 && texture_index < atlas->images.size()) {
		m_CurrentTexture = atlas->images[texture_index];
	} else {
		m_CurrentTexture = QImage();
	}
	update();
}

void SQLevelDrawer::zoom_in() {
	m_Zoom = qMin(MAX_ZOOM, m_Zoom * ZOOM_FACTOR);
	update();
}

void SQLevelDrawer::zoom_out() {
	m_Zoom = qMax(MIN_ZOOM, m_Zoom / ZOOM_FACTOR);
	update();
}

void SQLevelDrawer::reset_view() {
	m_Zoom = 1.0;
	m_PanOffset = QPoint(0, 0);
	update();
}

void SQLevelDrawer::paintEvent(QPaintEvent *event) {
	QPainter painter(this);
	painter.fillRect(rect(), QColor(40, 44, 52));
	painter.translate(m_PanOffset);
	painter.scale(m_Zoom, m_Zoom);
	draw_grid(painter);
	draw_textures(painter);
	if (m_ToolMode == Draw && !m_CurrentTexture.isNull()) {
		draw_brush_preview(painter);
	}
}

void SQLevelDrawer::draw_grid(QPainter &painter) {
    painter.save();
    static QPixmap gridPattern(GRID_SIZE, GRID_SIZE);
    static bool initialized = false;
    if (!initialized) {
        gridPattern.fill(Qt::transparent);
        QPainter p(&gridPattern);
        p.setPen(QColor(60, 64, 72));
        p.drawLine(0, GRID_SIZE - 1, GRID_SIZE, GRID_SIZE - 1);
        p.drawLine(GRID_SIZE - 1, 0, GRID_SIZE - 1, GRID_SIZE);
        initialized = true;
    }
    QBrush gridBrush(gridPattern);
    painter.scale(m_Zoom, m_Zoom);
    QRect visibleArea = screen_to_world(QRect(0, 0, width(), height()));
    painter.fillRect(visibleArea, gridBrush);
    painter.restore();
}

void SQLevelDrawer::draw_textures(QPainter &painter) {
	if (!m_LevelData)
		return;
	for (const SLevelTextureReference &ref : m_LevelData->textures()) {
		SAtlas *atlas = SEditorAtlasManager::instance().get_atlas(ref.atlas_meta_path);
		if (!atlas || ref.texture_index < 0 || ref.texture_index >= atlas->images.size()) {
			continue;
		}
		const QImage &texture = atlas->images[ref.texture_index];
		painter.drawImage(ref.position, texture);
	}
}

void SQLevelDrawer::draw_brush_preview(QPainter &painter) {
	QRect preview_rect(m_BrushPosition, m_CurrentTexture.size());
	painter.drawImage(preview_rect, m_CurrentTexture);
	// semi-transparent overlay
	painter.setBrush(QColor(255, 255, 255, 50));
	painter.drawRect(preview_rect);
	// border
	painter.setPen(QPen(Qt::green, 2.0 / m_Zoom));
	painter.setBrush(Qt::NoBrush);
	painter.drawRect(preview_rect);
}

QPoint SQLevelDrawer::world_to_screen(const QPoint &world_pos) const { return world_pos * m_Zoom + m_PanOffset; }

QPoint SQLevelDrawer::screen_to_world(const QPoint &screen_pos) const { return (screen_pos - m_PanOffset) / m_Zoom; }

QRect SQLevelDrawer::world_to_screen(const QRect &world_rect) const { return QRect(world_to_screen(world_rect.topLeft()), world_to_screen(world_rect.bottomRight())); }

QRect SQLevelDrawer::screen_to_world(const QRect &screen_rect) const { return QRect(screen_to_world(screen_rect.topLeft()), screen_to_world(screen_rect.bottomRight())); }

void SQLevelDrawer::mousePressEvent(QMouseEvent *event) {
	if (event->button() == Qt::RightButton) {
		m_IsPanning = true;
		m_LastMousePos = event->pos();
		setCursor(Qt::ClosedHandCursor);
	} else if (event->button() == Qt::LeftButton) {
		QPoint world_pos = screen_to_world(event->pos());
		if (m_ToolMode == Draw) {
			if (!m_CurrentTexture.isNull()) {
				SLevelTextureReference ref;
				ref.atlas_meta_path = m_CurrentAtlasMeta;
				ref.texture_index = m_CurrentTextureIndex;
				ref.position = QRect(world_pos, m_CurrentTexture.size());
				m_LevelData->add_texture(ref);
				m_DrawnPoints.insert(world_pos);
				emit level_modified();
				update();
			}
		} else if (m_ToolMode == Erase) {
			if (m_LevelData) {
				m_LevelData->remove_texture(world_pos);
				emit level_modified();
				update();
			}
		}
	}
}

void SQLevelDrawer::mouseMoveEvent(QMouseEvent *event) {
	QPoint worldPos = screen_to_world(event->pos());
	m_BrushPosition = QPoint((worldPos.x() / GRID_SIZE) * GRID_SIZE, (worldPos.y() / GRID_SIZE) * GRID_SIZE);
	if (m_IsPanning) {
		QPoint delta = event->pos() - m_LastMousePos;
		m_LastMousePos = event->pos();
		m_PanOffset += delta;
		update();
	} else if (event->buttons() & Qt::LeftButton) {
		if (m_ToolMode == Draw && !m_DrawnPoints.contains(worldPos)) {
			if (!m_CurrentTexture.isNull()) {
				SLevelTextureReference ref;
				ref.atlas_meta_path = m_CurrentAtlasMeta;
				ref.texture_index = m_CurrentTextureIndex;
				ref.position = QRect(m_BrushPosition, m_CurrentTexture.size());
				m_LevelData->add_texture(ref);
				m_DrawnPoints.insert(worldPos);
				emit level_modified();
				update();
			}
		} else if (m_ToolMode == Erase) {
			if (m_LevelData) {
				m_LevelData->remove_texture(worldPos);
				emit level_modified();
				update();
			}
		}
	} else {
		// Just moving, update cursor position
		update();
	}
}

void SQLevelDrawer::mouseReleaseEvent(QMouseEvent *event) {
	if (event->button() == Qt::RightButton && m_IsPanning) {
		m_IsPanning = false;
		setCursor(m_ToolMode == Pan ? Qt::ArrowCursor : (m_ToolMode == Draw ? Qt::CrossCursor : Qt::ForbiddenCursor));
	} else if (event->button() == Qt::LeftButton) {
		m_DrawnPoints.clear();
	}
}

void SQLevelDrawer::wheelEvent(QWheelEvent *event) {
	double zoomFactor = 1.1;
	if (event->angleDelta().y() < 0) {
		zoomFactor = 1.0 / zoomFactor;
	}
	QPointF mousePos = event->position();
	QPointF worldPosBefore = (mousePos - m_PanOffset) / m_Zoom;
	m_Zoom = qBound(MIN_ZOOM, m_Zoom * zoomFactor, MAX_ZOOM);
	QPointF worldPosAfter = (mousePos - m_PanOffset) / m_Zoom;
	QPointF delta = (worldPosAfter - worldPosBefore) * m_Zoom;
	m_PanOffset += delta.toPoint();

	update();
}
