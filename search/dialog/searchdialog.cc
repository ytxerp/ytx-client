#include "searchdialog.h"

#include <QHeaderView>

#include "component/constantbool.h"
#include "component/constantstring.h"
#include "component/signalblocker.h"
#include "enum/entryenum.h"
#include "ui_searchdialog.h"
#include "utils/entryutils.h"
#include "utils/nodeutils.h"
#include "utils/templateutils.h"

SearchDialog::SearchDialog(SectionContext* sc, search::NodeModel* search_node, search::EntryModel* search_entry, QUuid widget_id, QWidget* parent)
    : QDialog(parent)
    , ui(new Ui::SearchDialog)
    , search_node_ { search_node }
    , search_entry_ { search_entry }
    , tree_model_ { sc->tree_model }
    , config_ { sc->section_config }
    , info_ { sc->info }
    , tag_icon_hash_ { sc->tag_icon_hash }
    , section_ { sc->section }
    , widget_id_ { widget_id }
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    IniView(ui->searchViewNode);
    IniView(ui->searchViewEntry);

    ui->searchViewNode->setModel(search_node);
    search_node->setParent(ui->searchViewNode);

    ui->searchViewEntry->setModel(search_entry);
    search_entry->setParent(ui->searchViewEntry);

    ResizeTreeColumn(ui->searchViewNode->horizontalHeader());
    ResizeTableColumn(ui->searchViewEntry->horizontalHeader());

    InitDelegate();
    IniContentGroup();
    IniConnect();
    IniDialog();
    HideTableColumn(ui->searchViewEntry);
}

SearchDialog::~SearchDialog() { delete ui; }

void SearchDialog::IniDialog()
{
    ui->rBtnNode->setChecked(true);
    ui->lineEditEntry->setVisible(false);

    ui->stackedWidget->setCurrentIndex(0);
    ui->pBtnClose->setAutoDefault(false);

    if (section_ == Section::kSale || section_ == Section::kPurchase) {
        ui->lineEditNode->setPlaceholderText(tr("Partner Name or [Tag]"));
    }

    setWindowTitle(tr("Search"));
    setMinimumSize(800, 600);
}

void SearchDialog::IniConnect()
{
    connect(ui->lineEditNode, &QLineEdit::returnPressed, this, &SearchDialog::RSearchNode);
    connect(ui->lineEditEntry, &QLineEdit::returnPressed, this, &SearchDialog::RSearchEntry);
    connect(ui->searchViewNode, &QTableView::doubleClicked, this, &SearchDialog::RNodeDoubleClicked);
    connect(ui->searchViewEntry, &QTableView::doubleClicked, this, &SearchDialog::REntryDoubleClicked);
    connect(content_group_, &QButtonGroup::idClicked, this, &SearchDialog::RContentGroup);
}

void SearchDialog::TableViewDelegate(QTableView* view)
{
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kLhsDebit), quantity_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kRhsDebit), quantity_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kLhsCredit), quantity_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kRhsCredit), quantity_);

    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kLhsRate), rate_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kRhsRate), rate_);

    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kLhsNode), table_path_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kRhsNode), table_path_);

    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kMarkStatus), check_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kLockStatus), check_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kIssuedTime), issued_time_);

    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kDocument), document_);
    view->setItemDelegateForColumn(std::to_underlying(FullEntryEnum::kTag), tag_);
}

void SearchDialog::IniContentGroup()
{
    content_group_ = new QButtonGroup(this);
    content_group_->addButton(ui->rBtnNode, 0);
    content_group_->addButton(ui->rBtnEntry, 1);
}

void SearchDialog::InitDelegate()
{
    amount_ = new DoubleNoneZeroR(config_.amount_decimal, string_const::kEightDigits, this);
    rate_ = new DoubleNoneZeroR(config_.rate_decimal, string_const::kFourDigits, this);
    quantity_ = new DoubleNoneZeroR(config_.quantity_decimal, string_const::kFourDigits, this);
    unit_ = new IntStringR(info_.unit_map, this);
    direction_rule_ = new BoolStringR(info_.rule_map, this);
    kind_ = new IntStringR(info_.kind_map, this);
    tree_path_ = new SearchPathTreeR(tree_model_, this);
    check_ = new StatusR(std::to_underlying(MarkStatus::kMarked), this);
    color_ = new ColorR(this);

    auto* tree_model { static_cast<const TreeModelManagement*>(tree_model_) };
    table_path_ = new SearchPathTableR(tree_model->LeafPath(), this);

    issued_time_ = new IssuedTimeR(config_.date_format, this);
    document_ = new DocumentR(this);
    tag_ = new TagDelegate(tag_icon_hash_, this);
    status_ = new IntStringR(info_.status_map, this);
}

void SearchDialog::HideTableColumn(QTableView* view)
{
    switch (section_) {
    case Section::kSale:
    case Section::kPurchase:
        view->setColumnHidden(std::to_underlying(EntryEnumO::kExternalSku), kIsHidden);
        view->setColumnHidden(std::to_underlying(EntryEnumO::kLhsNode), kIsHidden);
        break;

    case Section::kReimbursement:
        view->setColumnHidden(std::to_underlying(EntryEnumR::kLhsNode), kIsHidden);
        break;

    case Section::kFinance:
    case Section::kTask:
    case Section::kInventory:
    case Section::kPartner:
        break;
    }
}

void SearchDialog::IniView(QTableView* view)
{
    view->setSortingEnabled(true);
    view->setSelectionMode(QAbstractItemView::SingleSelection);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setAlternatingRowColors(true);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);

    utils::SetupVerticalHeader(view, ui_const::kRowHeight);
}

void SearchDialog::ResizeTreeColumn(QHeaderView* header)
{
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(node::DescriptionColumn(section_), QHeaderView::Stretch);
}

void SearchDialog::ResizeTableColumn(QHeaderView* header)
{
    const int description_column { entry::SearchDescriptionColumn(section_) };
    header->setSectionResizeMode(QHeaderView::ResizeToContents);
    header->setSectionResizeMode(description_column, QHeaderView::Stretch);
}

void SearchDialog::RSearchNode()
{
    search_node_->Search(widget_id_, ui->lineEditNode->text().trimmed());
    ResizeTreeColumn(ui->searchViewNode->horizontalHeader());
}

void SearchDialog::RSearchEntry()
{
    search_entry_->Search(widget_id_, ui->lineEditEntry->text().trimmed());
    ResizeTableColumn(ui->searchViewEntry->horizontalHeader());
}

void SearchDialog::RNodeDoubleClicked(const QModelIndex& index)
{
    auto* node { static_cast<Node*>(index.internalPointer()) };

    auto node_id { node->id };
    if (node_id.isNull())
        return;

    emit SNodeLocate(section_, node_id);
}

void SearchDialog::REntryDoubleClicked(const QModelIndex& index)
{
    auto* entry { static_cast<Entry*>(index.internalPointer()) };

    auto lhs_id { entry->lhs_node };
    auto rhs_id { entry->rhs_node };
    auto entry_id { entry->id };

    if (lhs_id.isNull() || entry_id.isNull())
        return;

    emit SEntryLocate(section_, entry_id, lhs_id, rhs_id);
}

void SearchDialog::RContentGroup(int id)
{
    {
        const bool is_node { id == 0 };
        ui->lineEditNode->setVisible(is_node);
        ui->lineEditEntry->setVisible(!is_node);
    }

    ui->stackedWidget->setCurrentIndex(id);
}
