#include "auditmodel.h"

#include "global/resourcepool.h"
#include "utils/templateutils.h"

namespace audit {

Model::Model(const QStringList& header, QObject* parent)
    : QAbstractItemModel(parent)
    , header_ { header }
{
}

QVariant Model::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return {};

    if (section < 0 || section >= header_.size())
        return {};

    return header_.at(section);
}

QModelIndex Model::index(int row, int column, const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    return createIndex(row, column, list_.at(row));
}

QVariant Model::data(const QModelIndex& index, int role) const
{
    if (!index.isValid())
        return QVariant();

    const auto* row { static_cast<Row*>(index.internalPointer()) };
    const RowField column { index.column() };

    if (role == kRawJsonRole) {
        if (column == RowField::kBefore)
            return row->before;

        if (column == RowField::kAfter)
            return row->after;
    }

    if (role == Qt::ToolTipRole) {
        if (column == RowField::kUsername && !row->name.isEmpty())
            return row->name;

        return QVariant();
    }

    if (role != Qt::DisplayRole)
        return QVariant();

    switch (column) {
    case RowField::kTargetId:
        return row->target_id;
    case RowField::kUsername:
        return row->username;
    case RowField::kCreatedTime:
        return row->created_time;
    case RowField::kTargetCode:
        return row->target_code;
    case RowField::kBefore:
        return row->before_compact;
    case RowField::kAfter:
        return row->after_compact;
    case RowField::kTargetOperation:
        return row->target_operation;
    case RowField::kTargetType:
        return row->target_type;
    case RowField::kLhsNodeName:
        return row->lhs_node_name;
    case RowField::kRhsNodeName:
        return row->rhs_node_name;
    case RowField::kTargetField:
        return row->target_field;
    }
}

void Model::Rebuild(const QJsonArray& array)
{
    if (array.isEmpty()) {
        qDebug() << Q_FUNC_INFO << "Received empty array";
    }

    // Parse outside the reset block
    QList<Row*> new_list {};
    new_list.reserve(array.size());

    for (const auto& value : array) {
        Q_ASSERT(value.isObject());

        auto* entry { ResourcePool<Row>::Instance().Allocate() };
        entry->ReadJson(value.toObject());
        new_list.emplaceBack(entry);
    }

    std::ranges::sort(new_list, [](const auto* lhs, const auto* rhs) { return utils::CompareMember(lhs, rhs, &Row::created_time, Qt::AscendingOrder); });

    // Keep reset block as short as possible
    beginResetModel();

    ResourcePool<Row>::Instance().Recycle(list_);
    list_ = std::move(new_list);

    endResetModel();
}

}
