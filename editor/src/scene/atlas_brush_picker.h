#pragma once

#include "../widgets/image_viewer.h"

class SAtlas;

class SQAtlasBrushPicker : public SQImageViewer {
	Q_OBJECT
  public:
	explicit SQAtlasBrushPicker(QWidget *parent = nullptr);
	~SQAtlasBrushPicker();

    void set_atlas(SAtlas* atlas);

  protected:
	virtual void paintEvent(QPaintEvent *event) override;
	virtual void mousePressEvent(QMouseEvent *event) override;
	virtual void mouseReleaseEvent(QMouseEvent *event) override;

signals:
    void brush_changed(SAtlas* atras, int index);

  private:
    void draw_borders();

  private:
	int m_CurrentlySelectedImageIndex;
    SAtlas* m_CurrentAtlas;
};
