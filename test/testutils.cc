#include "testutils.h"

#include <QtWidgets/qcombobox.h>
#include <QtWidgets/qradiobutton.h>
#include <qcheckbox.h>

#include <QLineEdit>
#include <QMessageBox>
#include <QQueue>
#include <QRandomGenerator>
#include <QTest>

#include "dialog/deletenode/leafdeletedialog.h"

namespace test_utils {

InsertArg RandomInsertArg()
{
    return {
        .name = RandomString("test"),
        .kind = RandomInt(0, 1),
        .unit = RandomInt(0, 3),
        .direction_rule = RandomInt(0, 1) == 1,
    };
}

QString RandomString(const QString& prefix, int length)
{
    static const QString chars { QStringLiteral("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789") };
    QString result { prefix };
    for (int i = 0; i != length; ++i)
        result.append(chars.at(QRandomGenerator::global()->bounded(chars.size())));
    return result;
}

int RandomInt(int min, int max) { return QRandomGenerator::global()->bounded(min, max + 1); }

QString RandomText(const QString& prefix, int length = 6) { return RandomString(prefix, length); }

void HandleEditNodeName(const QString& new_name)
{
    QDialog* dlg = nullptr;

    const bool appeared = QTest::qWaitFor(
        [&] {
            dlg = qobject_cast<QDialog*>(QApplication::activeModalWidget());

            return dlg && dlg->findChild<QLineEdit*>("lineName") && dlg->findChild<QPushButton*>("pBtnOk") && dlg->findChild<QPushButton*>("pBtnCancel");
        },
        10000);

    if (!appeared) {
        qWarning() << "[rename dialog] 改名对话框未出现";
        return;
    }

    QPointer<QDialog> dialog { dlg };
    QPointer<QLineEdit> line { dlg->findChild<QLineEdit*>("lineName") };
    QPointer<QPushButton> ok { dlg->findChild<QPushButton*>("pBtnOk") };
    QPointer<QPushButton> cancel { dlg->findChild<QPushButton*>("pBtnCancel") };

    if (!dialog || !line || !ok || !cancel) {
        if (dialog)
            dialog->reject();
        return;
    }

    line->setFocus();
    line->selectAll();
    QTest::keyClicks(line.data(), new_name);

    const bool confirm = RandomInt(0, 1) == 1;
    qInfo() << "[rename dialog] ->" << (confirm ? "OK" : "Cancel");

    if (confirm && ok->isEnabled())
        QTest::mouseClick(ok.data(), Qt::LeftButton);
    else
        QTest::mouseClick(cancel.data(), Qt::LeftButton);
}

void HandleDeleteBranch()
{
    QMessageBox* dlg = nullptr;

    const bool appeared = QTest::qWaitFor(
        [&] {
            for (auto* widget : QApplication::topLevelWidgets()) {
                auto* box = qobject_cast<QMessageBox*>(widget);
                if (box && box->isVisible() && box->button(QMessageBox::Yes) && box->button(QMessageBox::Cancel)) {
                    dlg = box;
                    return true;
                }
            }
            return false;
        },
        10000);

    if (!appeared) {
        qWarning() << "[delete branch] 删除确认框未出现";
        return;
    }

    auto* yes = dlg->button(QMessageBox::Yes);
    auto* cancel = dlg->button(QMessageBox::Cancel);

    const bool confirm = RandomInt(0, 1) == 1;
    qInfo() << "[delete branch] confirm dialog ->" << (confirm ? "Yes" : "Cancel");

    (confirm ? yes : cancel)->click();
}

void HandleDeleteLeaf()
{
    LeafDeleteDialog* dlg = nullptr;

    const bool appeared = QTest::qWaitFor(
        [&] {
            for (auto* widget : QApplication::topLevelWidgets()) {
                auto* dialog = qobject_cast<LeafDeleteDialog*>(widget);
                if (dialog && dialog->isVisible()) {
                    dlg = dialog;
                    return true;
                }
            }
            return false;
        },
        1000);

    if (!appeared) {
        qWarning() << "[delete leaf] 删除对话框未出现";
        return;
    }

    QPointer<LeafDeleteDialog> dialog { dlg };
    QPointer<QCheckBox> check = dlg->findChild<QCheckBox*>("chkBoxDelete");
    QPointer<QPushButton> ok = dlg->findChild<QPushButton*>("pBtnOk");

    if (!dialog || !check || !ok) {
        qWarning() << "[delete leaf] 对话框控件不完整";
        if (dialog)
            dialog->reject();
        return;
    }

    // 统一选择删除关联内容
    if (!check->isChecked())
        check->setChecked(true);

    if (ok->isEnabled())
        QTest::mouseClick(ok.data(), Qt::LeftButton);
    else
        dialog->reject();
}

void FillLine(QDialog* dlg, const char* object_name, const QString& text)
{
    auto* line = dlg->findChild<QLineEdit*>(object_name);
    if (!line)
        return;

    line->setFocus();
    line->clear();
    QTest::keyClicks(line, text);
    emit line->editingFinished();
}

void HandleInsertNodeFIT(const InsertArg& arg)
{
    QDialog* dlg = nullptr;

    const bool appeared = QTest::qWaitFor(
        [&] {
            dlg = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            return dlg != nullptr;
        },
        10000);

    if (!appeared) {
        qWarning() << "[insert dialog] 对话框未出现";
        return;
    }

    qInfo() << "dialog:" << dlg->metaObject()->className();

    if (QString(dlg->metaObject()->className()) != "InsertNodeFIT") {
        dlg->reject();
        return;
    }

    QPointer<QDialog> dialog { dlg };

    if (auto* kind_btn = dlg->findChild<QRadioButton*>(arg.kind == 0 ? "rBtnBranch" : "rBtnLeaf"))
        kind_btn->click();

    if (auto* rule_btn = dlg->findChild<QRadioButton*>(arg.direction_rule ? "rBtnDICD" : "rBtnDDCI"); rule_btn && rule_btn->isEnabled())
        rule_btn->click();

    FillLine(dlg, "lineName", arg.name);
    FillLine(dlg, "lineCode", arg.code);
    FillLine(dlg, "lineDescription", arg.description);

    if (auto* combo = dlg->findChild<QComboBox*>("comboUnit"); combo && combo->isEnabled() && combo->count() > 0)
        combo->setCurrentIndex(qMin(arg.unit, combo->count() - 1));

    QPointer<QPushButton> ok { dlg->findChild<QPushButton*>("pBtnOk") };
    QPointer<QPushButton> cancel { dlg->findChild<QPushButton*>("pBtnCancel") };

    if (!dialog)
        return;

    const bool confirm = RandomInt(0, 1) == 1;
    qInfo() << "[dialog]" << dialog->metaObject()->className() << "->" << (confirm ? "OK" : "Cancel");

    if (confirm && ok && ok->isEnabled())
        QTest::mouseClick(ok.data(), Qt::LeftButton);
    else if (cancel)
        QTest::mouseClick(cancel.data(), Qt::LeftButton);
    else
        dialog->reject();
}

QPushButton* FindButton(const QString& object_name)
{
    QWidget* active = QApplication::activeModalWidget();
    if (!active)
        active = QApplication::activeWindow();
    if (!active)
        return nullptr;

    auto* b = active->findChild<QPushButton*>(object_name);
    return (b && b->isVisible()) ? b : nullptr;
}

QPushButton* FindLoginButton()
{
    const auto tops = QApplication::topLevelWidgets();
    for (QWidget* top : tops) {
        if (!top->isVisible())
            continue;
        if (auto* b = top->findChild<QPushButton*>("pushButtonLogin"); b && b->isVisible())
            return b;
    }
    return nullptr;
}

bool Login()
{
    QPushButton* btn = nullptr;
    if (!QTest::qWaitFor([&] { return (btn = FindLoginButton()) != nullptr; }, 5000))
        return false;
    if (!btn->isEnabled())
        return false;
    QTest::mouseClick(btn, Qt::LeftButton);
    return true;
}

bool EnsureActive(QWidget* w)
{
    if (!w) {
        qWarning() << "目标窗口为空";
        return false;
    }

    for (int i = 0; i != 3; ++i) {
        w->raise();
        w->activateWindow();
        if (QTest::qWaitFor([&] { return QApplication::activeWindow() == w; }, 1000))
            return true;
    }
    qWarning() << "主窗口未能激活, active:" << QApplication::activeWindow();
    return false;
}

QList<QUuid> CollectTestLeafNodes(Node* root)
{
    QList<QUuid> candidates {};
    if (!root)
        return candidates;

    QQueue<Node*> queue {};
    queue.enqueue(root);

    while (!queue.isEmpty()) {
        auto* parent = queue.dequeue();

        for (auto* child : std::as_const(parent->children)) {
            if (!child || !child->IsValid())
                continue;

            if (child->kind == NodeKind::kBranch) {
                queue.enqueue(child);
                continue;
            }

            if (child->kind == NodeKind::kLeaf && child->name.startsWith("test", Qt::CaseInsensitive)) {
                candidates.append(child->id);
            }
        }
    }

    return candidates;
}

QList<QUuid> CollectTestNodes(Node* root)
{
    QList<QUuid> candidates {};
    if (!root)
        return candidates;

    QQueue<Node*> queue {};
    queue.enqueue(root);

    while (!queue.isEmpty()) {
        auto* node = queue.dequeue();

        for (auto* child : std::as_const(node->children)) {
            if (!child || !child->IsValid())
                continue;

            if (child->name.startsWith("test", Qt::CaseInsensitive))
                candidates.append(child->id);

            if (child->kind == NodeKind::kBranch)
                queue.enqueue(child);
        }
    }

    return candidates;
}

QList<QUuid> CollectColoredTestNodes(Node* root)
{
    QList<QUuid> candidates {};
    if (!root)
        return candidates;

    QQueue<Node*> queue {};
    queue.enqueue(root);

    while (!queue.isEmpty()) {
        auto* node = queue.dequeue();

        for (auto* child : std::as_const(node->children)) {
            if (!child || !child->IsValid())
                continue;

            if (child->name.startsWith("test", Qt::CaseInsensitive) && !child->color.isEmpty()) {
                candidates.append(child->id);
            }

            if (child->kind == NodeKind::kBranch)
                queue.enqueue(child);
        }
    }

    return candidates;
}

void CollectTestMoveNodes(Node* root, QList<QUuid>& leaves, QList<QUuid>& branches)
{
    if (!root)
        return;

    QQueue<Node*> queue {};
    queue.enqueue(root);

    while (!queue.isEmpty()) {
        auto* node = queue.dequeue();

        for (auto* child : std::as_const(node->children)) {
            if (!child || !child->IsValid())
                continue;

            if (child->name.startsWith("test", Qt::CaseInsensitive)) {
                if (child->kind == NodeKind::kLeaf)
                    leaves.append(child->id);
                else if (child->kind == NodeKind::kBranch)
                    branches.append(child->id);
            }

            if (child->kind == NodeKind::kBranch)
                queue.enqueue(child);
        }
    }
}

void HandleLinkedNodeCombo()
{
    QComboBox* combo = nullptr;

    const bool appeared = QTest::qWaitFor(
        [&] {
            combo = qobject_cast<QComboBox*>(QApplication::focusWidget());
            return combo && combo->isVisible();
        },
        3000);

    if (!appeared) {
        qWarning() << "[linked_node] ComboBox 未出现";
        return;
    }

    QPointer<QComboBox> box { combo };

    if (!box || box->count() <= 1)
        return;

    const int current = box->currentIndex();

    int target = RandomInt(0, box->count() - 1);
    if (target == current) {
        target = (target + 1) % box->count();
    }

    qInfo() << "[linked_node] index" << current << "->" << target;

    box->setCurrentIndex(target);
    QTest::keyClick(box.data(), Qt::Key_Enter);
}

double RandomDouble(double min, double max) { return QRandomGenerator::global()->generateDouble() * (max - min) + min; }

QStringList RandomStringList()
{
    QStringList list {};
    const int count { RandomInt(0, 5) };

    for (int i = 0; i != count; ++i) {
        list.append(QStringLiteral("%1_%2.pdf").arg(RandomString("test", 3), RandomString("file", 5)));
    }

    return list;
}

}