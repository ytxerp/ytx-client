#include "treemodel.h"

#include "global/nodepool.h"
#include "utils/nodeutils.h"
#include "websocket/jsongen.h"
#include "websocket/websocket.h"

TreeModel::TreeModel(Section section, const QStringList& header, QObject* parent)
    : QAbstractItemModel(parent)
    , section_ { section }
    , header_ { header }
{
    InitRoot();
}

TreeModel::~TreeModel()
{
    FlushTimers();
    NodePool::Instance().Recycle(root_, section_);
    NodePool::Instance().Recycle(node_hash_, section_);
}

void TreeModel::DeleteNode(QUuid node_id)
{
    auto* node { node_hash_.value(node_id, nullptr) };
    if (!node)
        return;

    const auto index { GetIndex(node_id) };
    auto* parent_node { node->parent };
    const int row { index.row() };

    // Remove pending update to prevent delayed flush after deletion
    // Stop its timer to avoid accessing recycled member.
    if (auto* timer = pending_updates_.take(node_id).timer; timer) {
        timer->stop();
        timer->deleteLater();
    }

    beginRemoveRows(index.parent(), row, row);
    parent_node->children.removeAt(row);
    endRemoveRows();

    UnregisterNode(node, parent_node);

    NodePool::Instance().Recycle(node, section_);
    node_hash_.remove(node_id);
}

void TreeModel::SyncNode(QUuid ancestor, const QJsonObject& data)
{
    Node* parent { node_hash_.value(ancestor) };
    if (!parent)
        parent = root_;

    auto* node { NodePool::Instance().Allocate(section_) };
    node->ReadJson(data);

    const auto row { parent->children.size() };

    auto parent_index { GetIndex(parent->id) };

    beginInsertRows(parent_index, row, row);
    parent->children.insert(row, node);
    node->parent = parent;
    endInsertRows();

    node_hash_.insert(node->id, node);
    RegisterNode(node);
}

void TreeModel::UpdateNode(QUuid node_id, const QJsonObject& update, int version)
{
    if (update.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "Update is empty";
        return;
    }

    const auto index { GetIndex(node_id) };
    if (!index.isValid())
        return;

    auto* node { static_cast<Node*>(index.internalPointer()) };
    if (!node)
        return;

    node->ReadJson(update);
    node->version = version;

    const int row { index.row() };
    const auto [start, end] = node::CacheColumnRange(section_);
    EmitDataChanged(row, row, start, end, index.parent());
}

void TreeModel::UpdateVersion(QUuid node_id, int version)
{
    auto* node { GetNode(node_id) };
    if (!node)
        return;

    node->version = version;
}

void TreeModel::MoveNode(QUuid ancestor, QUuid descendant)
{
    // Get the node to be moved
    auto* node { GetNode(descendant) };
    if (!node) {
        qWarning() << "DragNode: descendant node not found, skip move";
        return;
    }

    // Get destination parent node
    auto* destination_node { GetNode(ancestor) };
    if (!destination_node) {
        qWarning() << "DragNode: destination node not found, skip move";
        return;
    }

    // Get source parent node
    Node* source_parent_node { node->parent };
    if (!source_parent_node) {
        qWarning() << "DragNode: node has no source parent (top-level or detached), skip move";
        return;
    }

    // Same parent, nothing to do
    if (source_parent_node == destination_node) {
        qWarning() << "DragNode: source and destination parent are the same, skip move";
        return;
    }

    // Check for circular dependency (destination is descendant of node)
    if (node::IsDescendant(destination_node, node)) {
        qWarning() << "DragNode: cannot move node to its descendant, skip move";
        return;
    }

    // Calculate the destination row (insert at the end)
    const qsizetype destination_child { destination_node->children.size() };
    const QModelIndex destination_parent_index { GetIndex(ancestor) };
    if (!destination_parent_index.isValid()) {
        qInfo() << "DragNode: moving node to top-level";
    }

    // Find the row of the node in its parent's children list
    const qsizetype source_row { source_parent_node->children.indexOf(node) };
    if (source_row == -1) {
        qWarning() << "DragNode: node not found in source parent's children, skip move";
        return;
    }

    // Get the source parent index
    QModelIndex source_parent_index { GetIndex(source_parent_node->id) };
    if (!source_parent_index.isValid()) {
        qInfo() << "DragNode: moving top-level node";
    }

    // Perform the row move
    if (!moveRows(source_parent_index, source_row, 1, destination_parent_index, destination_child)) {
        qWarning() << "DragNode: moveRows failed";
    }
}

