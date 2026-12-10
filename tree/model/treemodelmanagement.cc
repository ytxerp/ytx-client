#include "treemodelmanagement.h"

#include <QJsonArray>
#include <QQueue>

#include "component/constantwebsocket.h"
#include "global/nodepool.h"
#include "tree/excludeidfiltermodel.h"
#include "utils/nodeutils.h"
#include "utils/pathutils.h"
#include "websocket/jsongen.h"
#include "websocket/websocket.h"

TreeModelManagement::TreeModelManagement(Section section, const QStringList& header, CString& separator, QObject* parent)
    : TreeModel(section, header, parent)
    , separator_ { separator }
{
    leaf_model_ = new ItemModel(this);
}

void TreeModelManagement::SyncTotalArray(const QJsonArray& total_array)
{
    if (total_array.isEmpty())
        return;

    QSet<QUuid> affected_ids {};

    for (const auto& total : total_array) {
        const QJsonObject obj { total.toObject() };

        Q_ASSERT_X(obj.contains(kId), "TreeModelManagement::SyncTotalArray", "Missing kId in total object");
        Q_ASSERT_X(obj.contains(kInitialTotal), "TreeModelManagement::SyncTotalArray", "Missing kInitialTotal in total object");
        Q_ASSERT_X(obj.contains(kFinalTotal), "TreeModelManagement::SyncTotalArray", "Missing kFinalTotal in total object");

        const QUuid node_id { QUuid(obj.value(kId).toString()) };
        // A null UUID means no total update is needed.
        // Skip it to preserve the client's existing totals.
        if (node_id.isNull())
            continue;

        const double initial_total { obj.value(kInitialTotal).toString().toDouble() };
        const double final_total { obj.value(kFinalTotal).toString().toDouble() };

        const auto ids { SyncTotal(node_id, initial_total, final_total) };
        affected_ids.unite(ids);
    }

    EmitNumericChanged(affected_ids);
}

QSet<QUuid> TreeModelManagement::SyncTotal(QUuid node_id, double initial_total, double final_total)
{
    auto* node = GetNode(node_id);
    if (!node)
        return {};

    const node::Delta delta {
        .initial = initial_total - node->initial_total,
        .final = final_total - node->final_total,
    };

    qDebug() << Q_FUNC_INFO << "whether delta is null:" << delta.IsNull();

    // Accumulate into the current node totals
    node->initial_total = initial_total;
    node->final_total = final_total;
    node->version += 1;

    // Propagate adjusted deltas to ancestor nodes
    auto ids { UpdateAncestorTotal(node, delta) };
    ids.insert(node_id);

    return ids;
}

void TreeModelManagement::SyncLeafModel(const QSet<QUuid>& leaf_ids) const
{
    if (leaf_ids.isEmpty() || leaf_path_.isEmpty())
        return;

    for (QUuid id : leaf_ids) {
        const QString value { leaf_path_.value(id) };

        if (value.isEmpty()) {
            qWarning() << Q_FUNC_INFO << "Missing leaf path";
            continue;
        }

        leaf_model_->SetDisplay(id, value);
    }

    leaf_model_->sort(0, Qt::AscendingOrder);
}

void TreeModelManagement::UpdateSubtreePath(const Node* node)
{
    QQueue<const Node*> queue {};
    queue.enqueue(node);

    while (!queue.isEmpty()) {
        const auto* current { queue.dequeue() };
        const auto path { path::Build(current, root_, separator_) };
        const NodeKind kind { current->kind };

        switch (kind) {
        case NodeKind::kBranch:
            for (const auto* child : current->children)
                queue.enqueue(child);

            branch_path_.insert(current->id, path);
            break;
        case NodeKind::kLeaf:
            leaf_path_.insert(current->id, path);
            break;
        }
    }
}

void TreeModelManagement::InitLeafData()
{
    leaf_model_->Rebuild(leaf_path_);
    InitUnitSet();

    for (auto it = leaf_path_.cbegin(); it != leaf_path_.cend(); ++it) {
        const auto node_id { it.key() };

        auto* node { node_hash_.value(node_id, nullptr) };
        Q_ASSERT(node);

        UnitSetInsert(node_id, node->unit);
    }
}

