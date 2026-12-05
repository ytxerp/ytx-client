#include "component/constantwebsocket.h"
#include "dialog/userprofiledialog.h"
#include "enum/authenum.h"
#include "global/logininfo.h"
#include "global/userprofile.h"
#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "utils/mainwindowutils.h"
#include "websocket/jsongen.h"
#include "websocket/websocket.h"
#include "workspace/workspacedialog.h"

void MainWindow::on_actionProfile_triggered()
{
    qInfo() << Q_FUNC_INFO;

    auto* dialog { new UserProfileDialog() };

    utils::ManageDialog(widget_hash_, dialog);
    dialog->setModal(true);

    dialog->show();
}

void MainWindow::RAccountName(const QString& name)
{
    ui->actionName->setText(name);

    UserProfile& profile { UserProfile::Instance() };
    profile.SetName(name);
}

void MainWindow::RAccountUsername(const QJsonObject& obj)
{
    const auto code { static_cast<AccountUsernameOutcome>(obj[kCode].toInt()) };

    QString title {};
    QString message {};

    switch (code) {
    case AccountUsernameOutcome::kSuccess: {
        const auto username { obj[kUsername].toString() };
        UserProfile& profile { UserProfile::Instance() };
        profile.SetUsername(username);
        return;
    }

    case AccountUsernameOutcome::kInvalidFormat:
        title = tr("Invalid Input");
        message = tr("Username must be 3-32 characters, start with a letter, and contain only lowercase letters, digits, or underscores. No consecutive or "
                     "trailing underscores.");
        break;

    case AccountUsernameOutcome::kAlreadyExists:
        title = tr("Operation Rejected");
        message = tr("This username is already taken. Please choose another one.");
        break;

    case AccountUsernameOutcome::kUserNotFound:
        title = tr("Not Found");
        message = tr("The user account could not be found.");
        break;
    }

    utils::ShowMessage(QMessageBox::Warning, title, message, time_const::kAutoCloseMs);
}

void MainWindow::on_actionWorkspaceManager_triggered()
{
    qInfo() << Q_FUNC_INFO;

    auto* dialog { new WorkspaceDialog(header_info_.workspace) };

    const auto widget_id { utils::ManageDialog(widget_hash_, dialog) };
    dialog->setModal(true);

    const auto message { JsonGen::WorkspaceMember(widget_id, LoginInfo::Instance().Workspace()) };
    WebSocket::Instance()->SendMessage(WsKey::kWorkspaceMemberFetch, message);

    auto* view { dialog->View() };
    InitTableView(view, std::to_underlying(workspace::RowField::kCreatedTime));
    DelegateWorkspaceMember(view);

    dialog->show();
}

void MainWindow::RWorkspaceMember(QUuid widget_id, const QJsonArray& array)
{
    auto widget { widget_hash_.value(widget_id).widget };
    if (!widget)
        return;

    auto* ptr { widget.data() };
    Q_ASSERT(qobject_cast<WorkspaceDialog*>(ptr));

    auto* d_widget { static_cast<WorkspaceDialog*>(ptr) };

    auto* model { d_widget->Model() };
    model->Rebuild(array);
}

void MainWindow::RAccountRoleUpdate()
{
    utils::ShowMessage(QMessageBox::Information, tr("Role Updated"),
        tr("Your account role has been updated. Please log in again to apply the new permissions."), time_const::kAutoCloseMs);
}