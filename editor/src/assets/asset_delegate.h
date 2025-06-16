#pragma once
#include <QStyledItemDelegate>

class SAssetDelegate : public QStyledItemDelegate {
    Q_OBJECT
public:
    explicit SAssetDelegate(QObject *parent = nullptr);
    
    void paint(QPainter *painter, const QStyleOptionViewItem &option, 
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, 
                   const QModelIndex &index) const override;
};