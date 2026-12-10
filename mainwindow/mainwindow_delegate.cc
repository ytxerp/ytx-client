#include "audit/auditrow.h"
#include "audit/audittextdelegate.h"
#include "component/constantdouble.h"
#include "component/constantstring.h"
#include "dashboard/balance_sheet/balancesheetrow.h"
#include "dashboard/cash_flow_statement/cashflowstatementrow.h"
#include "dashboard/income_statement/incomestatementrow.h"
#include "dashboard/inventory_heat/inventoryheatrow.h"
#include "dashboard/order_overview/orderoverviewrow.h"
#include "dashboard/partner_heat/partnerheatrow.h"
#include "delegate/boolstring.h"
#include "delegate/color.h"
#include "delegate/document.h"
#include "delegate/double.h"
#include "delegate/filtercomboboxdelegate.h"
#include "delegate/filterdoubledelegate.h"
#include "delegate/filterlineeditdelegate.h"
#include "delegate/filterunit.h"
#include "delegate/financeroledelegate.h"
#include "delegate/intstring.h"
#include "delegate/issuedtime.h"
#include "delegate/line.h"
#include "delegate/readonly/amountr.h"
#include "delegate/readonly/boolcolorstringr.h"
#include "delegate/readonly/boolstringr.h"
#include "delegate/readonly/cashflownamer.h"
#include "delegate/readonly/doublenonedecimalr.h"
#include "delegate/readonly/doublenonezeror.h"
#include "delegate/readonly/doubler.h"
#include "delegate/readonly/financeforeignr.h"
#include "delegate/readonly/intstringnonezeror.h"
#include "delegate/readonly/intstringr.h"
#include "delegate/readonly/issuedtimer.h"
#include "delegate/readonly/nodenamer.h"
#include "delegate/readonly/nodepathr.h"
#include "delegate/readonly/percentagedelegater.h"
#include "delegate/readonly/statusr.h"
#include "delegate/rhsnode.h"
#include "delegate/search/searchpathtabler.h"
#include "delegate/sectionpermissionsdelegate.h"
#include "delegate/statusdelegate.h"
#include "delegate/statustestdelegate.h"
#include "delegate/tagdelegate.h"
#include "delegate/workspaceroledelegate.h"
#include "mainwindow.h"
#include "tag/tagenum.h"
#include "workspace/workspacerow.h"

void MainWindow::TreeDelegateF(QTreeView* tree_view, CSectionInfo& info, CSectionConfig& section) const
{
    auto* line { new Line(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kCode), line);
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kDescription), line);

    auto* direction_rule { new BoolString(info.rule_map, QEvent::MouseButtonDblClick, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kDirectionRule), direction_rule);

    auto* unit { new IntStringR(info.unit_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kUnit), unit);

    auto* kind { new IntStringR(info.kind_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kKind), kind);

    auto* color { new Color(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kColor), color);

    auto* final_total { new AmountR(section.amount_decimal, sc_f_.shared_config.default_unit, info.unit_symbol_map, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kFinalTotal), final_total);

    auto* initial_total { new FinanceForeignR(
        section.amount_decimal, sc_f_.shared_config.default_unit, info.unit_symbol_map, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kInitialTotal), initial_total);

    auto* tag { new TagDelegate(sc_f_.tag_icon_hash, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kTag), tag);

    auto* document { new Document(sc_f_.shared_config.document_dir, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kDocument), document);

    auto* roles { new FinanceRoleDelegate(finance::RoleItemList(), tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumF::kRoles), roles);
}

void MainWindow::TreeDelegateT(QTreeView* tree_view, CSectionInfo& info, CSectionConfig& section) const
{
    auto* line { new Line(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kCode), line);
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kDescription), line);

    auto* direction_rule { new BoolString(info.rule_map, QEvent::MouseButtonDblClick, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kDirectionRule), direction_rule);

    auto* unit { new IntStringR(info.unit_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kUnit), unit);

    auto* kind { new IntStringR(info.kind_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kKind), kind);

    auto* quantity { new DoubleR(section.quantity_decimal, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kInitialTotal), quantity);

    auto* amount { new AmountR(section.amount_decimal, sc_f_.shared_config.default_unit, sc_f_.info.unit_symbol_map, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kFinalTotal), amount);

    auto* color { new Color(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kColor), color);

    auto* document { new Document(sc_t_.shared_config.document_dir, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kDocument), document);

    auto* tag { new TagDelegate(sc_t_.tag_icon_hash, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumT::kTag), tag);
}

