#include "treemodeli.h"

#include "utils/nodeutils.h"

TreeModelI::TreeModelI(Section section, const QStringList& header, CString& separator, QObject* parent)
    : TreeModelManagement(section, header, separator, parent)
{
    InitUnitFilters({ NodeUnit::IPosition, NodeUnit::IItem });
}

void TreeModelI::sort(int column, Qt::SortOrder order)
{
    const NodeEnumI e_column { column };

    auto Compare = [e_column, order](const Node* lhs, const Node* rhs) -> bool {
        auto* d_lhs { DerivedPtr<NodeI>(lhs) };
        auto* d_rhs { DerivedPtr<NodeI>(rhs) };

        switch (e_column) {
        case NodeEnumI::kName:
            return utils::CompareMember(lhs, rhs, &Node::name, order);
        case NodeEnumI::kCode:
            return utils::CompareMember(lhs, rhs, &Node::code, order);
        case NodeEnumI::kDescription:
            return utils::CompareMember(lhs, rhs, &Node::description, order);
        case NodeEnumI::kDirectionRule:
            return utils::CompareMember(lhs, rhs, &Node::direction_rule, order);
        case NodeEnumI::kKind:
            return utils::CompareMember(lhs, rhs, &Node::kind, order);
        case NodeEnumI::kUnit:
            return utils::CompareMember(lhs, rhs, &Node::unit, order);
        case NodeEnumI::kColor:
            return utils::CompareColor(lhs, rhs, order);
        case NodeEnumI::kCommission:
            return utils::CompareMember(d_lhs, d_rhs, &NodeI::commission, order);
        case NodeEnumI::kUnitPrice:
            return utils::CompareMember(d_lhs, d_rhs, &NodeI::unit_price, order);
        case NodeEnumI::kInitialTotal:
            return utils::CompareMember(lhs, rhs, &Node::initial_total, order);
        case NodeEnumI::kFinalTotal:
            return utils::CompareMember(lhs, rhs, &Node::final_total, order);
        case NodeEnumI::kTag:
            return utils::CompareMember(lhs, rhs, &Node::tag, order);
        case NodeEnumI::kDocument:
            return (order == Qt::AscendingOrder) ? (d_lhs->document.size() < d_rhs->document.size()) : (d_lhs->document.size() > d_rhs->document.size());
        }
    };

    emit layoutAboutToBeChanged();
    node::SortSubtree(root_, Compare);
    emit layoutChanged();
}

QVariant TreeModelI::data(const QModelIndex& index, int role) const
{
    if (!index.isValid())
        return QVariant();

    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();

    auto* d_node { static_cast<NodeI*>(index.internalPointer()) };
    Q_ASSERT(d_node != nullptr);

    const NodeEnumI column { index.column() };

    switch (column) {
    case NodeEnumI::kName:
        return d_node->name;
    case NodeEnumI::kCode:
        return d_node->code;
    case NodeEnumI::kTag:
        return d_node->tag;
    case NodeEnumI::kDescription:
        return d_node->description;
    case NodeEnumI::kDirectionRule:
        return d_node->direction_rule;
    case NodeEnumI::kKind:
        return std::to_underlying(d_node->kind);
    case NodeEnumI::kUnit:
        return std::to_underlying(d_node->unit);
    case NodeEnumI::kColor:
        return d_node->color;
    case NodeEnumI::kCommission:
        return d_node->commission;
    case NodeEnumI::kUnitPrice:
        return d_node->unit_price;
    case NodeEnumI::kInitialTotal:
        return d_node->initial_total;
    case NodeEnumI::kFinalTotal:
        return d_node->final_total;
    case NodeEnumI::kDocument:
        return d_node->document;
    }
}

bool TreeModelI::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole)
        return false;

    if (data(index, role) == value)
        return false;

    auto* node { static_cast<Node*>(index.internalPointer()) };
    auto* d_node { static_cast<NodeI*>(node) };

    Q_ASSERT(node != nullptr);
    Q_ASSERT(d_node != nullptr);

    const QUuid id { node->id };
    auto& update { pending_updates_[id] };
    update.node = node;
    auto& changes { update.changes };

    const NodeEnumI column { index.column() };

    switch (column) {
    case NodeEnumI::kCode:
        node::UpdateField(changes, node, kCode, value.toString(), &Node::code, [id, this]() { RestartTimer(id); });
        break;
    case NodeEnumI::kDescription:
        node::UpdateField(changes, node, kDescription, value.toString(), &Node::description, [id, this]() { RestartTimer(id); });
        break;
    case NodeEnumI::kTag:
        node::UpdateStringList(changes, node, kTag, value.toStringList(), &Node::tag, [id, this]() { RestartTimer(id); });
        break;
    case NodeEnumI::kDirectionRule:
        RequestDirectionRule(node, value.toBool());
        break;
    case NodeEnumI::kColor:
        node::UpdateField(changes, node, kColor, value.toString(), &Node::color, [id, this]() { RestartTimer(id); });
        break;
    case NodeEnumI::kCommission:
        node::UpdateDouble(changes, d_node, kCommission, value.toDouble(), &NodeI::commission, [id, this]() { RestartTimer(id); });
        break;
    case NodeEnumI::kUnitPrice:
        node::UpdateDouble(changes, d_node, kUnitPrice, value.toDouble(), &NodeI::unit_price, [id, this]() { RestartTimer(id); });
        break;
    case NodeEnumI::kDocument:
        node::UpdateStringList(changes, node, kDocument, value.toStringList(), &Node::document, [id, this]() { RestartTimer(id); });
        break;
    case NodeEnumI::kName:
    case NodeEnumI::kKind:
    case NodeEnumI::kUnit:
    case NodeEnumI::kInitialTotal:
    case NodeEnumI::kFinalTotal:
        return false;
    }

    emit dataChanged(index, index, { Qt::DisplayRole, Qt::EditRole });
    return true;
}

Qt::ItemFlags TreeModelI::flags(const QModelIndex& index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    auto flags { QAbstractItemModel::flags(index) };

    auto* node { static_cast<Node*>(index.internalPointer()) };
    if (node->sync_state == SyncState::kDeleting)
        return flags & ~Qt::ItemIsEditable;

    const NodeEnumI column { index.column() };

    switch (column) {
    case NodeEnumI::kName:
        flags |= Qt::ItemIsDragEnabled | Qt::ItemIsDropEnabled;
        flags &= ~Qt::ItemIsEditable;
        break;
    case NodeEnumI::kInitialTotal:
    case NodeEnumI::kFinalTotal:
    case NodeEnumI::kColor:
    case NodeEnumI::kTag:
    case NodeEnumI::kKind:
    case NodeEnumI::kUnit:
    case NodeEnumI::kDocument:
    case NodeEnumI::kDirectionRule:
        flags &= ~Qt::ItemIsEditable;
        break;
    case NodeEnumI::kCode:
    case NodeEnumI::kDescription:
    case NodeEnumI::kUnitPrice:
    case NodeEnumI::kCommission:
        flags |= Qt::ItemIsEditable;
        break;
    }

    return flags;
}

void TreeModelI::MergeNode(QUuid source_id, QUuid target_id)
{
    auto* source { GetNode(source_id) };
    auto* target { GetNode(target_id) };

    if (!source || !target)
        return;

    const node::Delta delta {
        .initial = source->initial_total,
        .final = source->final_total,
    };

    target->initial_total += delta.initial;
    target->final_total += delta.final;

    auto ids { UpdateAncestorTotal(target, delta) };
    ids.insert(target_id);

    EmitNumericChanged(ids);

    DeleteNode(source_id);
}
