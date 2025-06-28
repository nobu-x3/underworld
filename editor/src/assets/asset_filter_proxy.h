#pragma once

#include <QSortFilterProxyModel>

class SQFileSystemModel;

namespace EAssetFilterType {
enum TYPE {
	Texture = 1 << 0,
	Atlas = 1 << 1,
	Shader = 1 << 2,
	Scene = 1 << 3,
	All = Texture | Atlas | Shader | Scene,
};
}

class SQAssetFilterProxyModel : public QSortFilterProxyModel {
	Q_OBJECT
  public:
	explicit SQAssetFilterProxyModel(SQFileSystemModel *model, QObject *parent = nullptr);
	~SQAssetFilterProxyModel();
	void set_asset_filter_type(EAssetFilterType::TYPE type);

  protected:
	bool filterAcceptsRow(int source_row, const QModelIndex &source_parent) const override;

  private:
	EAssetFilterType::TYPE m_CurrentAssetTypeFilter;
};