void MainWindow::TreeDelegateI(QTreeView* tree_view, CSectionInfo& info, CSectionConfig& section) const
{
    auto* line { new Line(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kCode), line);
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kDescription), line);

    auto* direction_rule { new BoolString(info.rule_map, QEvent::MouseButtonDblClick, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kDirectionRule), direction_rule);

    auto* unit { new IntStringR(info.unit_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kUnit), unit);

    auto* kind { new IntStringR(info.kind_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kKind), kind);

    auto* quantity { new DoubleR(section.quantity_decimal, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kInitialTotal), quantity);

    auto* amount { new AmountR(section.amount_decimal, sc_f_.shared_config.default_unit, sc_f_.info.unit_symbol_map, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kFinalTotal), amount);

    auto* unit_price { new Double(section.rate_decimal, 0.0, kDoubleMax, string_const::kFourDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kUnitPrice), unit_price);
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kCommission), unit_price);

    auto* color { new Color(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kColor), color);

    auto* tag { new TagDelegate(sc_i_.tag_icon_hash, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kTag), tag);

    auto* document { new Document(sc_i_.shared_config.document_dir, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumI::kDocument), document);
}

void MainWindow::TreeDelegateP(QTreeView* tree_view, CSectionInfo& info, CSectionConfig& section) const
{
    auto* status { new StatusTextDelegate(
        info.status_map, QEvent::MouseButtonDblClick, std::to_underlying(NodeStatus::kInactive), std::to_underlying(NodeStatus::kActive), tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kStatus), status);

    auto* color { new Color(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kColor), color);

    auto* line { new Line(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kCode), line);
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kDescription), line);

    auto* unit { new IntStringR(info.unit_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kUnit), unit);

    auto* kind { new IntStringR(info.kind_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kKind), kind);

    auto* amount { new AmountR(section.amount_decimal, sc_f_.shared_config.default_unit, sc_f_.info.unit_symbol_map, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kInitialTotal), amount);

    auto* tag { new TagDelegate(sc_p_.tag_icon_hash, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kTag), tag);

    auto* document { new Document(sc_p_.shared_config.document_dir, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumP::kDocument), document);
}

void MainWindow::TreeDelegateO(QTreeView* tree_view, CSectionInfo& info, CSectionConfig& section_config, Section section) const
{
    auto* direction_rule_r { new BoolColorStringR(info.rule_map, kWarningColor, QString(), tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kDirectionRule), direction_rule_r);

    auto* unit_r { new IntStringR(info.unit_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kUnit), unit_r);

    auto* kind_r { new IntStringR(info.kind_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kKind), kind_r);

    auto* amount { new AmountR(
        section_config.amount_decimal, sc_f_.shared_config.default_unit, sc_f_.info.unit_symbol_map, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kInitialTotal), amount);

    auto* quantity_r { new DoubleNoneZeroR(section_config.quantity_decimal, string_const::kFourDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kMeasureTotal), quantity_r);
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kCountTotal), quantity_r);

    auto* name_r { new NodeNameR(sc_p_.tree_model, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kEmployeeId), name_r);

    auto* issued_time { new IssuedTimeR(section_config.date_format, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kIssuedTime), issued_time);

    auto* status_r { new StatusR(std::to_underlying(OrderStatus::kReleased), tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kStatus), status_r);

    const auto& sc { section == Section::kSale ? sc_sale_ : sc_purchase_ };
    auto* tag { new TagDelegate(sc.tag_icon_hash, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kTag), tag);

    auto* document { new Document(sc.shared_config.document_dir, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kDocument), document);

    auto* color { new Color(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumO::kColor), color);
}

