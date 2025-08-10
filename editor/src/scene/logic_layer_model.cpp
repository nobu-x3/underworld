#include "logic_layer_model.h"
#include "../entities/entity.h"
#include <QList>

SQEntitySelectionModel::SQEntitySelectionModel(SQEntityTreeModel *model, QObject *parent) : QItemSelectionModel(model, parent), m_Model(model) {
	connect(this, &QItemSelectionModel::selectionChanged, this, &SQEntitySelectionModel::on_selection_changed);
}

void SQEntitySelectionModel::on_selection_changed(const QItemSelection &selected, const QItemSelection &) {
	QVector<SEntity *> entities;
	for (const QModelIndex &index : selected.indexes()) {
		if (auto entity = m_Model->entity(index)) {
			entities.append(entity);
		}
	}
	emit entities_selected(entities);
}

// Private helper class for tree structure
class TreeItem {
  public:
	explicit TreeItem(SEntity *entity = nullptr, TreeItem *parent = nullptr) : m_Entity(entity), m_Parent(parent), m_Children{} {}

	~TreeItem() { qDeleteAll(m_Children); }

	void append_child(TreeItem *child) { m_Children.append(child); }

	TreeItem *child(int row) {
		if (row < 0 || row >= m_Children.size())
			return nullptr;
		return m_Children.at(row);
	}

	int child_count() const { return m_Children.size(); }

	int row() const {
		if (m_Parent)
			return m_Parent->m_Children.indexOf(const_cast<TreeItem *>(this));
		return 0;
	}

	TreeItem *parent_item() { return m_Parent; }

	SEntity *entity() { return m_Entity; }

  private:
	SEntity *m_Entity = nullptr;	// Pointer to entity data (not owned)
	TreeItem *m_Parent = nullptr;	// Parent item (not owned)
	QList<TreeItem *> m_Children{}; // Child items (owned)
};

// Model implementation
SQEntityTreeModel::SQEntityTreeModel(std::vector<SEntity> *top_level_entities, QObject *parent)
	: QAbstractItemModel(parent), m_TopLevelEntities(top_level_entities), m_RootItem(new TreeItem()) {
	build_model();
}

SQEntityTreeModel::~SQEntityTreeModel() { delete m_RootItem; }

void SQEntityTreeModel::build_model() {
	for (SEntity &entity : *m_TopLevelEntities) {
		TreeItem *item = new TreeItem(&entity, m_RootItem);
		m_RootItem->append_child(item);
		build_tree(item, &entity);
	}
}

void SQEntityTreeModel::build_tree(TreeItem *parent_item, SEntity *parent_entity) {
	for (SEntity &child : parent_entity->children()) {
		TreeItem *child_item = new TreeItem(&child, parent_item);
		parent_item->append_child(child_item);
		build_tree(child_item, &child);
	}
}

QModelIndex SQEntityTreeModel::index(int row, int column, const QModelIndex &parent) const {
	if (!hasIndex(row, column, parent))
		return QModelIndex();
	TreeItem *parent_item = parent.isValid() ? static_cast<TreeItem *>(parent.internalPointer()) : m_RootItem;
	TreeItem *child_item = parent_item->child(row);
	if (child_item)
		return createIndex(row, column, child_item);
	return QModelIndex();
}

QModelIndex SQEntityTreeModel::parent(const QModelIndex &index) const {
	if (!index.isValid())
		return QModelIndex();
	TreeItem *child_item = static_cast<TreeItem *>(index.internalPointer());
	TreeItem *parent_item = child_item->parent_item();
	if (parent_item == m_RootItem || !parent_item)
		return QModelIndex();
	return createIndex(parent_item->row(), 0, parent_item);
}

int SQEntityTreeModel::rowCount(const QModelIndex &parent) const {
	if (parent.column() > 0)
		return 0;
	TreeItem *parent_item = parent.isValid() ? static_cast<TreeItem *>(parent.internalPointer()) : m_RootItem;
	return parent_item->child_count();
}

int SQEntityTreeModel::columnCount(const QModelIndex & /*parent*/) const {
	return 1; // Single column for entity ID
}

QVariant SQEntityTreeModel::data(const QModelIndex &index, int role) const {
	if (!index.isValid() || role != Qt::DisplayRole)
		return QVariant();
	TreeItem *item = static_cast<TreeItem *>(index.internalPointer());
	QString name = item->entity()->name();
	// Display entity UUID if name is empty
	return name.size() == 0 ? item->entity()->id().toString() : name;
}

SEntity *SQEntityTreeModel::entity(const QModelIndex &index) const {
	if (!index.isValid())
		return nullptr;
	TreeItem *item = static_cast<TreeItem *>(index.internalPointer());
	return item->entity();
}

QVariant SQEntityTreeModel::headerData(int section, Qt::Orientation orientation, int role) const {
	if (orientation == Qt::Horizontal && role == Qt::DisplayRole && section == 0)
		return "Entity";
	return QVariant();
}

void SQEntityTreeModel::reload() {
	beginResetModel();
	delete m_RootItem;
	m_RootItem = new TreeItem();
	build_model();
	endResetModel();
}
