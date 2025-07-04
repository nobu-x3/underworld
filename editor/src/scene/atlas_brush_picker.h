#pragma once

#include "../widgets/image_viewer.h"

class SAtlas;
class SQFileSystemModel;
class SQAssetFilterProxyModel;
class QComboBox;

class SQAtlasBrushPicker : public SQImageViewer {
	Q_OBJECT
  public:
	explicit SQAtlasBrushPicker(SQFileSystemModel *model, QWidget *parent = nullptr);
	~SQAtlasBrushPicker();

	void set_atlas(SAtlas *atlas);

  public slots:
	void on_current_atlas_changed(QString full_path, int);

  protected:
	virtual void paintEvent(QPaintEvent *event) override;
	virtual void mousePressEvent(QMouseEvent *event) override;
	virtual void mouseReleaseEvent(QMouseEvent *event) override;

  signals:
	void brush_changed(SAtlas *atras, int index);

  private slots:
	void on_current_atlas_index_changed(int ind);

  private:
	void draw_borders();

  private:
	int m_CurrentlySelectedImageIndex = -1;
	SAtlas *m_CurrentAtlas = nullptr;
	SQAssetFilterProxyModel *m_Model = nullptr;
};