void MainWindow::TableDelegateF(QTableView* table_view, TreeModelManagement* tree_model, CSectionConfig& config, QUuid node_id) const
{
    auto* issued_time { new IssuedTime(config.date_format, true, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kIssuedTime), issued_time);

    auto* lhs_rate { new Double(config.rate_decimal, 0.0, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kLhsRate), lhs_rate);

    auto* line { new Line(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kCode), line);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kDescription), line);

    auto* document { new Document(sc_->shared_config.document_dir, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kDocument), document);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kMarkStatus), status);

    QSortFilterProxyModel* filter_model { tree_model->ExcludeId(node_id, table_view) };

    auto* node { new RhsNode(tree_model->LeafPath(), filter_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kRhsNode), node);

    auto* value { new Double(config.quantity_decimal, kDoubleLowest, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kDebit), value);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kCredit), value);

    auto* balance { new DoubleR(config.quantity_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kBalance), balance);

    auto* tag { new TagDelegate(sc_f_.tag_icon_hash, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kTag), tag);

    auto* cash_kind { new IntString(finance_info_.cash_kind_model, finance_info_.cash_kind_map, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kCashKind), cash_kind);

    auto* lock_status { new StatusDelegate(
        QEvent::MouseButtonDblClick, std::to_underlying(LockStatus::kUnlocked), std::to_underlying(LockStatus::kLocked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumF::kLockStatus), lock_status);
}

void MainWindow::TableDelegateI(QTableView* table_view, TreeModelManagement* tree_model, CSectionConfig& config, QUuid node_id) const
{
    auto* issued_time { new IssuedTime(config.date_format, false, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kIssuedTime), issued_time);

    auto* unit_cost { new Double(config.rate_decimal, 0.0, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kLhsRate), unit_cost);

    auto* line { new Line(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kCode), line);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kDescription), line);

    auto* document { new Document(sc_->shared_config.document_dir, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kDocument), document);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kMarkStatus), status);

    QSortFilterProxyModel* filter_model { tree_model->ExcludeId(node_id, table_view) };

    auto* node { new RhsNode(tree_model->LeafPath(), filter_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kRhsNode), node);

    auto* value { new Double(config.quantity_decimal, kDoubleLowest, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kDebit), value);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kCredit), value);

    auto* balance { new DoubleR(config.quantity_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kBalance), balance);

    auto* tag { new TagDelegate(sc_i_.tag_icon_hash, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kTag), tag);

    auto* lock_status { new StatusDelegate(
        QEvent::MouseButtonDblClick, std::to_underlying(LockStatus::kUnlocked), std::to_underlying(LockStatus::kLocked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kLockStatus), lock_status);
}

void MainWindow::TableDelegateT(QTableView* table_view, TreeModelManagement* tree_model, CSectionConfig& config, QUuid node_id) const
{
    auto* issued_time { new IssuedTime(config.date_format, false, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kIssuedTime), issued_time);

    auto* unit_cost { new Double(config.rate_decimal, 0.0, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kLhsRate), unit_cost);

    auto* line { new Line(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kCode), line);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kDescription), line);

    auto* document { new Document(sc_->shared_config.document_dir, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kDocument), document);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kMarkStatus), status);

    QSortFilterProxyModel* filter_model { tree_model->ExcludeId(node_id, table_view) };

    auto* node { new RhsNode(tree_model->LeafPath(), filter_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kRhsNode), node);

    auto* value { new Double(config.quantity_decimal, kDoubleLowest, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kDebit), value);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kCredit), value);

    auto* balance { new DoubleR(config.quantity_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kBalance), balance);

    auto* tag { new TagDelegate(sc_t_.tag_icon_hash, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kTag), tag);

    auto* lock_status { new StatusDelegate(
        QEvent::MouseButtonDblClick, std::to_underlying(LockStatus::kUnlocked), std::to_underlying(LockStatus::kLocked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnum::kLockStatus), lock_status);
}

void MainWindow::TableDelegateP(QTableView* table_view, CSectionConfig& config) const
{
    auto* issued_time { new IssuedTime(config.date_format, false, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kIssuedTime), issued_time);

    auto* unit_price { new Double(config.rate_decimal, 0.0, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kUnitPrice), unit_price);

    auto* line { new Line(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kCode), line);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kDescription), line);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kExternalSku), line);

    auto* document { new Document(sc_->shared_config.document_dir, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kDocument), document);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kMarkStatus), status);

    auto* tree_model_i { static_cast<TreeModelManagement*>(sc_i_.tree_model) };
    auto* itm_filter_model { tree_model_i->IncludeUnit(NodeUnit::IItem) };
    auto* internal_sku { new FilterUnit(tree_model_i->LeafPath(), itm_filter_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kRhsNode), internal_sku);

    auto* tag { new TagDelegate(sc_p_.tag_icon_hash, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumP::kTag), tag);
}

