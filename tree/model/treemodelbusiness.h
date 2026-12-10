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

#include "tree/node.h"
#include "treemodel.h"

class TreeModelBusiness : public TreeModel {
    Q_OBJECT

public:
    ~TreeModelBusiness() override = default;

protected:
    using TreeModel::TreeModel;

public:
    // WebSocket's
    void SyncTree(const QJsonObject& data) override;
    void UpdateName(QUuid node_id, const QString& name, int version) override;
    void Reset() override;

    // Ytx's
    bool Contains(QUuid node_id) const { return node_hash_.contains(node_id); }
    bool EnsureNode(QUuid node_id) const;

protected:
    void BuildTreeData(const QJsonObject& data, QHash<QUuid, Node*>& node_hash);

    virtual void InitTreeData(const QHash<QUuid, Node*>& node_hash) = 0;

    void UnregisterNode(Node* node, Node* parent_node) override;
};
