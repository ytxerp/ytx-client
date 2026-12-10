#include "periodclosedialog.h"

#include <QJsonArray>
#include <QMessageBox>

#include "component/constantbool.h"
#include "component/signalblocker.h"
#include "global/entrypool.h"
#include "ui_periodclosedialog.h"
#include "utils/nodeutils.h"
#include "websocket/websocket.h"

PeriodCloseDialog::PeriodCloseDialog(CTreeModel* tree_model, const QStringList& header, QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::PeriodCloseDialog)
    , section_ { Section::kFinance }
    , tree_model_ { static_cast<const TreeModelManagement*>(tree_model) }
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    InitDialog();
    InitModel(header);
}

PeriodCloseDialog::~PeriodCloseDialog()
{
    EntryPool::Instance().Recycle(entry_list_, section_);
    delete ui;
}

QTableView* PeriodCloseDialog::View() { return ui->tableView; }

void PeriodCloseDialog::InitDialog()
{
    {
        auto* path_model { tree_model_->PathModel(this) };
        ui->comboBoxClosing->setModel(path_model);
        ui->comboBoxClosing->setCurrentIndex(-1);
    }

    {
        auto* leaf_model { tree_model_->LeafModel() };

        ui->comboBoxSummary->setModel(leaf_model);
        ui->comboBoxSummary->setCurrentIndex(-1);
    }
}

void PeriodCloseDialog::InitModel(const QStringList& header)
{
    table_model_ = new period_close::Model(header, this);
    ui->tableView->setModel(table_model_);
}

void PeriodCloseDialog::ConstructEntry(const QSet<const Node*>& closing_leaf_node, const Node* summary_node)
{
    if (!summary_node || closing_leaf_node.isEmpty())
        return;

    entry_list_.reserve(closing_leaf_node.size());
    const auto date_time { QDateTime::currentDateTime() };

    for (const Node* node : closing_leaf_node) {
        if (!node) {
            qWarning() << "Null node encountered";
            continue;
        }

        if (qFuzzyIsNull(node->final_total))
            return;

        auto* entry { EntryPool::Instance().Allocate(section_) };
        entry->lhs_rate = 1;
        entry->rhs_rate = 1;
        entry->lhs_node = node->id;
        entry->rhs_node = summary_node->id;
        entry->issued_time = date_time;
        entry->id = QUuid::createUuidV7();

        const double abs_amount { std::abs(node->final_total) };
        const bool is_positive { node->final_total > 0.0 };
        const bool is_dicd { node->direction_rule == direction_rule::kDICD };

        // Direction logic truth table:
        // is_dicd | is_positive | is_dicd == is_positive | direction
        // --------|-------------|------------------------|---------------------------
        // true    | true        | true                   | lhs_credit / rhs_debit
        // true    | false       | false                  | lhs_debit  / rhs_credit
        // false   | true        | false                  | lhs_debit  / rhs_credit
        // false   | false       | true                   | lhs_credit / rhs_debit
        if (is_positive == is_dicd) {
            entry->lhs_credit = abs_amount;
            entry->rhs_debit = abs_amount;
        } else {
            entry->lhs_debit = abs_amount;
            entry->rhs_credit = abs_amount;
        }

        entry_list_.emplaceBack(entry);
    }
}

void PeriodCloseDialog::on_pushButtonPreview_clicked()
{
    if (ui->comboBoxClosing->currentIndex() == -1 || ui->comboBoxSummary->currentIndex() == -1) {
        QMessageBox::warning(this, tr("Warning"), tr("Please select both the closing node and the summary node."));
        return;
    }

    closing_node_id_ = ui->comboBoxClosing->currentData().toUuid();
    summary_node_id_ = ui->comboBoxSummary->currentData().toUuid();

    if (closing_node_id_.isNull() || summary_node_id_.isNull()) {
        qWarning() << Q_FUNC_INFO << "Invalid node id:" << closing_node_id_ << summary_node_id_;
        return;
    }

    const auto* closing_node { tree_model_->GetNode(closing_node_id_) };
    const auto* summary_node { tree_model_->GetNode(summary_node_id_) };

    if (!closing_node || !summary_node) {
        qWarning() << Q_FUNC_INFO << "Failed to find node:" << closing_node_id_ << summary_node_id_;
        return;
    }

    if (closing_node == summary_node) {
        QMessageBox::warning(this, tr("Warning"), tr("Closing and summary nodes must be different."));
        return;
    }

    if (node::IsDescendant(summary_node, closing_node) || node::IsDescendant(closing_node, summary_node)) {
        QMessageBox::warning(this, tr("Warning"), tr("Closing and summary nodes must not have ancestor-descendant relationships."));
        return;
    }

    QSet<const Node*> closing_leaf_node {};
    EntryPool::Instance().Recycle(entry_list_, section_);

    {
        QQueue<const Node*> queue {};
        queue.enqueue(closing_node);

        while (!queue.isEmpty()) {
            const Node* current { queue.dequeue() };

            if (!current) {
                qWarning() << "Null node current";
                continue;
            }

            if (current->kind == NodeKind::kLeaf) {
                if (!qFuzzyIsNull(current->final_total)) {
                    closing_leaf_node.insert(current);
                }

                continue;
            }

            for (Node* child : std::as_const(current->children)) {
                queue.enqueue(child);
            }
        }
    }

    {
        ConstructEntry(closing_leaf_node, summary_node);
        table_model_->Rebuild(entry_list_);
    }
}

void PeriodCloseDialog::on_pushButtonCommit_clicked()
{
    if (summary_node_id_.isNull() || closing_node_id_.isNull())
        return;

    if (table_model_->IsEmpty()) {
        QMessageBox::information(this, tr("Information"), tr("The preview is empty. Nothing to submit."));
        return;
    }

    QJsonObject message {};

    message.insert(kSummaryNodeId, summary_node_id_.toString(QUuid::WithoutBraces));
    message.insert(kClosingNodeId, closing_node_id_.toString(QUuid::WithoutBraces));
    message.insert(kSection, std::to_underlying(section_));

    WebSocket::Instance()->SendMessage(WsKey::kPeriodClose, message);

    table_model_->Rebuild({});
    EntryPool::Instance().Recycle(entry_list_, section_);
}
