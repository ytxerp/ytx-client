#include "treewidgetor.h"

#include "component/constantstring.h"
#include "component/constantwebsocket.h"
#include "component/signalblocker.h"
#include "ui_treewidgetor.h"
#include "utils/mainwindowutils.h"
#include "websocket/jsongen.h"
#include "websocket/websocket.h"

TreeWidgetOR::TreeWidgetOR(Section section, TreeModel* model, QWidget* parent)
    : TreeWidget(parent)
    , ui(new Ui::TreeWidgetOR)
    , section_ { section }
    , model_ { model }
    , range_ { DefaultRange() }
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    InitWidget();
    InitTimer();

    ui->treeViewR->setModel(model);
    model->setParent(ui->treeViewR);
}

TreeWidgetOR::~TreeWidgetOR() { delete ui; }

QTreeView* TreeWidgetOR::View() const { return ui->treeViewR; }

void TreeWidgetOR::Reset()
{
    range_ = DefaultRange();

    ui->start->setDate(range_.start);
    ui->end->setDate(range_.end);
}

void TreeWidgetOR::InitWidget()
{
    ui->start->setDisplayFormat(datetime_format::kDashedDate);
    ui->end->setDisplayFormat(datetime_format::kDashedDate);

    ui->pushButtonFetch->setFocus();

    ui->start->setDate(range_.start);
    ui->end->setDate(range_.end);

    utils::SetPushButton(ui->pushButtonFetch, QKeySequence(Qt::CTRL | Qt::Key_R));
}

void TreeWidgetOR::InitTimer()
{
    cooldown_timer_ = new QTimer(this);
    cooldown_timer_->setSingleShot(true);
    connect(cooldown_timer_, &QTimer::timeout, this, [this]() { ui->pushButtonFetch->setEnabled(true); });
}

void TreeWidgetOR::on_pushButtonFetch_clicked()
{
    if (!ui->pushButtonFetch->isEnabled()) {
        return;
    }

    if (!range_.IsValid()) {
        return;
    }

    ui->pushButtonFetch->setEnabled(false);

    model_->FlushTimers();

    qDebug() << Q_FUNC_INFO << "DateRange:" << range_.ToString();

    const auto query_range { range_.ToQueryRange() };

    qDebug() << Q_FUNC_INFO << "QueryRange:" << query_range.ToString();

    const auto message { JsonGen::TreeFetch(section_, query_range) };
    WebSocket::Instance()->SendMessage(WsKey::kTreeFetch, message);

    cooldown_timer_->start(time_const::kCooldownMs);
}

void TreeWidgetOR::on_start_dateChanged(const QDate& date)
{
    const bool valid { date <= range_.end };
    range_.start = date;

    cooldown_timer_->stop();
    ui->pushButtonFetch->setEnabled(valid);
}

void TreeWidgetOR::on_end_dateChanged(const QDate& date)
{
    const bool valid { date >= range_.start };
    range_.end = date;

    cooldown_timer_->stop();
    ui->pushButtonFetch->setEnabled(valid);
}
