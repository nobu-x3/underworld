#pragma once

#include <QAbstractItemModel>
#include <QItemSelectionModel>
#include <QUuid>

class SEntity;
class TreeItem;

class SQEntityTreeModel : public QAbstractItemModel {
	Q_OBJECT
  public:
	explicit SQEntityTreeModel(std::vector<SEntity> *topLevelEntities, QObject *parent = nullptr);
	~SQEntityTreeModel();

	QModelIndex index(int row, int column, const QModelIndex &parent = QModelIndex()) const override;
	QModelIndex parent(const QModelIndex &index) const override;
	int rowCount(const QModelIndex &parent = QModelIndex()) const override;
	int columnCount(const QModelIndex &parent = QModelIndex()) const override;
	QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
	QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

	// Returns pointer to SEntity at given index
	const SEntity *entity(const QModelIndex &index) const;

	// Refresh model when underlying data changes
	void reload();

  private:
	void build_model();
	void build_tree(TreeItem *parentItem, const SEntity *parentEntity);

	TreeItem *m_RootItem;					  // Invisible root item
	std::vector<SEntity> *m_TopLevelEntities; // Pointer to top-level entities
};

class SQEntitySelectionModel : public QItemSelectionModel {
	Q_OBJECT
  public:
	explicit SQEntitySelectionModel(SQEntityTreeModel *model, QObject *parent = nullptr);

  signals:
	void entities_selected(const QVector<const SEntity *> &entities);

  private slots:
	void on_selection_changed(const QItemSelection &selection, const QItemSelection &deselected);

  private:
	SQEntityTreeModel *m_Model;
};
