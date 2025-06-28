#include "asset_filter_proxy.h"
#include "file_system_model.h"

SQAssetFilterProxyModel::SQAssetFilterProxyModel(SQFileSystemModel *model, QObject *parent) : QSortFilterProxyModel(parent), m_CurrentAssetTypeFilter(EAssetFilterType::All) {
	setSourceModel(model);
}

SQAssetFilterProxyModel::~SQAssetFilterProxyModel() {}

void SQAssetFilterProxyModel::set_asset_filter_type(EAssetFilterType::TYPE type) {
	m_CurrentAssetTypeFilter = type;
	invalidateFilter();
}

bool SQAssetFilterProxyModel::filterAcceptsRow(int source_row, const QModelIndex &source_parent) const {
	if (m_CurrentAssetTypeFilter == EAssetFilterType::All)
		return true;
	QModelIndex index = sourceModel()->index(source_row, EFileModelField::TYPE, source_parent);
	if (!index.isValid())
		return false;
	EAssetType asset_type = index.data(SQFileSystemModel::RawDataRole).value<EAssetType>();
	switch (asset_type) {
	case EAssetType::Texture:
		return (m_CurrentAssetTypeFilter & EAssetFilterType::Texture);
	case EAssetType::Atlas:
		return (m_CurrentAssetTypeFilter & EAssetFilterType::Atlas);
	case EAssetType::Shader:
		return (m_CurrentAssetTypeFilter & EAssetFilterType::Shader);
	case EAssetType::Scene:
		return (m_CurrentAssetTypeFilter & EAssetFilterType::Scene);
	default:
		return false;
	}
	return false;
}
