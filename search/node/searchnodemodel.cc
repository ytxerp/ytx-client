#include "searchnodemodel.h"

#include <QJsonArray>

#include "tree/model/treemodelmanagement.h"
#include "utils/tagutils.h"

namespace search {

NodeModel::NodeModel(Section section, const QStringList& header, CTreeModel* tree_model, const QHash<QUuid, tag::Row>& tag_hash, QObject* parent)
    : QAbstractItemModel { parent }
    , section_ { section }
    , header_ { header }
    , tree_model_ { tree_model }
    , tag_hash_ { tag_hash }
{
}

QModelIndex NodeModel::index(int row, int column, const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    return createIndex(row, column, list_.at(row));
}

QVariant NodeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    if (section < 0 || section >= header_.size())
        return {};

    return header_.at(section);
}

void NodeModel::Search(QUuid /*widget_id*/, const QString& text)
{
    // Prepare the result list (do not modify the model yet)
    QList<Node*> results {};

    const QString trimmed { text.trimmed() };

    if (!trimmed.isEmpty()) {
        // Parse search input into text and tag set
        const auto query { tag::ParseSearchQuery(trimmed, tag_hash_) };
        auto* tree_model { static_cast<const TreeModelManagement*>(tree_model_) };

        if (!query.tags.isEmpty()) {
            // Tag search has higher priority
            tree_model->SearchTag(results, query.tags);
        } else if (!query.text.isEmpty()) {
            // Search by description text if no tags
            tree_model->SearchName(results, query.text);
        }
    }

    // Update the model in one step
    beginResetModel();
    list_ = std::move(results); // Move results to avoid copying
    endResetModel();
}
}