void MainWindow::TableDelegateO(QTableView* table_view, CSectionConfig& config, Section section) const
{
    auto* tree_model_i { static_cast<TreeModelManagement*>(sc_i_.tree_model) };
    auto* itm_filter_model { tree_model_i->IncludeUnit(NodeUnit::IItem) };

    auto* issued_time { new IssuedTimeR(datetime_format::kTime, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kIssuedTime), issued_time);

    auto* internal_sku { new FilterUnit(tree_model_i->LeafPath(), itm_filter_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kRhsNode), internal_sku);

    auto* line { new Line(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kDescription), line);

    auto* price { new Double(config.rate_decimal, 0.0, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kUnitPrice), price);

    auto* quantity { new Double(config.quantity_decimal, kDoubleLowest, kDoubleMax, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kCount), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kMeasure), quantity);

    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kInitial), amount);

    const auto& sc { section == Section::kSale ? sc_sale_ : sc_purchase_ };
    auto* tag { new TagDelegate(sc.tag_icon_hash, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kTag), tag);

    auto* document { new Document(sc.shared_config.document_dir, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kDocument), document);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumO::kMarkStatus), status);
}

void MainWindow::DelegateStatementPrimary(QTableView* table_view, CSectionConfig& config) const
{
    auto* quantity { new DoubleNoneZeroR(config.amount_decimal, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::PrimaryField::kCount), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(statement::PrimaryField::kMeasure), quantity);

    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::PrimaryField::kAmount), amount);
}

void MainWindow::DelegateStatementSecondary(QTableView* table_view, CSectionConfig& config) const
{
    auto* quantity { new DoubleNoneZeroR(config.quantity_decimal, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kCount), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kMeasure), quantity);

    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kAmount), amount);

    auto* employee { new NodeNameR(sc_p_.tree_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kEmployee), employee);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kStatus), status);

    auto* issued_time { new IssuedTimeR(config.date_format, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kIssuedTime), issued_time);
}

void MainWindow::DelegateStatementSecondarySummary(QTableView* table_view, CSectionConfig& config) const
{
    auto* quantity { new DoubleNoneZeroR(config.quantity_decimal, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kCount), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kMeasure), quantity);

    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::SecondaryField::kAmount), amount);
}

void MainWindow::DelegateStatementTertiary(QTableView* table_view, CSectionConfig& config) const
{
    auto* quantity { new DoubleNoneZeroR(config.quantity_decimal, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kCount), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kMeasure), quantity);

    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kAmount), amount);

    auto* unit_price { new DoubleNoneZeroR(config.rate_decimal, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kUnitPrice), unit_price);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kStatus), status);

    auto* issued_time { new IssuedTimeR(config.date_format, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kIssuedTime), issued_time);

    auto* node_path { new NodePathR(sc_i_.tree_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kInternalSku), node_path);
}

void MainWindow::DelegateStatementTertiarySummary(QTableView* table_view, CSectionConfig& config) const
{
    auto* quantity { new DoubleNoneZeroR(config.quantity_decimal, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kCount), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kMeasure), quantity);

    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(statement::TertiaryField::kAmount), amount);
}

void MainWindow::DelegateSettlementPrimary(QTableView* table_view, CSectionConfig& config) const
{
    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::PrimaryField::kAmount), amount);

    auto* status_r { new StatusR(std::to_underlying(SettlementStatus::kReleased), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::PrimaryField::kStatus), status_r);

    auto* issued_time { new IssuedTimeR(datetime_format::kDashedDate, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::PrimaryField::kIssuedTime), issued_time);

    auto* name { new NodeNameR(sc_p_.tree_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::PrimaryField::kPartner), name);
}

void MainWindow::DelegateSettlementSecondary(QTableView* table_view, CSectionConfig& config) const
{
    auto* amount { new DoubleNoneZeroR(config.amount_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::SecondaryField::kAmount), amount);

    auto* employee { new NodeNameR(sc_p_.tree_model, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::SecondaryField::kEmployee), employee);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(SettlementStatus::kRecalled), std::to_underlying(SettlementStatus::kReleased), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::SecondaryField::kIsSettled), status);

    auto* issued_time { new IssuedTimeR(datetime_format::kDashedDate, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(settlement::SecondaryField::kIssuedTime), issued_time);
}