QSet<QUuid> TreeModelManagement::ExtractLeafIds(const Node* node) const
{
    if (leaf_path_.isEmpty())
        return {};

    QQueue<const Node*> queue {};
    queue.enqueue(node);

    QSet<QUuid> leaf_ids {};

    while (!queue.isEmpty()) {
        const auto* current { queue.dequeue() };
        const NodeKind kind { current->kind };

        switch (kind) {
        case NodeKind::kBranch:
            for (const auto* child : current->children)
                queue.enqueue(child);

            break;
        case NodeKind::kLeaf:
            leaf_ids.insert(current->id);
            break;
        default:
            break;
        }
    }

    return leaf_ids;
}

void TreeModelManagement::RequestDirectionRule(Node* node, bool value)
{
    if (node->direction_rule == value || node->sync_state != SyncState::kSynced)
        return;

    node->sync_state = SyncState::kUpdating;

    QJsonObject message { JsonGen::NodeDirectionRule(section_, node->id, value, node->version) };
    WebSocket::Instance()->SendMessage(WsKey::kNodeDirectionRuleUpdate, message);
}

void TreeModelManagement::RequestStatus(Node* node, int value)
{
    if (node->kind == NodeKind::kBranch || node->sync_state != SyncState::kSynced || node->status == NodeStatus(value))
        return;

    node->sync_state = SyncState::kUpdating;

    QJsonObject message { JsonGen::NodeStatus(section_, node->id, value, node->version) };
    WebSocket::Instance()->SendMessage(WsKey::kNodeStatusUpdate, message);
}

void TreeModelManagement::UpdateDirectionRule(QUuid node_id, bool direction_rule, int version)
{
    const auto index { GetIndex(node_id) };
    if (!index.isValid())
        return;

    auto* node { static_cast<Node*>(index.internalPointer()) };
    if (!node)
        return;

    node->InvertTotal();
    node->direction_rule = direction_rule;
    node->version = version;
    node->sync_state = SyncState::kSynced;

    const int row { index.row() };

    {
        const auto [start_col, end_col] = node::NumericColumnRange(section_);
        EmitDataChanged(row, row, start_col, end_col, index.parent());
    }

    {
        const int column { node::DirectionRuleColumn(section_) };
        EmitDataChanged(row, row, column, column, index.parent());
    }

    if (node->kind == NodeKind::kLeaf) {
        emit SDirectionRule(node_id, node->direction_rule);
    }
}

void TreeModelManagement::SyncStatus(QUuid node_id, int status, int version)
{
    const auto index { GetIndex(node_id) };
    if (!index.isValid())
        return;

    auto* node { static_cast<Node*>(index.internalPointer()) };
    if (!node)
        return;

    const auto node_status { static_cast<NodeStatus>(status) };

    node->status = node_status;
    node->version = version;
    node->sync_state = SyncState::kSynced;

    // Refresh the view first, as the following status check may return early.
    {
        const int row { index.row() };
        const int column { node::StatusColumn(section_) };
        EmitDataChanged(row, row, column, column, index.parent());
    }

    if (node_status != NodeStatus::kActive) {
        leaf_path_.remove(node_id);
        leaf_model_->RemoveItem(node_id);
        return;
    }

    const QString path { path::Build(node, root_, separator_) };

    leaf_path_.insert(node_id, path);
    leaf_model_->AppendItem(node_id, path);
}

void TreeModelManagement::Reset()
{
    FlushTimers();

    beginResetModel();
    NodePool::Instance().Recycle(node_hash_, section_);

    root_->children.clear();
    leaf_path_.clear();
    branch_path_.clear();

    leaf_model_->Reset();

    for (auto& set : unit_filter_groups_)
        set.clear();

    endResetModel();
}

