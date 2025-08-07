#include "scene_drawer.h"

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
#include "scene_data.h"

#define GRID_SIZE (16 * m_GridSizeFactor)
constexpr double MIN_ZOOM = 0.1;
constexpr double MAX_ZOOM = 10.0;
constexpr double ZOOM_FACTOR = 1.1;

SQSceneDrawer::SQSceneDrawer(QWidget *parent) : QWidget(parent) {
	setMouseTracking(true);
	setFocusPolicy(Qt::StrongFocus);
	setup_ui();
}

SQSceneDrawer::~SQSceneDrawer() {}

void SQSceneDrawer::setup_ui() {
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
	QAction *snap_action = new QAction("Snap to Grid", this);
	QAction *grid_size_plus = new QAction("G+", this);
	QAction *grid_size_minus = new QAction("G-", this);
	snap_action->setCheckable(true);
	snap_action->setChecked(m_PlacementMode == SnapToGrid);
	QAction *grid_toggle = new QAction("Show Grid", this);
	grid_toggle->setCheckable(true);
	grid_toggle->setChecked(m_IsShowGrid);
	connect(snap_action, &QAction::toggled, this, [this](bool checked) { set_placement_mode(checked ? EPlacementMode::SnapToGrid : EPlacementMode::FreePlacement); });
	connect(grid_toggle, &QAction::triggered, this, [this](bool checked) {
		m_IsShowGrid = checked;
		update();
	});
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
	connect(zoomin_action, &QAction::triggered, this, &SQSceneDrawer::zoom_in);
	connect(zoomout_action, &QAction::triggered, this, &SQSceneDrawer::zoom_out);
	connect(reset_action, &QAction::triggered, this, &SQSceneDrawer::reset_view);
	connect(grid_size_plus, &QAction::triggered, this, [this](bool) {
		m_GridSizeFactor *= 2;
		update();
	});
	connect(grid_size_minus, &QAction::triggered, this, [this](bool) {
		m_GridSizeFactor /= 2;
		update();
	});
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
	m_ToolBar->addSeparator();
	m_ToolBar->addAction(snap_action);
	m_ToolBar->addAction(grid_toggle);
	m_ToolBar->addAction(grid_size_plus);
	m_ToolBar->addAction(grid_size_minus);
	snap_action->setShortcut({"G"});
	grid_toggle->setShortcut({"Ctrl+G"});
}

void SQSceneDrawer::set_scene_data(SSceneData *data) {
	m_SceneData = data;
	update();
}

void SQSceneDrawer::set_current_texture(const QString &atlas_base_path, int texture_index) {
	m_CurrentAtlasPath = atlas_base_path;
	m_CurrentTextureIndex = texture_index;
	SAtlas *atlas = SEditorAtlasManager::instance().get_atlas(atlas_base_path);
	if (atlas && texture_index >= 0 && texture_index < atlas->images.size()) {
		m_CurrentTexture = atlas->images[texture_index];
	} else {
		m_CurrentTexture = QImage();
	}
	update();
}

void SQSceneDrawer::set_placement_mode(EPlacementMode mode) {
	m_PlacementMode = mode;
	update();
}

void SQSceneDrawer::zoom_in() {
	m_Zoom = qMin(MAX_ZOOM, m_Zoom * ZOOM_FACTOR);
	update();
}

void SQSceneDrawer::zoom_out() {
	m_Zoom = qMax(MIN_ZOOM, m_Zoom / ZOOM_FACTOR);
	update();
}

void SQSceneDrawer::reset_view() {
	m_Zoom = 1.0;
	m_PanOffset = QPoint(0, 0);
	update();
}

QPointF SQSceneDrawer::compute_brush_position(const QPointF &world_pos) const {
	if (m_ToolMode != Draw || m_CurrentTexture.isNull()) {
		return world_pos;
	}
	QPointF top_left = world_pos - QPointF(m_CurrentTexture.width() / 2.0, m_CurrentTexture.height() / 2.0);
	if (m_PlacementMode == SnapToGrid) {
		top_left = QPointF(std::round(top_left.x() / GRID_SIZE) * GRID_SIZE, std::round(top_left.y() / GRID_SIZE) * GRID_SIZE);
	}
	return top_left;
}

