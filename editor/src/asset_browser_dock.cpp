#include "asset_browser_dock.h"
#include "assets/asset_browser.h"

SQAssetBrowserDock::SQAssetBrowserDock(SQFileSystemModel* model, QWidget *parent) : QDockWidget("Asset Browser", parent) {
	m_AssetBrowser = new SQAssetBrowser(model, this);
	setWidget(m_AssetBrowser);
	setObjectName("AssetBrowser");
}

SQAssetBrowserDock::~SQAssetBrowserDock() {}