QModelIndex TreeModel::parent(const QModelIndex& index) const
{
    // root_'s index is QModelIndex(), root_'s id == -1
    if (!index.isValid())
        return {};

    auto* node { static_cast<Node*>(index.internalPointer()) };
    Q_ASSERT(node);

    auto* parent { node->parent };
    Q_ASSERT(parent);

    if (parent == root_)
        return {};

    // Parent node should have a parent (grandparent)
    auto* grandparent { parent->parent };
    Q_ASSERT(grandparent);

    // Find parent's row in grandparent's children
    const qsizetype row { grandparent->children.indexOf(parent) };
    Q_ASSERT(row >= 0);

    return createIndex(static_cast<int>(row), 0, parent);
}

QModelIndex TreeModel::index(int row, int column, const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent))
        return {};

    auto* parent_node { GetNodeByIndex(parent) };
    auto* node { parent_node->children.at(row) };

    Q_ASSERT(node);

    return createIndex(row, column, node);
}

int TreeModel::rowCount(const QModelIndex& parent) const { return GetNodeByIndex(parent)->children.size(); }

QMimeData* TreeModel::mimeData(const QModelIndexList& indexes) const
{
    auto* mime_data { new QMimeData() };
    if (indexes.isEmpty())
        return mime_data;

    auto first_index { indexes.first() };

    if (first_index.isValid()) {
        auto* node { static_cast<Node*>(first_index.internalPointer()) };
        mime_data->setData(kYTX, node->id.toRfc4122());
    }

    return mime_data;
}

bool TreeModel::dropMimeData(const QMimeData* data, Qt::DropAction action, int row, int column, const QModelIndex& parent)
{
    qDebug() << Q_FUNC_INFO;

    if (!canDropMimeData(data, action, row, column, parent))
        return false;

    auto* destination_parent { GetNodeByIndex(parent) };
    if (!destination_parent) {
        qWarning() << "dropMimeData: destination parent not found";
        return false;
    }

    if (destination_parent->kind != NodeKind::kBranch)
        return false;

    const auto mime { data->data(kYTX) };
    if (mime.isEmpty()) {
        qWarning() << "dropMimeData: MIME data is empty";
        return false;
    }

    const QUuid node_id { QUuid::fromRfc4122(mime) };
    if (node_id.isNull()) {
        qWarning() << "dropMimeData: invalid UUID in MIME data";
        return false;
    }

    auto* node { node_hash_.value(node_id) };
    if (!node) {
        qWarning() << "dropMimeData: node not found (possibly deleted during drag)" << node_id;
        return false;
    }

    qInfo() << "[UI] dropMimeData";

    if (node->parent == destination_parent || node::IsDescendant(destination_parent, node))
        return false;

    int destination_child { row };
    if (row == -1) {
        destination_child = destination_parent->children.size();
    }
    destination_child = qBound(0, destination_child, destination_parent->children.size());

    auto* source_parent_node { node->parent };
    if (!source_parent_node) {
        qWarning() << "dropMimeData: source parent is null (node was orphaned during drag)";
        return false;
    }

    qsizetype source_row { source_parent_node->children.indexOf(node) };
    if (source_row == -1) {
        qCritical() << "dropMimeData: source row not found for node:" << node->id;
        return false;
    }

    QModelIndex source_parent_index { GetIndex(source_parent_node->id) };

    if (moveRows(source_parent_index, source_row, 1, parent, destination_child)) {
        const auto message { JsonGen::NodeMove(section_, node_id, destination_parent->id) };
        WebSocket::Instance()->SendMessage(WsKey::kNodeMove, message);
        return true;
    }

    return false;
}

QModelIndex TreeModel::GetIndex(QUuid node_id) const
{
    if (node_id.isNull())
        return {};

    Node* node { node_hash_.value(node_id, nullptr) };
    if (!node) {
        qWarning() << Q_FUNC_INFO << "node_id not found in node_hash_";
        return {};
    }

    if (!node->parent) {
        qWarning() << Q_FUNC_INFO << "node is a root node";
        return {};
    }

    const qsizetype row { node->parent->children.indexOf(node) };
    Q_ASSERT(row >= 0);

    return createIndex(static_cast<int>(row), 0, node);
}

