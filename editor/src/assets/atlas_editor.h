#pragma once

#include <QWidget>

struct SAtlas {
	QVector<QImage> images = {};
	QString meta_path = "";
};

class QTableView;
class SFileSystemModel;
class QAction;
class SQAssetFilterProxyModel;

class SAtlasEditor final : public QWidget {
	Q_OBJECT
  public:
	explicit SAtlasEditor(SFileSystemModel *model, QWidget *parent = nullptr);
	~SAtlasEditor();

  private:
	void setup_ui();

  private slots:
	void on_current_atlas_changed(int index);
	void on_new_atlas_requested();
	void on_current_atlas_saved();

  private:
	SFileSystemModel *m_Model;
	QTableView *m_TableView;
	QAction *m_NewAtlasAction;
	QAction *m_SaveCurrentAtlas;
};