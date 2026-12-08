#include "treewidgetfipt.h"

#include "component/signalblocker.h"
#include "ui_treewidgetfipt.h"

TreeWidgetFIPT::TreeWidgetFIPT(TreeModel* model, QWidget* parent)
    : TreeWidget(parent)
    , ui(new Ui::TreeWidgetFIPT)
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    ui->treeView->setModel(model);
    model->setParent(ui->treeView);
}

TreeWidgetFIPT::~TreeWidgetFIPT() { delete ui; }

QTreeView* TreeWidgetFIPT::View() const { return ui->treeView; }
