#pragma once

#include <QModelIndexList>
#include <QWidget>

class QListView;
class QTableView;
class QLabel;
class QPushButton;
class SQFileSystemModel;

class SQAssetBrowser final : public QWidget {
	Q_OBJECT
  public:
	explicit SQAssetBrowser(SQFileSystemModel* model, QWidget *parent = nullptr);
	~SQAssetBrowser();

	enum class ViewType : char { List, Table, Loading };
	void set_view_type(ViewType type);
	QModelIndexList get_selected_assets() const;
	void import_new_asset();

  protected:
	void contextMenuEvent(QContextMenuEvent *event) override;

  private slots:
	void on_loading_finished();

  private:
	SQFileSystemModel *m_FSModel;
	QListView *m_ListView;
	QTableView *m_TableView;
	QLabel *m_LoadingLabel;
	QPushButton *m_ViewSwitchButton;
	QAction* m_ImportAssetAction;
	bool m_HasFinishedLoading;
	ViewType m_CurrentViewType;
};