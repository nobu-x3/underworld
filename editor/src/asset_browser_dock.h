#pragma once

#include <QDockWidget>

class SQAssetBrowser;
class SQFileSystemModel;

class SQAssetBrowserDock : public QDockWidget {
    Q_OBJECT
    public:
    SQAssetBrowserDock(SQFileSystemModel* model, QWidget* parent = nullptr);
    ~SQAssetBrowserDock();
    private:
    SQAssetBrowser* m_AssetBrowser;
};