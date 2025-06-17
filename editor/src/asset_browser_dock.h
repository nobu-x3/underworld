#pragma once

#include <QDockWidget>

class SAssetBrowser;
class SFileSystemModel;

class SAssetBrowserDock : public QDockWidget {
    Q_OBJECT
    public:
    SAssetBrowserDock(SFileSystemModel* model, QWidget* parent = nullptr);
    ~SAssetBrowserDock();
    private:
    SAssetBrowser* m_AssetBrowser;
};