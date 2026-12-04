#include "orderoverviewwidget.h"

#include <QTimer>

#include "component/constantint.h"
#include "component/constantstring.h"
#include "component/constantwebsocket.h"
#include "component/signalblocker.h"
#include "ui_orderoverviewwidget.h"
#include "utils/mainwindowutils.h"
#include "websocket/jsongen.h"
#include "websocket/websocket.h"

OrderOverviewWidget::OrderOverviewWidget(Section section, QUuid widget_id, const QStringList& header, QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::OrderOverviewWidget)
    , range_ { DefaultRange() }
    , widget_id_ { widget_id }
    , section_ { section }
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    InitTimer();
    InitWidget();
    InitModel(header);

    QTimer::singleShot(0, this, &OrderOverviewWidget::on_pBtnFetch_clicked);
}

OrderOverviewWidget::~OrderOverviewWidget() { delete ui; }

QTableView* OrderOverviewWidget::DataView() const { return ui->tableViewData; }

QTableView* OrderOverviewWidget::FilterView() const { return ui->tableViewFilter; }

void OrderOverviewWidget::InitWidget()
{
    ui->start->setDisplayFormat(datetime_format::kDashedDate);
    ui->end->setDisplayFormat(datetime_format::kDashedDate);
    ui->start->setDate(range_.start);
    ui->end->setDate(range_.end);

    utils::SetPushButton(ui->pBtnFetch, QKeySequence(Qt::CTRL | Qt::Key_R));
}

void OrderOverviewWidget::InitModel(const QStringList& header)
{
    data_model_ = new order_overview::Model(header, this);
    filter_model_ = new FilterInputModel(header, std::to_underlying(order_overview::RowField::kPlaceholder), this);
    filter_proxy_ = new FilterProxyModel(this);

    filter_proxy_->setSourceModel(data_model_);

    ui->tableViewData->setModel(filter_proxy_);
    ui->tableViewFilter->setModel(filter_model_);

    connect(filter_model_, &FilterInputModel::SFilterChanged, filter_proxy_, &FilterProxyModel::RFilterChanged);
    connect(filter_model_, &FilterInputModel::SFiltersCleared, filter_proxy_, &FilterProxyModel::RFiltersCleared);
    connect(filter_model_, &FilterInputModel::SSortRequested, filter_proxy_, &FilterProxyModel::RSortRequested);
    connect(data_model_, &QAbstractItemModel::modelReset, this,
        [this] { filter_proxy_->sort(std::to_underlying(order_overview::RowField::kIssuedTime), Qt::DescendingOrder); });

    ui->tableViewFilter->setSortingEnabled(true);
}

void OrderOverviewWidget::InitTimer()
{
    cooldown_timer_ = new QTimer(this);
    cooldown_timer_->setSingleShot(true);
    connect(cooldown_timer_, &QTimer::timeout, this, [this]() { ui->pBtnFetch->setEnabled(true); });
}

void OrderOverviewWidget::on_pBtnFetch_clicked()
{
    if (!ui->pBtnFetch->isEnabled()) {
        return;
    }

    if (!range_.IsValid()) {
        return;
    }

    ui->pBtnFetch->setEnabled(false);

    qDebug() << Q_FUNC_INFO << "DateRange:" << range_.ToString();

    const auto query_range { range_.ToQueryRange() };

    qDebug() << Q_FUNC_INFO << "QueryRange:" << query_range.ToString();

    const auto message { JsonGen::OrderOverview(section_, widget_id_, query_range) };
    WebSocket::Instance()->SendMessage(WsKey::kOrderOverviewFetch, message);

    cooldown_timer_->start(time_const::kCooldownMs);
}

void OrderOverviewWidget::on_end_dateChanged(const QDate& date)
{
    const bool valid { date >= range_.start };
    range_.end = date;

    cooldown_timer_->stop();
    ui->pBtnFetch->setEnabled(valid);
}

void OrderOverviewWidget::on_start_dateChanged(const QDate& date)
{
    const bool valid { date <= range_.end };
    range_.start = date;

    cooldown_timer_->stop();
    ui->pBtnFetch->setEnabled(valid);
}

void OrderOverviewWidget::on_pushButton_clicked() { filter_model_->ClearFilters(); }
