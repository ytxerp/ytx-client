#include "tablemodelf.h"

#include "component/constant.h"
#include "utils/entryutils.h"

TableModelF::TableModelF(CTableModelArg& arg, QObject* parent)
    : TableModelDouble { arg, parent }
{
}

QVariant TableModelF::data(const QModelIndex& index, int role) const
{
    if (!index.isValid())
        return QVariant();

    if (role != Qt::DisplayRole && role != Qt::EditRole)
        return QVariant();

    const EntryEnumF column { index.column() };
    auto* d_shadow { static_cast<EntryShadowF*>(index.internalPointer()) };

    switch (column) {
    case EntryEnumF::kIssuedTime:
        return *d_shadow->issued_time;
    case EntryEnumF::kLhsNode:
        return *d_shadow->lhs_node;
    case EntryEnumF::kCode:
        return *d_shadow->code;
    case EntryEnumF::kLhsRate:
        return *d_shadow->lhs_rate;
    case EntryEnumF::kDescription:
        return *d_shadow->description;
    case EntryEnumF::kRhsNode:
        return *d_shadow->rhs_node;
    case EntryEnumF::kMarkStatus:
        return *d_shadow->mark_status;
    case EntryEnumF::kDocument:
        return *d_shadow->document;
    case EntryEnumF::kTag:
        return *d_shadow->tag;
    case EntryEnumF::kDebit:
        return *d_shadow->lhs_debit;
    case EntryEnumF::kCredit:
        return *d_shadow->lhs_credit;
    case EntryEnumF::kBalance:
        return d_shadow->balance;
    case EntryEnumF::kCashKind:
        return std::to_underlying(*d_shadow->cash_kind);
    case EntryEnumF::kLockStatus:
        return *d_shadow->lock_status;
    }
}

bool TableModelF::setData(const QModelIndex& index, const QVariant& value, int role)
{
    if (!index.isValid() || role != Qt::EditRole)
        return false;

    if (data(index, role) == value)
        return false;

    auto* shadow { static_cast<EntryShadow*>(index.internalPointer()) };

    const QUuid id { *shadow->id };
    auto& update { pending_updates_[id] };
    update.entry = shadow->entry;
    auto& changes { update.changes };

    const EntryEnumF column { index.column() };
    const int row { index.row() };

    switch (column) {
    case EntryEnumF::kIssuedTime:
        entry::UpdateShadowIssuedTime(changes, shadow, kIssuedTime, value.toDateTime(), &EntryShadow::issued_time, [this, id]() { RestartTimer(id); });
        break;
    case EntryEnumF::kCode:
        entry::UpdateShadowField(changes, shadow, kCode, value.toString(), &EntryShadow::code, [this, id]() { RestartTimer(id); });
        break;
    case EntryEnumF::kMarkStatus:
        entry::UpdateShadowField(changes, shadow, kMarkStatus, value.toInt(), &EntryShadow::mark_status, [this, id]() { RestartTimer(id); });
        break;
    case EntryEnumF::kLockStatus:
        UpdateLocked(shadow, value.toBool());
        break;
    case EntryEnumF::kDescription:
        entry::UpdateShadowField(changes, shadow, kDescription, value.toString(), &EntryShadow::description, [this, id]() { RestartTimer(id); });
        break;
    case EntryEnumF::kDocument:
        entry::UpdateShadowStringList(changes, shadow, kDocument, value.toStringList(), &EntryShadow::document, [this, id]() { RestartTimer(id); });
        break;
    case EntryEnumF::kTag:
        entry::UpdateShadowStringList(changes, shadow, kTag, value.toStringList(), &EntryShadow::tag, [this, id]() { RestartTimer(id); });
        break;
    case EntryEnumF::kLhsRate:
        UpdateRate(shadow, value.toDouble());
        break;
    case EntryEnumF::kRhsNode:
        UpdateLinkedNode(shadow, value.toUuid(), row);
        break;
    case EntryEnumF::kDebit:
        UpdateNumeric(shadow, value.toDouble(), NumericSide::kDebit);
        break;
    case EntryEnumF::kCredit:
        UpdateNumeric(shadow, value.toDouble(), NumericSide::kCredit);
        break;
    case EntryEnumF::kCashKind: {
        auto* d_shadow { static_cast<EntryShadowF*>(shadow) };

        const int raw { value.toInt() };
        const auto cash_kind { static_cast<finance::CashKind>(raw) };

        *d_shadow->cash_kind = cash_kind;
        changes.insert(kCashKind, raw);
        RestartTimer(id);
        break;
    }
    case EntryEnumF::kLhsNode:
    case EntryEnumF::kBalance:
        return false;
    }

    emit dataChanged(index, index, { Qt::DisplayRole, Qt::EditRole });
    return true;
}

void TableModelF::sort(int column, Qt::SortOrder order)
{
    const EntryEnumF e_column { column };
    if (e_column == EntryEnumF::kBalance)
        return;

    auto Compare = [order, e_column](const EntryShadow* lhs, const EntryShadow* rhs) -> bool {
        auto* d_lhs { DerivedPtr<EntryShadowF>(lhs) };
        auto* d_rhs { DerivedPtr<EntryShadowF>(rhs) };

        switch (e_column) {
        case EntryEnumF::kCode:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::code, order);
        case EntryEnumF::kDescription:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::description, order);
        case EntryEnumF::kIssuedTime:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::issued_time, order);
        case EntryEnumF::kLhsRate:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::lhs_rate, order);
        case EntryEnumF::kRhsNode:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::rhs_node, order);
        case EntryEnumF::kMarkStatus:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::mark_status, order);
        case EntryEnumF::kDocument:
            return (order == Qt::AscendingOrder) ? (lhs->document->size() < rhs->document->size()) : (lhs->document->size() > rhs->document->size());
        case EntryEnumF::kTag:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::tag, order);
        case EntryEnumF::kDebit:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::lhs_debit, order);
        case EntryEnumF::kCredit:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::lhs_credit, order);
        case EntryEnumF::kCashKind:
            return utils::CompareShadowMember(d_lhs, d_rhs, &EntryShadowF::cash_kind, order);
        case EntryEnumF::kLockStatus:
            return utils::CompareShadowMember(lhs, rhs, &EntryShadow::lock_status, order);
        case EntryEnumF::kLhsNode:
        case EntryEnumF::kBalance:
            return false;
        }
    };

    emit layoutAboutToBeChanged();
    std::ranges::sort(shadow_list_, Compare);
    emit layoutChanged();

    AccumulateBalance(0);
}

Qt::ItemFlags TableModelF::flags(const QModelIndex& index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    auto flags { QAbstractItemModel::flags(index) };

    auto* shadow { static_cast<EntryShadow*>(index.internalPointer()) };
    if (*shadow->sync_state == SyncState::kDeleting)
        return flags & ~Qt::ItemIsEditable;

    const EntryEnumF column { index.column() };

    switch (column) {
    case EntryEnumF::kBalance:
    case EntryEnumF::kDocument:
    case EntryEnumF::kTag:
    case EntryEnumF::kMarkStatus:
    case EntryEnumF::kLockStatus:
    case EntryEnumF::kLhsNode:
        flags &= ~Qt::ItemIsEditable;
        break;
    case EntryEnumF::kIssuedTime:
    case EntryEnumF::kLhsRate:
    case EntryEnumF::kRhsNode:
    case EntryEnumF::kCode:
    case EntryEnumF::kDescription:
    case EntryEnumF::kCashKind:
    case EntryEnumF::kDebit:
    case EntryEnumF::kCredit:
        flags |= Qt::ItemIsEditable;
        break;
    }

    return flags;
}
