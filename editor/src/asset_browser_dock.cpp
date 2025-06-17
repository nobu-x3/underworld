#include "asset_browser_dock.h"
#include "assets/asset_browser.h"

SAssetBrowserDock::SAssetBrowserDock(SFileSystemModel* model, QWidget *parent) : QDockWidget("Asset Browser", parent) {
	m_AssetBrowser = new SAssetBrowser(model, this);
	setWidget(m_AssetBrowser);
	setObjectName("AssetBrowser");
}

SAssetBrowserDock::~SAssetBrowserDock() {}