#include "treemodelbusiness.h"

#include "component/constantwebsocket.h"
#include "global/nodepool.h"
#include "utils/nodeutils.h"
#include "utils/pathutils.h"
#include "websocket/jsongen.h"
#include "websocket/websocket.h"

void TreeModelBusiness::UpdateName(QUuid node_id, const QString& name, int version)
{
    const auto index { GetIndex(node_id) };
    if (!index.isValid())
        return;

    auto* node { static_cast<Node*>(index.internalPointer()) };
    if (!node)
        return;

    if (node->kind != NodeKind::kBranch)
        return;

    if (node->name == name)
        return;

    node->name = name;
    node->version = version;

    const int column { std::to_underlying(NodeEnum::kName) };
    const int row { index.row() };

    EmitDataChanged(row, row, column, column, index.parent());
}

void TreeModelBusiness::Reset()
{
    FlushTimers();

    beginResetModel();

    NodePool::Instance().Recycle(node_hash_, section_);
    root_->children.clear();

    endResetModel();
}

bool TreeModelBusiness::EnsureNode(QUuid node_id) const
{
    if (node_hash_.contains(node_id))
        return true;

    const auto message { JsonGen::NodeFetch(section_, node_id) };
    WebSocket::Instance()->SendMessage(WsKey::kNodeFetch, message);

    return false;
}

void TreeModelBusiness::SyncTree(const QJsonObject& data)
{
    QHash<QUuid, Node*> new_hash {};

    BuildTreeData(data, new_hash);
    InitTreeData(new_hash);

    beginResetModel();

    NodePool::Instance().Recycle(node_hash_, section_);
    root_->children.clear();

    node_hash_ = std::move(new_hash);

    path::AttachRootNodes(node_hash_, root_);
    node::SortSubtree(root_, [](const Node* lhs, const Node* rhs) { return utils::CompareString(lhs->name, rhs->name, Qt::AscendingOrder); });

    endResetModel();
}

void TreeModelBusiness::BuildTreeData(const QJsonObject& data, QHash<QUuid, Node*>& node_hash)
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

    qDebug() << kSectionString.value(section_) << "nodes:" << node_hash.size();
}

void TreeModelBusiness::UnregisterNode(Node* node, Node* parent_node)
{
    const auto node_id { node->id };
    auto* d_node { DerivedPtr<NodeO>(node) };
    const NodeKind kind { d_node->kind };

    switch (kind) {
    case NodeKind::kBranch:
        for (auto* child : std::as_const(node->children)) {
            child->parent = parent_node;
            parent_node->children.emplace_back(child);
        }

        break;
    case NodeKind::kLeaf:
        emit SFreeWidget(section_, node_id);
        break;
    }
}
