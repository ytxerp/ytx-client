#include "treewidgetit.h"

#include "component/signalblocker.h"
#include "ui_treewidgetit.h"

TreeWidgetIT::TreeWidgetIT(TreeModel* model, QWidget* parent)
    : TreeWidget(parent)
    , ui(new Ui::TreeWidgetIT)
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    ui->treeView->setModel(model);
    model->setParent(ui->treeView);
}

TreeWidgetIT::~TreeWidgetIT() { delete ui; }

QTreeView* TreeWidgetIT::View() const { return ui->treeView; }