void MainWindow::DelegateTag(QTableView* table_view) const
{
    auto* color { new Color(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(tag::RowField::kColor), color);

    auto* line { new Line(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(tag::RowField::kName), line);
}

void MainWindow::DelegateWorkspaceMember(QTableView* table_view) const
{
    auto* created_time { new IssuedTimeR(datetime_format::kDashedDate, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kCreatedTime), created_time);

    auto* workspace_role { new WorkspaceRoleDelegate(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kWorkspaceRole), workspace_role);

    auto* finance_permissions { new SectionPermissionsDelegate(Section::kFinance, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kFinancePermissions), finance_permissions);

    auto* task_permissions { new SectionPermissionsDelegate(Section::kTask, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kTaskPermissions), task_permissions);

    auto* inventory_permissions { new SectionPermissionsDelegate(Section::kInventory, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kInventoryPermissions), inventory_permissions);

    auto* partner_permissions { new SectionPermissionsDelegate(Section::kPartner, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kPartnerPermissions), partner_permissions);

    auto* sale_permissions { new SectionPermissionsDelegate(Section::kSale, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kSalePermissions), sale_permissions);

    auto* purchase_permissions { new SectionPermissionsDelegate(Section::kPurchase, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kPurchasePermissions), purchase_permissions);

    auto* reimbursement_permissions { new SectionPermissionsDelegate(Section::kReimbursement, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(workspace::RowField::kReimbursementPermissions), reimbursement_permissions);
}

void MainWindow::DelegateAuditLog(QTableView* table_view) const
{
    auto* audit_text { new AuditTextDelegate(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kBefore), audit_text);
    table_view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kAfter), audit_text);

    auto* field { new IntStringR(audit_info_.target_field_map, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetField), field);

    auto* operation { new IntStringR(audit_info_.target_operation_map, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetOperation), operation);

    auto* type { new IntStringR(audit_info_.target_type_map, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetType), type);
}

void MainWindow::DelegatePeriodClose(QTableView* table_view) const
{
    const auto& section_config { sc_f_.section_config };

    auto* quantity = new DoubleNoneZeroR(section_config.quantity_decimal, string_const::kFourDigits, table_view);
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kLhsDebit), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kRhsDebit), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kLhsCredit), quantity);
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kRhsCredit), quantity);

    auto* rate { new DoubleNoneZeroR(section_config.rate_decimal, string_const::kFourDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kLhsRate), rate);
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kRhsRate), rate);

    auto* tree_model_f { static_cast<TreeModelManagement*>(sc_f_.tree_model) };
    auto* path { new SearchPathTableR(tree_model_f->LeafPath(), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kLhsNode), path);
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kRhsNode), path);

    auto* issued_time { new IssuedTimeR(section_config.date_format, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kIssuedTime), issued_time);

    auto* status { new StatusR(std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kMarkStatus), status);

    auto* cash_kind { new IntStringNoneZeroR(finance_info_.cash_kind_map, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kCashKind), cash_kind);

    auto* lock_status { new StatusR(std::to_underlying(LockStatus::kLocked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(FullEntryEnumF::kLockStatus), lock_status);
}

void MainWindow::DelegateInventoryHeat(QTableView* table_view) const
{
    auto* tree_model_i { static_cast<TreeModelManagement*>(sc_i_.tree_model) };
    auto* path { new SearchPathTableR(tree_model_i->LeafPath(), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(inventory_heat::RowField::kInventoryNode), path);

    auto* quantity { new DoubleR(sc_i_.section_config.quantity_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(inventory_heat::RowField::kTotalQuantity), quantity);

    auto* score { new DoubleNoneDecimalR(string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(inventory_heat::RowField::kHeatScore), score);
}

void MainWindow::DelegatePartnerHeat(QTableView* table_view) const
{
    auto* tree_model_p { static_cast<TreeModelManagement*>(sc_p_.tree_model) };
    auto* path { new SearchPathTableR(tree_model_p->LeafPath(), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(partner_heat::RowField::kPartnerNode), path);

    auto* quantity { new DoubleR(sc_p_.section_config.quantity_decimal, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(partner_heat::RowField::kTotalQuantity), quantity);

    auto* score { new DoubleNoneDecimalR(string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(partner_heat::RowField::kHeatScore), score);
}

void MainWindow::DelegateBalanceSheet(QTreeView* view) const
{
    const auto& info { sc_f_.info };

    auto* amount { new AmountR(sc_f_.section_config.amount_decimal, sc_f_.shared_config.default_unit, info.unit_symbol_map, string_const::kEightDigits, view) };
    view->setItemDelegateForColumn(std::to_underlying(balance_sheet::RowField::kClosingBalance), amount);
    view->setItemDelegateForColumn(std::to_underlying(balance_sheet::RowField::kOpeningBalance), amount);
    view->setItemDelegateForColumn(std::to_underlying(balance_sheet::RowField::kChangeAmount), amount);

    auto* direction_rule { new BoolStringR(info.rule_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(balance_sheet::RowField::kDirectionRule), direction_rule);

    auto* kind { new IntStringR(info.kind_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(balance_sheet::RowField::kKind), kind);

    auto* growth_rate { new PercentageDelegateR(view) };
    view->setItemDelegateForColumn(std::to_underlying(balance_sheet::RowField::kChangeRate), growth_rate);
}

void MainWindow::DelegateIncomeStatement(QTreeView* view) const
{
    const auto& info { sc_f_.info };

    auto* amount { new AmountR(sc_f_.section_config.amount_decimal, sc_f_.shared_config.default_unit, info.unit_symbol_map, string_const::kEightDigits, view) };
    view->setItemDelegateForColumn(std::to_underlying(income_statement::RowField::kFinalTotal), amount);
    view->setItemDelegateForColumn(std::to_underlying(income_statement::RowField::kYoyFinalTotal), amount);
    view->setItemDelegateForColumn(std::to_underlying(income_statement::RowField::kMomFinalTotal), amount);

    auto* growth_rate { new PercentageDelegateR(view) };
    view->setItemDelegateForColumn(std::to_underlying(income_statement::RowField::kYoyGrowthRate), growth_rate);
    view->setItemDelegateForColumn(std::to_underlying(income_statement::RowField::kMomGrowthRate), growth_rate);

    auto* direction_rule { new BoolStringR(info.rule_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(income_statement::RowField::kDirectionRule), direction_rule);

    auto* kind { new IntStringR(info.kind_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(income_statement::RowField::kKind), kind);
}

void MainWindow::DelegateCashFlowStatement(QTreeView* view) const
{
    const auto& info { sc_f_.info };

    auto* amount { new AmountR(sc_f_.section_config.amount_decimal, sc_f_.shared_config.default_unit, info.unit_symbol_map, string_const::kEightDigits, view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::RowField::kFinalTotal), amount);

    auto* direction_rule { new BoolStringR(info.rule_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::RowField::kDirectionRule), direction_rule);
}

void MainWindow::DelegateCashFlowStatementCarrier(QTreeView* view) const
{
    const auto& info { sc_f_.info };

    auto* direction_rule { new BoolStringR(info.rule_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::RowField::kDirectionRule), direction_rule);

    auto* tree_model_f { static_cast<TreeModelManagement*>(sc_f_.tree_model) };
    auto* name { new CashFlowNameR(tree_model_f->LeafPath(), view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::RowField::kName), name);
}

void MainWindow::DelegateOrderFilterView(QTableView* view, const SectionInfo& info) const
{
    auto* text { new FilterLineEditDelegate(view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kPartner), text);
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kCode), text);
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kInventory), text);
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kIssuedTime), text);

    // Numeric columns: right-aligned, digits and '.' only
    auto* number { new FilterDoubleDelegate(view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kCount), number);
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kMeasure), number);
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kUnitPrice), number);
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kAmount), number);

    auto* direction_rule { new FilterComboBoxDelegate(info.rule_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kDirectionRule), direction_rule);

    auto* unit { new FilterComboBoxDelegate(info.unit_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kUnit), unit);

    auto* status { new FilterComboBoxDelegate(info.status_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kStatus), status);
}

