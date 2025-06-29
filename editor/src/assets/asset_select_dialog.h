#pragma once

#include <QDialog>
#include <QListWidget>
#include <QPushButton>

class SQAssetFilterProxyModel;

class SQAssetSelectDialog : public QDialog {
	Q_OBJECT
  public:
	static QStringList show(const QStringList &selected_metas, SQAssetFilterProxyModel *model, int& result, QWidget *parent = nullptr);
	explicit SQAssetSelectDialog(const QStringList &selected_metas, SQAssetFilterProxyModel *model, QWidget *parent = nullptr);
	~SQAssetSelectDialog();

  private:
	QListView m_ListView;
    QPushButton m_AcceptButton;
    QPushButton m_CancelButton;
};
