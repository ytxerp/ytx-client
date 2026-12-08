#include "treewidgetf.h"

#include "component/signalblocker.h"
#include "ui_treewidgetf.h"

TreeWidgetF::TreeWidgetF(TreeModel *model, QWidget* parent)
    : TreeWidget(parent)
    , ui(new Ui::TreeWidgetF)
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    ui->treeView->setModel(model);
    model->setParent(ui->treeView);
}

TreeWidgetF::~TreeWidgetF() { delete ui; }

QTreeView* TreeWidgetF::View() const { return ui->treeView; }
