#include "entryhub.h"

#include <QJsonArray>

#include "component/constant.h"
#include "enum/statusenum.h"
#include "global/entrypool.h"
#include "utils/entryutils.h"

EntryHub::EntryHub(Section section, QObject* parent)
    : QObject(parent)
    , section_ { section }
{
}

EntryHub::~EntryHub() { Reset(); }

void EntryHub::DeleteDoubleLeaf(const QHash<QUuid, QSet<QUuid>>& leaf_entry)
{
    emit SDeleteEntryHash(leaf_entry);

    // Recycle entry resources
    for (auto it = leaf_entry.constBegin(); it != leaf_entry.constEnd(); ++it) {
        const QSet<QUuid>& entry_set = it.value();
        for (QUuid entry_id : entry_set) {
            EntryPool::Instance().Recycle(entry_cache_.take(entry_id), section_);
        }
    }
}

void EntryHub::UpdateEntryRate(QUuid entry_id, const QJsonObject& update, InputSide /*input_side*/, int version)
{
    auto it = entry_cache_.constFind(entry_id);
    if (it != entry_cache_.constEnd()) {
        auto* d_entry = static_cast<Entry*>(it.value());

        d_entry->version = version;

        d_entry->lhs_rate = update[kLhsRate].toString().toDouble();
        d_entry->rhs_rate = update[kRhsRate].toString().toDouble();

        const int unit_cost { std::to_underlying(EntryEnum::kLhsRate) };

        emit SRefreshField(d_entry->lhs_node, entry_id, unit_cost, unit_cost);
        emit SRefreshField(d_entry->rhs_node, entry_id, unit_cost, unit_cost);
    }
}

void EntryHub::CompleteEntry(QUuid id, const QJsonObject& row, int version)
{
    auto it = entry_cache_.constFind(id);
    if (it == entry_cache_.constEnd())
        return;

    auto* entry = it.value();

    entry->rhs_rate = row[kRhsRate].toString().toDouble();
    entry->rhs_debit = row[kRhsDebit].toString().toDouble();
    entry->rhs_credit = row[kRhsCredit].toString().toDouble();

    entry->version = version;
    entry->sync_state = SyncState::kSynced;

    emit SUpdateBalance(entry->lhs_node, id);
    emit SUpdateBalance(entry->rhs_node, id);
}

void EntryHub::UpdateEntryNumeric(QUuid entry_id, const QJsonObject& update, int version)
{
    auto it = entry_cache_.constFind(entry_id);
    if (it != entry_cache_.constEnd()) {
        auto* entry = it.value();

        entry->version = version;

        entry->lhs_debit = update[kLhsDebit].toString().toDouble();
        entry->lhs_credit = update[kLhsCredit].toString().toDouble();
        entry->rhs_debit = update[kRhsDebit].toString().toDouble();
        entry->rhs_credit = update[kRhsCredit].toString().toDouble();

        QUuid rhs_id { entry->rhs_node };
        QUuid lhs_id { entry->lhs_node };

        emit SUpdateBalance(rhs_id, entry_id);
        emit SUpdateBalance(lhs_id, entry_id);
    }
}

void EntryHub::Reset() { EntryPool::Instance().Recycle(entry_cache_, section_); }

void EntryHub::InsertEntry(const QJsonObject& data)
{
    auto* entry = EntryPool::Instance().Allocate(section_);
    entry->ReadJson(data);

    entry_cache_.insert(entry->id, entry);

    emit SAttachEntry(entry->lhs_node, entry);
    emit SAttachEntry(entry->rhs_node, entry);
}

void EntryHub::DeleteEntry(QUuid entry_id)
{
    auto it = entry_cache_.constFind(entry_id);
    if (it == entry_cache_.constEnd()) {
        return;
    }

    auto* entry = it.value();

    emit SDetachEntry(entry->lhs_node, entry_id);
    emit SDetachEntry(entry->rhs_node, entry_id);

    entry_cache_.erase(it);
    EntryPool::Instance().Recycle(entry, section_);
}

void EntryHub::UpdateEntry(QUuid id, const QJsonObject& update, int version)
{
    auto it = entry_cache_.constFind(id);
    if (it != entry_cache_.constEnd()) {
        auto* entry = it.value();

        entry->ReadJson(update);
        entry->version = version;
        entry->sync_state = SyncState::kSynced;

        const auto [start, end] = entry::CacheColumnRange(section_);

        emit SRefreshField(entry->lhs_node, id, start, end);
        emit SRefreshField(entry->rhs_node, id, start, end);
    };
}

void EntryHub::UpdateVersion(QUuid id, int version)
{
    auto it = entry_cache_.find(id);
    if (it != entry_cache_.end()) {
        auto* entry { it.value() };
        entry->sync_state = SyncState::kSynced;
        entry->version = version;
    }
}

