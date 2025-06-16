#pragma once

#include <QWidget>

class QListView;
class QTableView;
class QLabel;
class QPushButton;
class SFileSystemModel;

class SAssetBrowser final : public QWidget {
    Q_OBJECT
  public:
	explicit SAssetBrowser(QWidget *parent = nullptr);
	~SAssetBrowser();

	enum class ViewType : char { List, Table, Loading };
    void set_view_type(ViewType type);
  private slots:
	void OnLoadingFinished();

  private:
	SFileSystemModel* m_FSModel;
	QListView *m_ListView;
	QTableView *m_TableView;
	QLabel *m_LoadingLabel;
    QPushButton* m_ViewSwitchButton;
	bool m_HasFinishedLoading;
    ViewType m_CurrentViewType;
};