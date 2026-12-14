#include "tablemodelsingle.h"

#include "enum/entryenum.h"
#include "utils/entryutils.h"

QModelIndex TableModelSingle::index(int row, int column, const QModelIndex& parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    return createIndex(row, column, entry_list_.at(row));
}

QModelIndex TableModelSingle::GetIndex(QUuid entry_id) const
{
    int row { 0 };

    for (const auto* entry : entry_list_) {
        if (entry->id == entry_id) {
            return index(row, 0);
        }
        ++row;
    }

    return QModelIndex();
}

void TableModelSingle::MarkEntries(MarkOperation operation)
{
    if (entry_list_.isEmpty())
        return;

    for (auto* entry : std::as_const(entry_list_)) {
        switch (operation) {
        case MarkOperation::kMark:
            entry->mark_status = std::to_underlying(MarkStatus::kMarked);
            break;
        case MarkOperation::kUnmark:
            entry->mark_status = std::to_underlying(MarkStatus::kUnmarked);
            break;
        }
    }

    const int column { entry::MarkStatusColumn(section_) };
    EmitDataChanged(0, rowCount() - 1, column, column);
}
