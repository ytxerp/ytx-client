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

#include "treemodelbusiness.h"
#include "utils/delta.h"

class TreeModelO final : public TreeModelBusiness {
    Q_OBJECT

public:
    explicit TreeModelO(Section section, const QStringList& header, QObject* parent = nullptr);
    ~TreeModelO() override = default;

public:
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex& index, const QVariant& value, int role = Qt::EditRole) override;
    void sort(int column, Qt::SortOrder order) override;
    Qt::ItemFlags flags(const QModelIndex& index) const override;
    bool moveRows(const QModelIndex& sourceParent, int sourceRow, int count, const QModelIndex& destinationParent, int destinationChild) override;

    void InsertSettlement(const QSet<QUuid>& settled_set, QUuid settlement_id);
    void RecallSettlement(QUuid settlement_id);

    QUuid Partner(QUuid node_id) const { return Value(node_id, &NodeO::partner_id); };
    void SyncStatus(QUuid node_id, int status, int version) override;

protected:
    void InitTreeData(const QHash<QUuid, Node*>& node_hash) override;

    QSet<QUuid> UpdateAncestorTotal(Node* node, const node::Delta& delta) const;
    void InitAncestorTotal(Node* node, const node::Delta& delta) const;
};
