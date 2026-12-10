/*
 * Copyright (C) 2023 YTX
 *
 * This file is part of YTX.
 *
 * YTX is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * YTX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with YTX. If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <QSortFilterProxyModel>

#include "enum/section.h"
#include "tree/includesetfiltermodel.h"
#include "tree/itemmodel.h"
#include "tree/node.h"
#include "treemodel.h"
#include "utils/delta.h"

class TreeModelManagement : public TreeModel {
    Q_OBJECT

public:
    ~TreeModelManagement() override = default;

protected:
    explicit TreeModelManagement(Section section, const QStringList& header, CString& separator, QObject* parent = nullptr);

signals:
    // send to Mainwindow
    void SUpdateName(QUuid node_id, const QString& name, bool branch);

    // send to LeafSStation
    void SDirectionRule(QUuid node_id, bool value);

public:
    // Qt's
    bool moveRows(const QModelIndex& sourceParent, int sourceRow, int count, const QModelIndex& destinationParent, int destinationChild) override;

    // WebSocket's
    void SyncTree(const QJsonObject& data) override;
    void UpdateName(QUuid node_id, const QString& name, int version) override;
    void SyncStatus(QUuid node_id, int status, int version) override;
    void Reset() override;

    void SyncTotalArray(const QJsonArray& total_array);
    void UpdateDirectionRule(QUuid node_id, bool direction_rule, int version);

    ItemModel* LeafModel() const { return leaf_model_; }
    ItemModel* PathModel(QWidget* parent) const;

    QString Path(QUuid node_id) const;
    const QHash<QUuid, QString>& LeafPath() const { return leaf_path_; }

    void UpdateSeparator(CString& old_separator, CString& new_separator);

    void SearchName(QList<Node*>& node_list, CString& name) const;
    void SearchTag(QList<Node*>& node_list, const QSet<QString>& tag_set) const;

    QSortFilterProxyModel* ExcludeId(QUuid node_id, QObject* parent) const;
    QSortFilterProxyModel* IncludeUnit(NodeUnit unit);

    void SyncFilterModels()
    {
        for (auto* model : std::as_const(unit_filter_models_))
            model->Refresh();
    }

protected:
    void RequestDirectionRule(Node* node, bool value);
    void RequestStatus(Node* node, int value);

    void BuildTreeData(const QJsonObject& data, QHash<QUuid, Node*>& node_hash, QHash<QUuid, QString>& leaf_path, QHash<QUuid, QString>& branch_path);

    void RegisterNode(Node* node) override;
    void UnregisterNode(Node* node, Node* parent_node) override;
    void UpdateSubtreePath(const Node* node);

    void InitUnitFilters(const QList<NodeUnit>& units)
    {
        Q_ASSERT(unit_filter_models_.isEmpty());
        Q_ASSERT(unit_filter_groups_.isEmpty());

        for (auto unit : units)
            unit_filter_groups_[unit];
    }

    virtual QSet<QUuid> UpdateAncestorTotal(Node* node, const node::Delta& delta) const;
    virtual void InitAncestorTotal(Node* node, const node::Delta& delta) const;
    virtual void InitUnitSet() { }

private:
    void InitLeafData();
    QSet<QUuid> ExtractLeafIds(const Node* node) const;
    void SyncLeafModel(const QSet<QUuid>& leaf_ids) const;

    QSet<QUuid> SyncTotal(QUuid node_id, double initial_total, double final_total);

    void UnitSetRemove(QUuid node_id, NodeUnit unit)
    {
        auto it = unit_filter_groups_.find(unit);
        if (it == unit_filter_groups_.end())
            return;

        it->remove(node_id);
    }

    void UnitSetInsert(QUuid node_id, NodeUnit unit)
    {
        auto it = unit_filter_groups_.find(unit);
        if (it == unit_filter_groups_.end())
            return;

        it->insert(node_id);
    }

    void SyncFilterModel(NodeUnit unit)
    {
        if (auto* model = unit_filter_models_.value(unit))
            model->Refresh();
    }

protected:
    QHash<QUuid, QString> leaf_path_ {};
    QHash<QUuid, QString> branch_path_ {};

    ItemModel* leaf_model_ {};

    // Reference to the separator in app_config
    const QString& separator_;

    QHash<NodeUnit, IncludeSetFilterModel*> unit_filter_models_ {};
    QHash<NodeUnit, QSet<QUuid>> unit_filter_groups_ {};
};