Node* TreeModel::GetNodeByIndex(const QModelIndex& index) const
{
    if (index.isValid() && index.internalPointer())
        return static_cast<Node*>(index.internalPointer());

    return root_;
}

void TreeModel::EmitNumericChanged(const QSet<QUuid>& ids)
{
    for (QUuid id : ids) {
        const QModelIndex index = GetIndex(id);
        if (!index.isValid())
            continue;

        const int row { index.row() };
        const auto [start, end] = node::NumericColumnRange(section_);
        EmitDataChanged(row, row, start, end, index.parent());
    }
}

void TreeModel::EmitColumnChanged(int column, const QSet<QUuid>& ids)
{
    for (QUuid id : ids) {
        const QModelIndex index = GetIndex(id);
        if (!index.isValid())
            continue;

        const int row { index.row() };

        EmitDataChanged(row, row, column, column, index.parent());
    }
}

void TreeModel::EmitDataChanged(int start_row, int end_row, int start_column, int end_column, const QModelIndex& parent)
{
    if (start_row < 0 || end_row >= rowCount(parent) || start_row > end_row) {
        qDebug() << Q_FUNC_INFO << "invalid row range" << start_row << end_row << "rowCount" << rowCount(parent);
        return;
    }

    if (start_column < 0 || end_column >= columnCount(parent) || start_column > end_column) {
        qDebug() << Q_FUNC_INFO << "invalid column range" << start_column << end_column << "columnCount" << columnCount(parent);
        return;
    }

    const QModelIndex top_left { index(start_row, start_column, parent) };
    const QModelIndex bottom_right { index(end_row, end_column, parent) };

    Q_ASSERT(top_left.parent() == bottom_right.parent());

    emit dataChanged(top_left, bottom_right, QList<int> { Qt::DisplayRole, Qt::EditRole });
}

void TreeModel::RestartTimer(QUuid id)
{
    auto*& timer { pending_updates_[id].timer };

    if (!timer) {
        timer = new QTimer { this };
        timer->setSingleShot(true);
        connect(timer, &QTimer::timeout, this, [this, id]() { FlushTimer(id); });
    }

    timer->start(time_const::kDebounceInterval);
}

void TreeModel::FlushTimer(QUuid id)
{
    auto update { pending_updates_.take(id) };

    if (update.node && !update.changes.isEmpty()) {
        const QJsonObject message { JsonGen::NodeUpdate(section_, id, update.changes, update.node->version) };

        const auto key = [this] {
            switch (section_) {
            case Section::kFinance:
            case Section::kTask:
            case Section::kInventory:
            case Section::kPartner:
                return WsKey::kNodeUpdate;

            case Section::kSale:
            case Section::kPurchase:
                return WsKey::kOrderNodeUpdate;

            case Section::kReimbursement:
                return WsKey::kReimbursementNodeUpdate;
            }

            std::unreachable();
        }();

        WebSocket::Instance()->SendMessage(key, message);
    }

    if (update.timer) {
        update.timer->stop();
        update.timer->deleteLater();
    }
}

void TreeModel::FlushTimers()
{
    const auto ids { pending_updates_.keys() };

    if (ids.isEmpty())
        return;

    qDebug() << std::to_underlying(section_) << Q_FUNC_INFO;

    for (const auto& id : ids) {
        FlushTimer(id);
    }
}

void TreeModel::RestoreSyncState(QUuid node_id)
{
    auto* node { node_hash_.value(node_id, nullptr) };
    if (!node)
        return;

    node->sync_state = SyncState::kSynced;
}

// Initialize the root node.
// Root is always represented by an empty QUuid as its ID.
// Root always has direction_rule = true by definition.
void TreeModel::InitRoot()
{
    if (root_ == nullptr) {
        root_ = NodePool::Instance().Allocate(section_);
        root_->kind = NodeKind::kBranch;
        root_->direction_rule = false;
        root_->name = QString();
        root_->id = QUuid();
    }

    if (!root_) {
        qCritical() << "InitRoot: root node allocation failed!";
    }

    Q_ASSERT(root_ != nullptr);
}
