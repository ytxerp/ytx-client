#include "settlementsecondarywidget.h"

#include "component/constantwebsocket.h"
#include "component/signalblocker.h"
#include "tree/model/treemodelmanagement.h"
#include "ui_settlementsecondarywidget.h"
#include "utils/mainwindowutils.h"
#include "websocket/jsongen.h"
#include "websocket/websocket.h"

SettlementSecondaryWidget::SettlementSecondaryWidget(TreeModel* tree_model_p, settlement::SecondaryModel* model, CSectionConfig& config,
    const settlement::PrimaryRow& settlement, Section section, QUuid widget_id, QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::SettlementSecondaryWidget)
    , settlement_ { settlement }
    , model_ { model }
    , config_ { config }
    , tree_model_p_ { tree_model_p }
    , widget_id_ { widget_id }
    , section_ { section }
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    ui->tableView->setModel(model);
    model->setParent(ui->tableView);

    InitWidget();
    InitData();

    QTimer::singleShot(0, this, &SettlementSecondaryWidget::FetchNode);
    if (settlement.sync_state == SyncState::kCreating)
        ui->comboPartner->setFocus();
}

SettlementSecondaryWidget::~SettlementSecondaryWidget() { delete ui; }

QTableView* SettlementSecondaryWidget::View() const { return ui->tableView; }

void SettlementSecondaryWidget::RSyncAmount(double amount)
{
    settlement_.amount += amount;
    ui->dSpinAmount->setValue(settlement_.amount);
}

void SettlementSecondaryWidget::InitWidget()
{
    auto* tree_model { static_cast<TreeModelManagement*>(tree_model_p_) };
    auto* pmodel { tree_model->IncludeUnit(section_ == Section::kSale ? NodeUnit::PCustomer : NodeUnit::PVendor) };
    ui->comboPartner->setModel(pmodel);
    ui->comboPartner->setCurrentIndex(-1);

    ui->dateTimeEdit->setDisplayFormat(datetime_format::kDateTime);
    ui->dSpinAmount->setRange(std::numeric_limits<double>::lowest(), std::numeric_limits<double>::max());
    ui->dSpinAmount->setDecimals(config_.amount_decimal);

    utils::SetPushButton(ui->pBtnRelease, QKeySequence(Qt::CTRL | Qt::Key_Return));
    utils::SetPushButton(ui->pBtnRecall, QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_R));
}

void SettlementSecondaryWidget::InitData()
{
    const int partner_index { ui->comboPartner->findData(settlement_.partner_id) };
    ui->comboPartner->setCurrentIndex(partner_index);

    ui->lineDescription->setText(settlement_.description);
    ui->dateTimeEdit->setDateTime(settlement_.issued_time);
    ui->dSpinAmount->setValue(settlement_.amount);

    ui->comboPartner->setReadOnly(settlement_.sync_state != SyncState::kCreating);

    const bool is_settled { settlement_.status == SettlementStatus::kReleased };

    LockWidget(is_settled);
}

void SettlementSecondaryWidget::FetchNode()
{
    if (settlement_.partner_id.isNull())
        return;

    const auto message { JsonGen::SettlementSecondary(section_, widget_id_, settlement_.partner_id, settlement_.id) };
    WebSocket::Instance()->SendMessage(WsKey::kSettlementSecondaryFetch, message);
}

void SettlementSecondaryWidget::LockWidget(bool is_settled)
{
    ui->pBtnRelease->setEnabled(!is_settled);
    ui->pBtnRecall->setEnabled(is_settled);

    ui->lineDescription->setReadOnly(is_settled);
    ui->dateTimeEdit->setReadOnly(is_settled);
}

bool SettlementSecondaryWidget::ValidateSyncState()
{
    if (settlement_.sync_state == SyncState::kUpdating) {
        utils::ShowMessage(QMessageBox::Information, tr("Data Outdated"), tr("The data has changed. Please refresh and try again."), time_const::kAutoCloseMs);
        return false;
    }

    qDebug() << "[ValidateSyncState] Passed: sync_state =" << std::to_underlying(settlement_.sync_state);

    return true;
}

void SettlementSecondaryWidget::on_dateTimeEdit_dateTimeChanged(const QDateTime& dateTime)
{
    if (settlement_.issued_time == dateTime)
        return;

    settlement_.issued_time = dateTime;

    if (settlement_.sync_state == SyncState::kSynced)
        pending_update_.insert(kIssuedTime, dateTime.toUTC().toString(Qt::ISODate));
}

