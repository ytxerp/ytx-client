#pragma once

#include <QPushButton>
#include <QString>

#include "enum/entryenum.h"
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

constexpr int DocumentColumnNode(Section section)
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

constexpr int DocumentColumnEntry(Section section)
{
    switch (section) {
    case Section::kFinance:
        return std::to_underlying(EntryEnumF::kDocument);
    case Section::kTask:
        return std::to_underlying(EntryEnum::kDocument);
    case Section::kPartner:
        return std::to_underlying(EntryEnumP::kDocument);
    case Section::kInventory:
        return std::to_underlying(EntryEnum::kDocument);
    case Section::kReimbursement:
        return std::to_underlying(EntryEnumR::kDocument);
    case Section::kSale:
    case Section::kPurchase:
        return std::to_underlying(EntryEnumO::kDocument);
    }

    Q_UNREACHABLE();
}

constexpr int CodeColumnEntry(Section section)
{
    switch (section) {
    case Section::kFinance:
        return std::to_underlying(EntryEnumF::kCode);
    case Section::kTask:
        return std::to_underlying(EntryEnum::kCode);
    case Section::kPartner:
        return std::to_underlying(EntryEnumP::kCode);
    case Section::kInventory:
        return std::to_underlying(EntryEnum::kCode);
    case Section::kReimbursement:
    case Section::kSale:
    case Section::kPurchase:
        return -1;
    }

    Q_UNREACHABLE();
}

constexpr int RateColumn(Section section)
{
    switch (section) {
    case Section::kFinance:
        return std::to_underlying(EntryEnumF::kLhsRate);
    case Section::kTask:
    case Section::kInventory:
        return std::to_underlying(EntryEnum::kLhsRate);
    case Section::kPartner:
        return std::to_underlying(EntryEnumP::kUnitPrice);
        return std::to_underlying(EntryEnumF::kDocument);
    case Section::kReimbursement:
    case Section::kSale:
    case Section::kPurchase:
        return -1;
    }

    Q_UNREACHABLE();
}

// 随机
int RandomInt(int min, int max);
QString RandomString(const QString& prefix = QStringLiteral("test"), int length = 8);
InsertArg RandomInsertArg();
double RandomDouble(double min, double max);
QStringList RandomStringList();

// 查找 / 等待
QPushButton* FindLoginButton();
QPushButton* FindButton(const QString& object_name);

// 对话框自动处理（先调用，再触发会弹框的操作）
void HandleInsertNodeFIT(const InsertArg& arg);
void HandleEditNodeName(const QString& new_name);
void HandleDeleteBranch();
void HandleDeleteLeaf();
void HandleLinkedNodeCombo();
void HandleInsertNodeFIT(const InsertArg& arg);

void FillLine(QDialog* dlg, const char* object_name, const QString& text);
bool Login();
bool EnsureActive(QWidget* w);

QList<QUuid> CollectTestLeafNodes(Node* root);
QList<QUuid> CollectTestNodes(Node* root);
QList<QUuid> CollectColoredTestNodes(Node* root);
void CollectTestMoveNodes(Node* root, QList<QUuid>& leaves, QList<QUuid>& branches);

}