void TreeModelManagement::UpdateName(QUuid node_id, const QString& name, int version)
{
    const auto index { GetIndex(node_id) };
    if (!index.isValid())
        return;

    auto* node { static_cast<Node*>(index.internalPointer()) };
    if (!node)
        return;

    if (node->name == name)
        return;

    node->name = name;
    node->version = version;

    UpdateSubtreePath(node);
    const auto leaf_ids { ExtractLeafIds(node) };
    SyncLeafModel(leaf_ids);

    const int column { std::to_underlying(NodeEnum::kName) };
    const int row { index.row() };

    EmitDataChanged(row, row, column, column, index.parent());
    emit SUpdateName(node->id, node->name, node->kind == NodeKind::kBranch);
}

bool TreeModelManagement::moveRows(const QModelIndex& sourceParent, int sourceRow, int count, const QModelIndex& destinationParent, int destinationChild)
{
    if (sourceParent == destinationParent) {
        qWarning() << "moveRows: same parent move is not supported";
        return false;
    }

    auto* source_parent { GetNodeByIndex(sourceParent) };
    auto* destination_parent { GetNodeByIndex(destinationParent) };

    Q_ASSERT_X(source_parent, "TreeModelManagement::moveRows", "Source parent is null");
    Q_ASSERT_X(destination_parent, "TreeModelManagement::moveRows", "Destination parent is null");
    Q_ASSERT_X(count == 1, "TreeModelManagement::moveRows", "Only single-row move is supported");
    Q_ASSERT_X(sourceRow >= 0 && sourceRow < source_parent->children.size(), "TreeModelManagement::moveRows", "Source row is out of bounds");
    Q_ASSERT_X(destinationChild >= 0 && destinationChild <= destination_parent->children.size(), "TreeModelManagement::moveRows",
        "Destination child is out of bounds");

    if (!beginMoveRows(sourceParent, sourceRow, sourceRow, destinationParent, destinationChild)) {
        qWarning() << "moveRows: beginMoveRows failed - invalid move operation";
        return false;
    }

    auto* node { source_parent->children.takeAt(sourceRow) };
    if (!node) {
        qCritical() << "moveRows: Node extraction failed!";
        return false;
    }

    const node::Delta delta_source {
        .initial = -node->initial_total,
        .final = -node->final_total,
    };

    const auto ids_source { UpdateAncestorTotal(node, delta_source) };

    destination_parent->children.insert(destinationChild, node);
    node->parent = destination_parent;

    const node::Delta delta_destination {
        .initial = node->initial_total,
        .final = node->final_total,
    };

    auto ids_destination { UpdateAncestorTotal(node, delta_destination) };
    endMoveRows();

    EmitNumericChanged(ids_destination.unite(ids_source));

    UpdateSubtreePath(node);
    const auto leaf_ids { ExtractLeafIds(node) };
    SyncLeafModel(leaf_ids);

    emit SUpdateName(node->id, node->name, node->kind == NodeKind::kBranch);

    return true;
}

ItemModel* TreeModelManagement::PathModel(QWidget* parent) const
{
    auto* model { new ItemModel(parent) };

    QHash<QUuid, QString> paths {};
    paths.reserve(leaf_path_.size() + branch_path_.size());

    paths.insert(leaf_path_);
    paths.insert(branch_path_);

    model->Rebuild(paths);

    return model;
}

void TreeModelManagement::UpdateSeparator(CString& old_separator, CString& new_separator)
{
    Q_ASSERT(!new_separator.isEmpty());
    Q_ASSERT(!old_separator.isEmpty());

    if (old_separator == new_separator)
        return;

    auto update_path_separator = [&](QHash<QUuid, QString>& source_path) {
        for (auto& path : source_path)
            path.replace(old_separator, new_separator);
    };

    update_path_separator(leaf_path_);
    update_path_separator(branch_path_);

    leaf_model_->SetSeparator(old_separator, new_separator);
}

void TreeModelManagement::SearchName(QList<Node*>& node_list, CString& name) const
{
    if (name.isEmpty())
        return;

    for (const auto& [id, node_ptr] : node_hash_.asKeyValueRange()) {
        if (!node_ptr)
            continue;

        if (node_ptr->name.contains(name, Qt::CaseInsensitive)) {
            node_list.emplaceBack(node_ptr);
        }
    }
}

