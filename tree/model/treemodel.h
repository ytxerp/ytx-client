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

#include <QAbstractItemModel>
#include <QMimeData>
#include <QTimer>

#include "component/constant.h"
#include "enum/section.h"
#include "tree/node.h"
#include "utils/templateutils.h"

using utils::DerivedPtr;

class TreeModel : public QAbstractItemModel {
    Q_OBJECT

public:
    ~TreeModel() override;

protected:
    explicit TreeModel(Section section, const QStringList& header, QObject* parent = nullptr);

signals:
    // send to Mainwindow
    void SFreeWidget(Section section, QUuid node_id);

public:
    // Qt's
    QModelIndex parent(const QModelIndex& index) const override;
    QModelIndex index(int row, int column, const QModelIndex& parent = QModelIndex()) const override;
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QMimeData* mimeData(const QModelIndexList& indexes) const override;
    bool dropMimeData(const QMimeData* data, Qt::DropAction action, int row, int column, const QModelIndex& parent) override;

    Qt::DropActions supportedDropActions() const override { return Qt::CopyAction | Qt::MoveAction; }
    QStringList mimeTypes() const override { return QStringList { kYTX }; }

    bool canDropMimeData(const QMimeData* data, Qt::DropAction action, int row, int column, const QModelIndex& parent) const override
    {
        if (!QAbstractItemModel::canDropMimeData(data, action, row, column, parent))
            return false;

        // dropping onto an item requires it to be a branch node
        auto* node { GetNodeByIndex(parent) };
        return node && node->kind == NodeKind::kBranch;
    }

    int columnCount(const QModelIndex& parent = QModelIndex()) const override
    {
        Q_UNUSED(parent);
        return header_.size();
    }

    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override
    {
        if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
            return {};

        if (section < 0 || section >= header_.size())
            return {};

        return header_.at(section);
    }

    // WebSocket's
    virtual void SyncTree(const QJsonObject& data) = 0;
    virtual void UpdateName(QUuid node_id, const QString& name, int version) = 0;
    virtual void SyncStatus(QUuid node_id, int status, int version) = 0;
    virtual void Reset() = 0;

    void SyncNode(QUuid ancestor, const QJsonObject& data);
    void UpdateVersion(QUuid node_id, int version);

    void MoveNode(QUuid ancestor, QUuid descendant);
    void DeleteNode(QUuid node_id);
    void UpdateNode(QUuid node_id, const QJsonObject& update, int version);

    // Ytx's
    double InitialTotal(QUuid node_id) const { return Value(node_id, &Node::initial_total); }
    double FinalTotal(QUuid node_id) const { return Value(node_id, &Node::final_total); }
    NodeUnit Unit(QUuid node_id) const { return Value(node_id, &Node::unit); }
    bool Rule(QUuid node_id) const { return Value(node_id, &Node::direction_rule); }
    QString Name(QUuid node_id) const { return Value(node_id, &Node::name); }
    QString Color(QUuid node_id) const { return Value(node_id, &Node::color); }

    void FlushTimers();
    void RestoreSyncState(QUuid node_id);

    inline bool Contains(QUuid node_id) const { return node_hash_.contains(node_id); }
    inline Node* GetNode(QUuid node_id) const
    {
        auto* node { node_hash_.value(node_id, nullptr) };
        if (!node) {
            qDebug() << "Node not found for section:" << std::to_underlying(section_) << "id:" << node_id;
        }
        return node;
    }

    QModelIndex GetIndex(QUuid node_id) const;
    Node* GetNodeByIndex(const QModelIndex& index) const;

protected:
    void RestartTimer(QUuid id);

    void EmitNumericChanged(const QSet<QUuid>& ids);
    void EmitColumnChanged(int column, const QSet<QUuid>& ids);
    void EmitDataChanged(int start_row, int end_row, int start_column, int end_column, const QModelIndex& parent);

    virtual void UnregisterNode(Node* node, Node* parent_node) = 0;
    virtual void RegisterNode(Node* node) { Q_UNUSED(node) }

    template <typename Field, typename T> const Field& Value(QUuid node_id, Field T::* member) const
    {
        if (auto it = node_hash_.constFind(node_id); it != node_hash_.constEnd()) {
            auto* derived { static_cast<T*>(it.value()) };
            return derived->*member;
        }

        // If the node_id does not exist, return a static empty object to ensure a safe default value
        // Examples:
        // double InitialTotal(QUuid node_id) const { return GetValue(node_id, &Node::initial_total); }
        // double FinalTotal(QUuid node_id) const { return GetValue(node_id, &Node::final_total); }
        // Note: In the SetStatus() function of TreeWidget,
        // a node_id of 0 may be passed, so empty{} is needed to prevent illegal access

        static const Field empty {};
        return empty;
    }

private:
    void InitRoot();
    void FlushTimer(QUuid id);

protected:
    Node* root_ {};
    NodeHash node_hash_ {};

    const Section section_ {};
    const QStringList header_ {};

    QHash<QUuid, PendingNodeUpdate> pending_updates_ {};
};

using CTreeModel = const TreeModel;
