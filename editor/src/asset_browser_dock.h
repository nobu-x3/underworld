#pragma once

#include <QDockWidget>

class SAssetBrowser;

class SAssetBrowserDock : public QDockWidget {
    Q_OBJECT
    public:
    SAssetBrowserDock(QWidget* parent = nullptr);
    ~SAssetBrowserDock();
    private:
    SAssetBrowser* m_AssetBrowser;
};