void SQSceneDrawer::paintEvent(QPaintEvent *event) {
	QPainter painter(this);
	painter.fillRect(rect(), QColor(40, 44, 52));
	painter.translate(m_PanOffset);
	painter.scale(m_Zoom, m_Zoom);
	if (m_IsShowGrid)
		draw_grid(painter);
	draw_textures(painter);
	if (m_ToolMode == Draw && !m_CurrentTexture.isNull()) {
		draw_brush_preview(painter);
	}
}

void SQSceneDrawer::draw_grid(QPainter &painter) {
	painter.save();
	QRectF visible_rect = screen_to_world(QRect(0, 0, width(), height()));
	qreal left = visible_rect.left();
	qreal top = visible_rect.top();
	qreal right = visible_rect.right();
	qreal bottom = visible_rect.bottom();
	qreal start_x = std::floor(left / GRID_SIZE) * GRID_SIZE;
	qreal start_y = std::floor(top / GRID_SIZE) * GRID_SIZE;
	QPen grid_pen(QColor(60, 64, 72));
	grid_pen.setWidth(1);
	grid_pen.setCosmetic(true);
	painter.setPen(grid_pen);
	for (qreal x = start_x; x <= right; x += GRID_SIZE) {
		painter.drawLine(QPointF(x, top), QPointF(x, bottom));
	}
	for (qreal y = start_y; y <= bottom; y += GRID_SIZE) {
		painter.drawLine(QPointF(left, y), QPointF(right, y));
	}
	painter.restore();
}

void SQSceneDrawer::draw_textures(QPainter &painter) {
	if (!m_SceneData)
		return;
	auto &&layers = m_SceneData->layers();
	if (!layers.size())
		return;
	for (const auto &layer : layers) {
		switch (layer->layer_type()) {
		case ELayerType::Logic:
			break;
		case ELayerType::Tilemap: {
			auto *tilemap = static_cast<STilemapLayer *>(layer.get());
			for (const SSceneTextureReference &ref : tilemap->texture_references) {
				SAtlas *atlas = SEditorAtlasManager::instance().get_atlas(ref.atlas_path);
				if (!atlas || ref.texture_index < 0 || ref.texture_index >= atlas->images.size()) {
					continue;
				}
				const QImage &texture = atlas->images[ref.texture_index];
				painter.drawImage(ref.position, texture);
			}

		} break;
		}
	}
}

void SQSceneDrawer::draw_brush_preview(QPainter &painter) {
	QRectF preview_rect(m_BrushPosition, m_CurrentTexture.size());
	painter.drawImage(preview_rect, m_CurrentTexture);
	// semi-transparent overlay
	painter.setBrush(QColor(255, 255, 255, 50));
	painter.drawRect(preview_rect);
	QPen pen{Qt::green, 2.0 / m_Zoom};
	if (m_PlacementMode == SnapToGrid) {
		pen.setStyle(Qt::DashLine);
	} else {
		pen.setStyle(Qt::SolidLine);
	}
	// border
	painter.setPen(pen);
	painter.setBrush(Qt::NoBrush);
	painter.drawRect(preview_rect);
}

QPoint SQSceneDrawer::world_to_screen(const QPoint &world_pos) const { return world_pos * m_Zoom + m_PanOffset; }

QPointF SQSceneDrawer::screen_to_world(const QPointF &screen_pos) const { return (screen_pos - m_PanOffset) / m_Zoom; }

QRect SQSceneDrawer::world_to_screen(const QRect &world_rect) const { return QRect(world_to_screen(world_rect.topLeft()), world_to_screen(world_rect.bottomRight())); }

QRectF SQSceneDrawer::screen_to_world(const QRectF &screen_rect) const { return QRectF(screen_to_world(screen_rect.topLeft()), screen_to_world(screen_rect.bottomRight())); }