void MainWindow::DelegateOrderOverview(QTableView* view) const
{
    auto* direction_rule { new BoolStringR(sc_->info.rule_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kDirectionRule), direction_rule);

    auto* unit { new IntStringR(sc_->info.unit_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kUnit), unit);

    auto* status { new IntStringR(sc_->info.status_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kStatus), status);

    auto* quantity { new DoubleNoneZeroR(sc_->section_config.quantity_decimal, string_const::kEightDigits, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kCount), quantity);
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kMeasure), quantity);

    auto* price { new DoubleNoneZeroR(sc_->section_config.rate_decimal, string_const::kEightDigits, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kUnitPrice), price);

    auto* amount { new DoubleNoneZeroR(sc_->section_config.amount_decimal, string_const::kEightDigits, view) };
    view->setItemDelegateForColumn(std::to_underlying(order_overview::RowField::kAmount), amount);
}

void MainWindow::DelegateAuditFilterView(QTableView* view) const
{
    auto* text { new FilterLineEditDelegate(view) };
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetId), text);
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kUserId), text);
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kLhsNodeName), text);
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kRhsNodeName), text);
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kCreatedTime), text);
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetCode), text);
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kBefore), text);
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kAfter), text);

    auto* type { new FilterComboBoxDelegate(audit_info_.target_type_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetType), type);

    auto* operation { new FilterComboBoxDelegate(audit_info_.target_operation_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetOperation), operation);

    auto* field { new FilterComboBoxDelegate(audit_info_.target_field_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(audit::RowField::kTargetField), field);
}