void SettlementSecondaryWidget::on_lineDescription_textEdited(const QString& arg1)
{
    if (settlement_.description == arg1)
        return;

    settlement_.description = arg1;

    if (settlement_.sync_state == SyncState::kSynced)
        pending_update_.insert(kDescription, arg1);
}

void SettlementSecondaryWidget::on_comboPartner_currentIndexChanged(int /*index*/)
{
    if (settlement_.sync_state == SyncState::kSynced)
        return;

    const QUuid partner_id { ui->comboPartner->currentData().toUuid() };
    if (settlement_.partner_id == partner_id)
        return;

    settlement_.amount = 0.0;
    settlement_.status = SettlementStatus::kRecalled;
    settlement_.description.clear();

    ui->dSpinAmount->setValue(0.0);
    ui->lineDescription->clear();

    settlement_.partner_id = partner_id;

    FetchNode();
    emit SUpdatePartner(widget_id_, partner_id);
}

void SettlementSecondaryWidget::on_pBtnRelease_clicked()
{
    Q_ASSERT(!settlement_.partner_id.isNull());
    Q_ASSERT(settlement_.status == SettlementStatus::kRecalled);

    {
        if (!model_->HasPendingUpdate()) {
            return;
        }

        if (!ValidateSyncState())
            return;
    }

    {
        QJsonObject message {};
        message.insert(kSection, std::to_underlying(section_));
        message.insert(kWidgetId, widget_id_.toString(QUuid::WithoutBraces));

        model_->Finalize(message);

        if (settlement_.sync_state == SyncState::kSynced) {
            pending_update_.insert(kStatus, std::to_underlying(SettlementStatus::kReleased));
            pending_update_.insert(kAmount, QString::number(settlement_.amount, 'f', numeric_const::kDecimalPlaces4));

            message.insert(kVersion, settlement_.version);
            message.insert(kSettlementId, settlement_.id.toString(QUuid::WithoutBraces));
            message.insert(kUpdate, pending_update_);

            WebSocket::Instance()->SendMessage(WsKey::kSettlementUpdate, message);
            pending_update_ = QJsonObject();
        }

        if (settlement_.sync_state == SyncState::kCreating) {
            settlement_.status = SettlementStatus::kReleased;
            message.insert(kSettlement, settlement_.WriteJson());
            WebSocket::Instance()->SendMessage(WsKey::kSettlementInsert, message);
        }

        settlement_.sync_state = SyncState::kUpdating;
    }
}

void SettlementSecondaryWidget::on_pBtnRecall_clicked()
{
    Q_ASSERT(settlement_.status == SettlementStatus::kReleased);

    if (!ValidateSyncState())
        return;

    QJsonObject message {};

    message.insert(kAmount, settlement_.amount);
    message.insert(kWidgetId, widget_id_.toString(QUuid::WithoutBraces));
    message.insert(kSettlementId, settlement_.id.toString(QUuid::WithoutBraces));
    message.insert(kVersion, settlement_.version);
    message.insert(kSection, std::to_underlying(section_));

    WebSocket::Instance()->SendMessage(WsKey::kSettlementRecall, message);

    settlement_.sync_state = SyncState::kUpdating;
}

void SettlementSecondaryWidget::InsertSucceeded(int version)
{
    ui->comboPartner->setEnabled(false);
    UpdateSucceeded(version);

    emit SInsertPrimaryRow(settlement_);
}

void SettlementSecondaryWidget::RecallSucceeded(int version)
{
    ui->dSpinAmount->setValue(0.0);
    settlement_.amount = 0.0;

    settlement_.version = version;
    settlement_.status = SettlementStatus::kRecalled;

    settlement_.sync_state = SyncState::kSynced;
    model_->UpdateStatus(SettlementStatus::kRecalled);

    LockWidget(false);
    emit SUpdatePrimaryRow(settlement_);
}

void SettlementSecondaryWidget::UpdateSucceeded(int version)
{
    settlement_.version = version;
    settlement_.status = SettlementStatus::kReleased;

    settlement_.sync_state = SyncState::kSynced;
    model_->UpdateStatus(SettlementStatus::kReleased);

    ui->tableView->clearSelection();
    LockWidget(true);
    emit SUpdatePrimaryRow(settlement_);
}

void SettlementSecondaryWidget::PermissionDenied() { settlement_.sync_state = SyncState::kSynced; }
