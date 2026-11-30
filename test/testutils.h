#pragma once

#include <QPushButton>
#include <QString>

#include "enum/section.h"
#include "tree/node.h"

struct InsertArg {
    QString name {};
    QString code {};
    QString description {};
    int kind {};
    int unit {};
    bool direction_rule {};
};

namespace test_utils {

constexpr int DocumentColumn(Section section)
{
    switch (section) {
    case Section::kFinance:
        return std::to_underlying(NodeEnumF::kDocument);
    case Section::kTask:
        return std::to_underlying(NodeEnumT::kDocument);
    case Section::kPartner:
        return std::to_underlying(NodeEnumP::kDocument);
    case Section::kInventory:
        return std::to_underlying(NodeEnumI::kDocument);
    case Section::kReimbursement:
        return std::to_underlying(NodeEnumR::kDocument);
    case Section::kSale:
    case Section::kPurchase:
        return std::to_underlying(NodeEnumO::kDocument);
    }

    Q_UNREACHABLE();
}

// 随机
int RandomInt(int min, int max);
QString RandomName(const QString& prefix = QStringLiteral("test"), int length = 8);
InsertArg RandomInsertArg();

// 查找 / 等待
QPushButton* FindLoginButton();
QPushButton* FindButton(const QString& object_name);

// 对话框自动处理（先调用，再触发会弹框的操作）
void HandleInsertNodeFIT(const InsertArg& arg);
void HandleEditNodeName(const QString& new_name);
void HandleDeleteBranch();
void HandleDeleteLeaf();

void FillLine(QDialog* dlg, const char* object_name, const QString& text);
void HandleInsertNodeFIT(const InsertArg& arg);
bool Login();
bool EnsureActive(QWidget* w);

QList<QUuid> CollectTestLeafNodes(Node* root);
QList<QUuid> CollectTestNodes(Node* root);
QList<QUuid> CollectColoredTestNodes(Node* root);
void CollectTestMoveNodes(Node* root, QList<QUuid>& leaves, QList<QUuid>& branches);

}