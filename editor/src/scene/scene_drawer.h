#pragma once

#include <QWidget>

class QDoubleSpinBox;
class QHBoxLayout;
class SSceneData;
class QToolBar;

class SQSceneDrawer : public QWidget {
	Q_OBJECT
  public:
	enum EToolMode { None, Pan, Draw, Erase };
	enum EPlacementMode { SnapToGrid, FreePlacement };
	explicit SQSceneDrawer(QWidget *parent = nullptr);
	~SQSceneDrawer();

	void set_scene_data(SSceneData *data);
	void set_current_texture(const QString &atlas_base_path, int texture_index);
	void set_placement_mode(EPlacementMode mode);
	inline EPlacementMode placementMode() const { return m_PlacementMode; }
	inline void set_current_layer_index(int index) { m_CurrentLayerIndex = index; }

	void zoom_in();
	void zoom_out();
	void reset_view();

  protected:
	void wheelEvent(QWheelEvent *event) override;
	void paintEvent(QPaintEvent *event) override;
	void mousePressEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;

  private:
	void setup_ui();
	void draw_grid(QPainter &painter);
	void draw_textures(QPainter &painter);
	void draw_brush_preview(QPainter &painter);
	void zoom(double factor);
	QPoint world_to_screen(const QPoint &world_pos) const;
	QPointF screen_to_world(const QPointF &screen_pos) const;
	QRect world_to_screen(const QRect &world_rect) const;
	QRectF screen_to_world(const QRectF &screen_rect) const;
	QPointF compute_brush_position(const QPointF &world_pos) const;

  signals:
	void scene_modified();
	void tool_changed(SQSceneDrawer::EToolMode mode);
	void view_changed(double scale);

  private:
	struct DrawnPoint {
		QPointF position;
		QSizeF size;

		inline bool matches(const QPointF &pos, const QSizeF &size) const {
			return qFuzzyCompare(position.x(), pos.x()) && qFuzzyCompare(position.y(), pos.y()) && qFuzzyCompare(this->size.width(), size.width()) &&
				   qFuzzyCompare(this->size.height(), size.height());
		}
	};

  private:
	// UI
	QToolBar *m_ToolBar;
	QActionGroup *m_ToolActions;
	SSceneData *m_SceneData = nullptr;
	QImage m_CurrentTexture;
	QString m_CurrentAtlasPath;
	int m_CurrentTextureIndex = -1;
	int m_CurrentLayerIndex = 0;
	float m_GridSizeFactor = 1.0f;

	// View state
	QPoint m_PanOffset;
	double m_Zoom = 1.0;
	QPoint m_LastMousePos;
	EToolMode m_ToolMode = Pan;
	EPlacementMode m_PlacementMode = FreePlacement;

	// Drawing state
	QPointF m_BrushPosition;
	QVector<DrawnPoint> m_DrawnPoints;
	bool m_IsPanning = false;
	bool m_IsShowGrid = false;
};