void MainWindow::DelegateStatementFilterView(QTableView* view) const
{
    auto* text { new FilterLineEditDelegate(view) };
    view->setItemDelegateForColumn(std::to_underlying(statement::PrimaryField::kPartnerName), text);

    auto* number { new FilterDoubleDelegate(view) };
    view->setItemDelegateForColumn(std::to_underlying(statement::PrimaryField::kCount), number);
    view->setItemDelegateForColumn(std::to_underlying(statement::PrimaryField::kMeasure), number);
    view->setItemDelegateForColumn(std::to_underlying(statement::PrimaryField::kAmount), number);
}

void MainWindow::TreeDelegateR(QTreeView* tree_view, CSectionInfo& info, CSectionConfig& section) const
{
    auto* issued_time { new IssuedTimeR(section.date_format, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumR::kIssuedTime), issued_time);

    auto* amount { new DoubleNoneZeroR(section.amount_decimal, string_const::kEightDigits, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumR::kInitialTotal), amount);

    auto* status_r { new StatusR(std::to_underlying(ReimbursementStatus::kApproved), tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumR::kStatus), status_r);

    auto* kind { new IntStringR(info.kind_map, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumR::kKind), kind);

    auto* tag { new TagDelegate(sc_r_.tag_icon_hash, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumR::kTag), tag);

    auto* document { new Document(sc_r_.shared_config.document_dir, tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumR::kDocument), document);

    auto* color { new Color(tree_view) };
    tree_view->setItemDelegateForColumn(std::to_underlying(NodeEnumR::kColor), color);
}

void MainWindow::TableDelegateR(QTableView* table_view, CSectionConfig& config) const
{
    auto* line { new Line(table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumR::kDescription), line);

    auto* value { new Double(config.amount_decimal, kDoubleLowest, kDoubleMax, string_const::kEightDigits, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumR::kInitial), value);

    auto* document { new Document(sc_f_.shared_config.document_dir, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumR::kDocument), document);

    auto* issued_time { new IssuedTimeR(datetime_format::kTime, table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumR::kIssuedTime), issued_time);

    auto* status { new StatusDelegate(
        QEvent::MouseButtonRelease, std::to_underlying(MarkStatus::kUnmarked), std::to_underlying(MarkStatus::kMarked), table_view) };
    table_view->setItemDelegateForColumn(std::to_underlying(EntryEnumR::kMarkStatus), status);
}

void MainWindow::DelegateCashFlowStatementWrong(QTableView* view) const
{
    const auto& config { sc_f_.section_config };

    auto* issued_time { new IssuedTimeR(config.date_format, view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kIssuedTime), issued_time);

    auto* value { new DoubleNoneZeroR(config.quantity_decimal, string_const::kFourDigits, view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kLhsDebit), value);
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kLhsCredit), value);
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kRhsDebit), value);
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kRhsCredit), value);

    auto* cash_kind { new IntStringNoneZeroR(finance_info_.cash_kind_map, view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kCashKind), cash_kind);

    auto* node_path { new NodePathR(sc_f_.tree_model, view) };
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kLhsNode), node_path);
    view->setItemDelegateForColumn(std::to_underlying(cash_flow::WrongRowField::kRhsNode), node_path);
}
