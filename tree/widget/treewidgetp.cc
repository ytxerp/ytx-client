#include "treewidgetp.h"

#include "component/signalblocker.h"
#include "ui_treewidgetp.h"

TreeWidgetP::TreeWidgetP(TreeModel* model, QWidget* parent)
    : TreeWidget(parent)
    , ui(new Ui::TreeWidgetP)
{
    ui->setupUi(this);
    SignalBlocker blocker(this);

    ui->treeView->setModel(model);
    model->setParent(ui->treeView);
}

TreeWidgetP::~TreeWidgetP() { delete ui; }

QTreeView* TreeWidgetP::View() const { return ui->treeView; }