void TreeModelManagement::SearchTag(QList<Node*>& node_list, const QSet<QString>& tag_set) const
{
    if (tag_set.isEmpty())
        return;

    for (const auto& [id, node] : node_hash_.asKeyValueRange()) {
        Q_ASSERT(node && "TreeModelManagement::SearchTag encountered null node in cache");

        const QStringList& tags { node->tag };

        if (std::any_of(tags.cbegin(), tags.cend(), [&tag_set](const QString& tag_id) { return tag_set.contains(tag_id); })) {
            node_list.emplaceBack(node);
        }
    }
}

QString TreeModelManagement::Path(QUuid node_id) const
{
    if (auto it = leaf_path_.constFind(node_id); it != leaf_path_.constEnd())
        return it.value();

    if (auto it = branch_path_.constFind(node_id); it != branch_path_.constEnd())
        return it.value();

    return {};
}

QSortFilterProxyModel* TreeModelManagement::ExcludeId(QUuid node_id, QObject* parent) const
{
    auto* model { new ExcludeIdFilterModel(node_id, parent) };
    model->setSourceModel(leaf_model_);
    return model;
}

QSortFilterProxyModel* TreeModelManagement::IncludeUnit(NodeUnit unit)
{
    if (auto* model = unit_filter_models_.value(unit, nullptr))
        return model;

    auto it = unit_filter_groups_.constFind(unit);
    Q_ASSERT(it != unit_filter_groups_.cend());
    if (it == unit_filter_groups_.cend())
        return nullptr;

    auto* model { new IncludeSetFilterModel(it.value(), this) };
    model->setSourceModel(leaf_model_);

    unit_filter_models_.insert(unit, model);
    return model;
}

QSet<QUuid> TreeModelManagement::UpdateAncestorTotal(Node* node, const node::Delta& delta) const
{
    QSet<QUuid> affected_ids {};

    if (!node || node == root_)
        return affected_ids;

    if (!node->parent || node->parent == root_)
        return affected_ids;

    if (delta.IsNull())
        return affected_ids;

    const auto unit { node->unit };
    const bool direction_rule { node->direction_rule };

    // NOTE: When ancestor nodes receive deltas from a leaf node,
    // the adjustment rule is different from leaf calculation:
    // - If the ancestor has the same direction rule as the leaf, add the delta.
    // - If the ancestor has the opposite direction rule, subtract the delta.
    for (Node* current = node->parent; current && current != root_; current = current->parent) {
        if (current->unit != unit)
            continue;

        const int multiplier { current->direction_rule == direction_rule ? 1 : -1 };

        current->final_total += multiplier * delta.final;
        current->initial_total += multiplier * delta.initial;

        affected_ids.insert(current->id);
    }

    return affected_ids;
}

void TreeModelManagement::InitAncestorTotal(Node* node, const node::Delta& delta) const
{
    if (!node || !node->parent)
        return;

    if (delta.IsNull())
        return;

    const auto unit { node->unit };
    const bool direction_rule { node->direction_rule };

    // - If the ancestor has the same direction rule as the leaf, add the delta.
    // - If the ancestor has the opposite direction rule, subtract the delta.
    for (Node* current = node->parent; current; current = current->parent) {
        if (current->unit != unit)
            continue;

        const int multiplier { current->direction_rule == direction_rule ? 1 : -1 };

        current->final_total += multiplier * delta.final;
        current->initial_total += multiplier * delta.initial;
    }
}

void TreeModelManagement::SyncTree(const QJsonObject& data)
{
    QHash<QUuid, Node*> new_hash {};
    QHash<QUuid, QString> new_leaf_path {};
    QHash<QUuid, QString> new_branch_path {};

    BuildTreeData(data, new_hash, new_leaf_path, new_branch_path);

    beginResetModel();

    node_hash_ = std::move(new_hash);
    leaf_path_ = std::move(new_leaf_path);
    branch_path_ = std::move(new_branch_path);

    path::AttachRootNodes(node_hash_, root_);
    node::SortSubtree(root_, [](const Node* lhs, const Node* rhs) { return utils::CompareString(lhs->name, rhs->name, Qt::AscendingOrder); });

    InitLeafData();

    endResetModel();
}

