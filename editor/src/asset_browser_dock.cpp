#include "asset_browser_dock.h"
#include "assets/asset_browser.h"

SAssetBrowserDock::SAssetBrowserDock(QWidget *parent) : QDockWidget("Asset Browser", parent) {
	m_AssetBrowser = new SAssetBrowser(this);
	setWidget(m_AssetBrowser);
	setObjectName("AssetBrowser");
}

SAssetBrowserDock::~SAssetBrowserDock() {}