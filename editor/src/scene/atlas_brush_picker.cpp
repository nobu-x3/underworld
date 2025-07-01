#include "atlas_brush_picker.h"
#include "../assets/asset_filter_proxy.h"
#include "../assets/atlas_editor_manager.h"
#include "../assets/file_system_model.h"
#include <QComboBox>
#include <QHBoxLayout>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QToolBar>

constexpr QRgb INACTIVE_TEXTURE_BORDER_COLOR = qRgb(53, 132, 47);
constexpr QRgb ACTIVE_TEXTURE_BORDER_COLOR = qRgb(19, 252, 2);
constexpr int THICKNESS = 1;

SQAtlasBrushPicker::SQAtlasBrushPicker(SQFileSystemModel *model, QWidget *parent) : SQImageViewer(parent), m_CurrentlySelectedImageIndex(-1) {
	m_Model = new SQAssetFilterProxyModel(model, this);
	m_Model->set_asset_filter_type(EAssetFilterType::Atlas);
	m_AtlasSelector = new QComboBox(this);
	auto &&setup_models = [=] {
		connect(m_AtlasSelector, &QComboBox::currentIndexChanged, this, &SQAtlasBrushPicker::on_current_atlas_index_changed);
		m_AtlasSelector->setModel(m_Model);
	};
	if (model->is_loaded())
		setup_models();
	else
		connect(model, &SQFileSystemModel::loading_finished, [this, setup_models]() { setup_models(); });
	QHBoxLayout *controls_layout = get_controls_layout();
	controls_layout->insertWidget(0, m_AtlasSelector);
	QWidget *controls_widget = new QWidget();
	controls_widget->setLayout(controls_layout);
	QToolBar *tool_bar = new QToolBar(this);
	tool_bar->setMovable(false);
	tool_bar->setFloatable(false);
	tool_bar->addWidget(controls_widget);
}

SQAtlasBrushPicker::~SQAtlasBrushPicker() {}

void SQAtlasBrushPicker::draw_borders() {
	QImage display_image = m_CurrentAtlas->atlas.toImage();
	for (int i = 0; i < m_CurrentAtlas->images.size(); ++i) {
		const QImage &img = m_CurrentAtlas->images[i];
		const QRect &rect = m_CurrentAtlas->meta.subtexture_rects[i];
		const QRgb border_color = i == m_CurrentlySelectedImageIndex ? ACTIVE_TEXTURE_BORDER_COLOR : INACTIVE_TEXTURE_BORDER_COLOR;
		// top & bottom
		for (int x = rect.x(); x <= rect.x() + rect.width(); ++x) {
			for (int t = 0; t < THICKNESS; ++t) {
				QPoint top_pt{x - 1, rect.y() - t - 1};
				QPoint bot_pt{x - 1, rect.y() + rect.height() + t};
				display_image.setPixel(top_pt, border_color);
				display_image.setPixel(bot_pt, border_color);
			}
		}
		// left & right
		for (int y = rect.y(); y <= rect.y() + rect.height(); ++y) {
			for (int t = 0; t < THICKNESS; ++t) {
				QPoint left_pt{rect.x() - t - 1, y};
				QPoint right_pt{rect.x() + rect.width() + t, y};
				display_image.setPixel(left_pt, border_color);
				display_image.setPixel(right_pt, border_color);
			}
		}
	}
	set_pixmap(QPixmap::fromImage(display_image), false);
}

void SQAtlasBrushPicker::set_atlas(SAtlas *atlas) {
	m_CurrentlySelectedImageIndex = -1;
	m_CurrentAtlas = atlas;
	if (!m_CurrentAtlas)
		return;
	draw_borders();
	emit brush_changed(m_CurrentAtlas, m_CurrentlySelectedImageIndex);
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
	} else if (event->button() == Qt::LeftButton && m_CurrentAtlas) {
		QPointF image_pos = widget_to_image(event->pos());
		for (int i = 0; i < m_CurrentAtlas->meta.subtexture_rects.size(); ++i) {
			const QRect &rect = m_CurrentAtlas->meta.subtexture_rects[i];
			if (rect.contains(image_pos.toPoint())) {
				// clicking on the same texture will disable it
				m_CurrentlySelectedImageIndex = m_CurrentlySelectedImageIndex == i ? -1 : i;
				draw_borders();
				emit brush_changed(m_CurrentAtlas, m_CurrentlySelectedImageIndex);
				break;
			}
		}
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

void SQAtlasBrushPicker::on_current_atlas_index_changed(int ind) {
	QModelIndex meta_path_index = m_Model->index(ind, EFileModelField::META_PATH);
	QString meta_path = meta_path_index.data().toString();
	SAtlas *atlas = SEditorAtlasManager::instance().get_atlas(meta_path);
	set_atlas(atlas);
}