void TreeModelManagement::BuildTreeData(
    const QJsonObject& data, QHash<QUuid, Node*>& node_hash, QHash<QUuid, QString>& leaf_path, QHash<QUuid, QString>& branch_path)
{
    const QJsonArray node_array = data.value(kNodeArray).toArray();
    const QJsonArray path_array = data.value(kPathArray).toArray();

    node_hash.reserve(node_array.size());

    for (const auto& value : node_array) {
        Q_ASSERT(value.isObject());

        auto* node { NodePool::Instance().Allocate(section_) };
        node->ReadJson(value.toObject());

        node_hash.insert(node->id, node);
    }

    const auto paths { path::Parse(path_array) };
    path::BuildHierarchy(node_hash, paths);

    for (auto* node : std::as_const(node_hash)) {
        const QString path { path::Build(node, separator_) };

        switch (node->kind) {
        case NodeKind::kBranch:
            branch_path.insert(node->id, path);
            break;

        case NodeKind::kLeaf:
            if (node->status == NodeStatus::kActive)
                leaf_path.insert(node->id, path);

            const node::Delta delta {
                .initial = node->initial_total,
                .final = node->final_total,
            };

            InitAncestorTotal(node, delta);
            break;
        }
    }

    qDebug() << kSectionString.value(section_) << "nodes:" << node_hash.size() << "," << "leaf paths:" << leaf_path.size() << ","
             << "branch paths:" << branch_path.size();
}

void TreeModelManagement::RegisterNode(Node* node)
{
    // NOTE: Unlike UnregisterPath, RegisterPath does not call
    // UpdateAncestorTotal here. Newly inserted nodes in this section
    // (Finance/Task/Inventory/Partner) are always created
    // with empty/default totals — values are filled in later by the user
    // — so there is nothing meaningful to propagate to ancestors at
    // registration time. Ancestor totals only need to be adjusted when a
    // node with actual data is removed (see UnregisterPath).

    const auto path { path::Build(node, root_, separator_) };
    const auto node_id { node->id };
    const auto node_unit { node->unit };

    switch (node->kind) {
    case NodeKind::kBranch:
        branch_path_.insert(node_id, path);
        break;
    case NodeKind::kLeaf:
        leaf_path_.insert(node_id, path);
        leaf_model_->AppendItem(node_id, path);
        UnitSetInsert(node_id, node_unit);

        SyncFilterModel(node_unit);
        break;
    }
}

void TreeModelManagement::UnregisterNode(Node* node, Node* parent_node)
{
    // NOTE: A leaf node being removed may already carry real data
    // (initial_total/final_total), so its contribution must be reversed
    // from all ancestors via UpdateAncestorTotal (negated deltas) before
    // the node is dropped from the path index.

    const auto node_id { node->id };
    const auto node_unit { node->unit };

    switch (node->kind) {
    case NodeKind::kBranch: {
        for (auto* child : std::as_const(node->children)) {
            child->parent = parent_node;
            parent_node->children.emplace_back(child);
        }

        UpdateSubtreePath(node);
        const auto leaf_ids { ExtractLeafIds(node) };
        SyncLeafModel(leaf_ids);

        branch_path_.remove(node_id);
        emit SUpdateName(node_id, node->name, true);
    } break;
    case NodeKind::kLeaf: {
        leaf_path_.remove(node_id);
        leaf_model_->RemoveItem(node_id);
        UnitSetRemove(node_id, node_unit);

        const node::Delta delta {
            .initial = -node->initial_total,
            .final = -node->final_total,
        };

        const auto ids { UpdateAncestorTotal(node, delta) };
        EmitNumericChanged(ids);
        SyncFilterModel(node_unit);

        emit SFreeWidget(section_, node_id);
    } break;
    }
}