void EntryHub::UpdateEntryLinkedNode(QUuid id, const QJsonObject& update, InputSide input_side)
{
    Entry* entry {};

    const auto field { input_side == InputSide::kRhs ? kRhsNode : kLhsNode };
    const QUuid new_node_id { update.value(field).toString() };

    auto it = entry_cache_.constFind(id);
    if (it != entry_cache_.constEnd()) {
        entry = it.value();

        const int version { update.value(kVersion).toInt() };
        entry->version = version;

        QUuid old_node_id {};
        QUuid lhs_node {};

        switch (input_side) {
        case InputSide::kRhs:
            old_node_id = entry->rhs_node;
            lhs_node = entry->lhs_node;
            entry->rhs_node = new_node_id;
            break;

        case InputSide::kLhs:
            old_node_id = entry->lhs_node;
            lhs_node = entry->rhs_node;
            entry->lhs_node = new_node_id;
            break;
        }

        const int linked_node_column { entry::LinkedNodeColumn(section_) };

        emit SDetachEntry(old_node_id, id);
        emit SRefreshField(lhs_node, id, linked_node_column, linked_node_column);
    } else {
        entry = EntryPool::Instance().Allocate(section_);
        entry->ReadJson(update);
        entry_cache_.insert(entry->id, entry);
    }

    emit SAttachEntry(new_node_id, entry);
}

void EntryHub::UpdateEntryLocked(QUuid entry_id, int version, bool is_locked)
{
    auto it = entry_cache_.constFind(entry_id);
    if (it == entry_cache_.constEnd())
        return;

    auto* entry = it.value();

    entry->lock_status = is_locked;
    entry->version = version;

    entry->sync_state = SyncState::kSynced;

    const int locked_column { entry::LockStatusColumn(section_) };
    emit SRefreshField(entry->lhs_node, entry_id, locked_column, locked_column);
    emit SRefreshField(entry->rhs_node, entry_id, locked_column, locked_column);
}

void EntryHub::RestoreSyncState(QUuid entry_id)
{
    auto it = entry_cache_.constFind(entry_id);
    if (it == entry_cache_.constEnd())
        return;

    auto* entry = it.value();
    entry->sync_state = SyncState::kSynced;
}

void EntryHub::FetchTable(QUuid node_id, const QJsonArray& array)
{
    if (array.isEmpty())
        return;

    const EntryList entry_list { ProcessEntryArray(array) };
    emit SAppendEntries(node_id, entry_list);
}

void EntryHub::PeriodClose(const QJsonArray& array)
{
    const EntryList list { ProcessEntryArray(array) };

    for (auto* entry : list) {
        emit SAttachEntry(entry->lhs_node, entry);
    }
}

EntryList EntryHub::ProcessEntryArray(const QJsonArray& array)
{
    EntryList list {};

    for (const auto& value : array) {
        Q_ASSERT(value.isObject());

        const QJsonObject obj { value.toObject() };
        const QUuid id { QUuid(obj.value(kId).toString()) };

        Entry* entry {};

        if (auto it = entry_cache_.constFind(id); it != entry_cache_.constEnd()) {
            entry = it.value();
        } else {
            entry = EntryPool::Instance().Allocate(section_);
            entry->ReadJson(obj);
            entry_cache_.insert(id, entry);
        }

        list.emplaceBack(entry);
    }

    return list;
}

void EntryHub::MarkEntries(QUuid node_id, MarkOperation operation)
{
    static_assert(std::to_underlying(MarkOperation::kMark) == std::to_underlying(MarkStatus::kMarked));
    static_assert(std::to_underlying(MarkOperation::kUnmark) == std::to_underlying(MarkStatus::kUnmarked));

    QSet<QUuid> affected_node {};
    const int target { std::to_underlying(operation) };

    for (auto* entry : std::as_const(entry_cache_)) {
        if (entry->lhs_node != node_id && entry->rhs_node != node_id)
            continue;

        if (entry->mark_status == target)
            continue;

        MarkEntry(entry, operation);

        affected_node.insert(entry->lhs_node);
        affected_node.insert(entry->rhs_node);
    }

    if (!affected_node.isEmpty()) {
        const int column { entry::MarkStatusColumn(section_) };
        emit SRefreshBatchEntries(affected_node, column);
    }
}

void EntryHub::LockEntries(QUuid node_id, LockOperation operation)
{
    static_assert(!static_cast<bool>(std::to_underlying(LockOperation::kUnlock)));
    static_assert(static_cast<bool>(std::to_underlying(LockOperation::kLock)));

    QSet<QUuid> affected_node {};
    const bool target { static_cast<bool>(std::to_underlying(operation)) };

    for (auto* entry : std::as_const(entry_cache_)) {
        if (entry->lhs_node != node_id && entry->rhs_node != node_id)
            continue;

        if (entry->lock_status == target)
            continue;

        LockEntry(entry, operation);

        affected_node.insert(entry->lhs_node);
        affected_node.insert(entry->rhs_node);
    }

    if (!affected_node.isEmpty()) {
        const int column { entry::LockStatusColumn(section_) };
        emit SRefreshBatchEntries(affected_node, column);
    }
}

void EntryHub::MarkEntry(Entry* entry, MarkOperation operation)
{
    switch (operation) {
    case MarkOperation::kMark:
        entry->mark_status = std::to_underlying(MarkStatus::kMarked);
        break;
    case MarkOperation::kUnmark:
        entry->mark_status = std::to_underlying(MarkStatus::kUnmarked);
        break;
    }
}

void EntryHub::LockEntry(Entry* entry, LockOperation operation)
{
    switch (operation) {
    case LockOperation::kLock:
        entry->lock_status = true;
        break;
    case LockOperation::kUnlock:
        entry->lock_status = false;
        break;
    }
}