void SQSceneDrawer::mousePressEvent(QMouseEvent *event) {
	QPointF world_pos_center = screen_to_world(event->pos());
	m_BrushPosition = compute_brush_position(world_pos_center);
	if (event->button() == Qt::RightButton) {
		m_IsPanning = true;
		m_LastMousePos = event->pos();
		setCursor(Qt::ClosedHandCursor);
	} else if (event->button() == Qt::LeftButton) {
		if (m_ToolMode == Draw) {
			if (!m_CurrentTexture.isNull()) {
				SSceneTextureReference ref;
				ref.atlas_path = m_CurrentAtlasPath;
				ref.texture_index = m_CurrentTextureIndex;
				ref.position = QRectF(m_BrushPosition, m_CurrentTexture.size());
				bool is_already_drawn = false;
				for (const auto &point : m_DrawnPoints) {
					if (point.matches(ref.position.topLeft(), m_CurrentTexture.size())) {
						is_already_drawn = true;
						break;
					}
				}
				if (!is_already_drawn) {
					m_SceneData->add_texture(m_CurrentLayerIndex, ref);
					m_DrawnPoints.append({ref.position.topLeft(), m_CurrentTexture.size()});
					emit scene_modified();
					update();
				}
			}
		} else if (m_ToolMode == Erase) {
			if (m_SceneData) {
				m_SceneData->remove_texture(m_CurrentLayerIndex, world_pos_center);
				emit scene_modified();
				update();
			}
		}
	}
}

void SQSceneDrawer::mouseMoveEvent(QMouseEvent *event) {
	QPointF world_pos_center = screen_to_world(event->pos());
	m_BrushPosition = compute_brush_position(world_pos_center);
	if (m_IsPanning) {
		QPoint delta = event->pos() - m_LastMousePos;
		m_LastMousePos = event->pos();
		m_PanOffset += delta;
		update();
	} else if (event->buttons() & Qt::LeftButton) {
		if (m_ToolMode == Draw) {
			if (!m_CurrentTexture.isNull()) {
				bool is_already_drawn = false;
				for (const auto &point : m_DrawnPoints) {
					if (point.matches(m_BrushPosition, m_CurrentTexture.size())) {
						is_already_drawn = true;
						break;
					}
				}
				if (!is_already_drawn) {
					SSceneTextureReference ref;
					ref.atlas_path = m_CurrentAtlasPath;
					ref.texture_index = m_CurrentTextureIndex;
					ref.position = QRectF(m_BrushPosition, m_CurrentTexture.size());
					m_SceneData->add_texture(m_CurrentLayerIndex, ref);
					m_DrawnPoints.append({m_BrushPosition, m_CurrentTexture.size()});
					emit scene_modified();
					update();
				}
			}
		} else if (m_ToolMode == Erase) {
			if (m_SceneData) {
				m_SceneData->remove_texture(m_CurrentLayerIndex, world_pos_center);
				emit scene_modified();
				update();
			}
		}
	} else {
		// Just moving, update cursor position
		update();
	}
}

void SQSceneDrawer::mouseReleaseEvent(QMouseEvent *event) {
	if (event->button() == Qt::RightButton && m_IsPanning) {
		m_IsPanning = false;
		setCursor(m_ToolMode == Pan ? Qt::ArrowCursor : (m_ToolMode == Draw ? Qt::CrossCursor : Qt::ForbiddenCursor));
	} else if (event->button() == Qt::LeftButton) {
		m_DrawnPoints.clear();
	}
}

void SQSceneDrawer::wheelEvent(QWheelEvent *event) {
	double zoom_factor = 1.1;
	if (event->angleDelta().y() < 0) {
		zoom_factor = 1.0 / zoom_factor;
	}
	QPointF mouse_pos = event->position();
	QPointF world_pos_before = (mouse_pos - m_PanOffset) / m_Zoom;
	m_Zoom = qBound(MIN_ZOOM, m_Zoom * zoom_factor, MAX_ZOOM);
	QPointF world_pos_after = (mouse_pos - m_PanOffset) / m_Zoom;
	QPointF delta = (world_pos_after - world_pos_before) * m_Zoom;
	m_PanOffset += delta.toPoint();
	update();
}
