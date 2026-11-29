#include <QtWidgets/qcolordialog.h>
#include <QtWidgets/qcombobox.h>

#include <QLineEdit>
#include <QResource>
#include <QTest>

#include "mainwindow/mainwindow.h"
#include "testutils.h"
#include "utils/entryutils.h"
#include "utils/mainutils.h"

using namespace test_utils;

class TestDoubleEntry : public QObject {
    Q_OBJECT

private slots:
    void initTestCase()
    {
        resource_file_ = QStringLiteral(PROJECT_SOURCE_DIR) + "/resource/resource.brc";

        QVERIFY2(QFile::exists(resource_file_), qPrintable("找不到: " + resource_file_));
        QVERIFY2(QResource::registerResource(resource_file_), qPrintable("注册失败: " + resource_file_));

        qApp->setStyle(QStringLiteral("Fusion"));
        qApp->setAttribute(Qt::AA_DontUseNativeDialogs);
        qApp->setQuitOnLastWindowClosed(false);
        utils::SetAppIcon(*qApp);
        QCoreApplication::setApplicationName("YTX");

        w_ = new MainWindow();
        w_->show();
        QVERIFY(QTest::qWaitForWindowExposed(w_));

        QVERIFY2(Login(), "登录框未出现或登录按钮不可用");
        QTest::qWait(3000);
    }

    void Monkey()
    {
        const std::vector<std::pair<const char*, std::function<bool()>>> actions {
            { "Append Entry", [this] { return DoAppendEntry(); } },
            { "Append Entry", [this] { return DoAppendEntry(); } },
            { "Change Linked Node", [this] { return DoChangeLinkedNode(); } },
            { "Change Linked Node", [this] { return DoChangeLinkedNode(); } },
            { "Change Debit", [this] { return DoChangeDebit(); } },
            { "Change Debit", [this] { return DoChangeDebit(); } },
            { "Change Rate", [this] { return DoChangeRate(); } },
            { "Change Rate", [this] { return DoChangeRate(); } },
            { "Change Credit", [this] { return DoChangeCredit(); } },
            { "Change Credit", [this] { return DoChangeCredit(); } },
            { "Change description", [this] { return DoChangeDesc(); } },
            { "Change document", [this] { return DoChangeDocument(); } },
            { "Change Issued Time", [this] { return DoChangeIssuedTime(); } },
            { "Change Status", [this] { return DoChangeStatus(); } },
            { "Change Code", [this] { return DoChangeCode(); } },
            { "Mark All", [this] { return DoMarkAll(); } },
            { "Mark None", [this] { return DoMarkNone(); } },
            { "Delete Entry", [this] { return DoDeleteEntry(); } },
        };

        const int steps = qEnvironmentVariable("YTX_STEPS", "50").toInt();
        const int min_ms = qEnvironmentVariable("YTX_MIN_MS", "100").toInt();
        const int max_ms = qEnvironmentVariable("YTX_MAX_MS", "1500").toInt();

        for (int i = 0; i != steps; ++i) {
            const auto& [name, fn] = actions[static_cast<size_t>(RandomInt(0, static_cast<int>(actions.size()) - 1))];
            const int delay = RandomInt(min_ms, max_ms);

            qInfo() << "step" << i << name << "next delay" << delay;
            fn();

            QTest::qWait(delay);
            QVERIFY(w_->isVisible());
        }
    }

    void OpenTab()
    {
        QVERIFY(EnsureActive(w_));
        QVERIFY2(DoOpenNodeTab(), "DoOpenNodeTab 返回 false，见上方 [open_tab] 日志");
        QTest::qWait(1000);
    }

    void AppendEntries()
    {
        QVERIFY(EnsureActive(w_));
        auto* widget = qobject_cast<TableWidget*>(w_->sc_->tab_widget->currentWidget());
        QVERIFY(widget);

        constexpr int kCount = 20;
        for (int i = 0; i != kCount; ++i) {
            QVERIFY2(DoAppendEntry(), qPrintable(QStringLiteral("第 %1 次追加失败").arg(i)));
            QTest::qWait(1000);
        }
    }

    void cleanupTestCase()
    {
        w_->hide();
        QTest::qWait(100);
        delete w_;
        w_ = nullptr;
        QResource::unregisterResource(resource_file_);
    }

    void Manual()
    {
        w_->show();
        w_->raise();
        w_->activateWindow();

        while (w_->isVisible())
            QTest::qWait(200);
    }

private:
    bool DoOpenNodeTab()
    {
        if (!EnsureActive(w_))
            return false;

        auto tree = w_->sc_->tree_view;
        if (!tree)
            return false;

        auto model = w_->sc_->tree_model;
        if (!model)
            return false;

        auto* root = model->GetNodeByIndex(QModelIndex());
        if (!root)
            return false;

        const QList<QUuid> candidates = CollectTestLeafNodes(root);

        if (candidates.isEmpty()) {
            qWarning() << "[open_tab] no leaf candidates";
            return false;
        }

        const QUuid target_id = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));
        const QModelIndex row_idx = model->GetIndex(target_id);
        if (!row_idx.isValid())
            return false;

        const QModelIndex name_idx = model->index(row_idx.row(), 0, row_idx.parent());
        if (!name_idx.isValid())
            return false;

        tree->scrollTo(name_idx);
        tree->setCurrentIndex(name_idx);

        const QRect rect = tree->visualRect(name_idx);
        if (!rect.isValid() || rect.width() <= 0 || rect.height() <= 0) {
            qWarning() << "[open_tab] invalid rect" << rect;
            return false;
        }

        const QPoint pos = rect.center();
        const QString node_name = name_idx.data(Qt::DisplayRole).toString();

        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::qWait(500);
        QTest::mouseDClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::qWait(3000);

        qInfo() << "[open_tab]" << node_name;
        return true;
    }

    bool DoAppendEntry()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        auto* view { table->View() };
        w_->on_actionAppendEntry_triggered();

        QTest::qWait(500);

        const QModelIndex current = view->currentIndex();
        if (!current.isValid())
            return false;

        const auto [first_col, last_col] = entry::NumericColumnRange(w_->sc_->section);

        const QModelIndex debit_index = current.siblingAtColumn(first_col);
        const QModelIndex credit_index = current.siblingAtColumn(last_col);
        const QModelIndex rate_index = current.siblingAtColumn(RateColumn(w_->sc_->section));

        if (!debit_index.isValid() || !credit_index.isValid() || !rate_index.isValid())
            return false;

        auto* model = table->Model();

        // Debit
        view->setCurrentIndex(debit_index);
        model->setData(debit_index, RandomDouble(-10000.0, 10000.0), Qt::EditRole);
        QTest::qWait(100);

        // Credit
        view->setCurrentIndex(credit_index);
        model->setData(credit_index, RandomDouble(-10000.0, 10000.0), Qt::EditRole);
        QTest::qWait(100);

        // Rate
        const double min_rate = w_->sc_->section == Section::kFinance ? 0.000001 : 0.0;
        view->setCurrentIndex(rate_index);
        model->setData(rate_index, RandomDouble(min_rate, 1000.0), Qt::EditRole);

        QTest::qWait(500);

        w_->on_actionJumpEntry_triggered();

        QComboBox* combo = nullptr;
        if (!QTest::qWaitFor(
                [&] {
                    combo = qobject_cast<QComboBox*>(QApplication::focusWidget());
                    if (!combo)
                        if (auto* fw = QApplication::focusWidget())
                            combo = fw->parentWidget() ? qobject_cast<QComboBox*>(fw->parentWidget()) : nullptr;
                    return combo != nullptr && combo->isVisible();
                },
                1000)) {
            qWarning() << "[jump] combobox 未出现";
            return false;
        }

        const int count = combo->count();
        if (count <= 0)
            return false;

        const int idx = RandomInt(0, count - 1);
        combo->setCurrentIndex(idx);

        QTest::keyClick(combo, Qt::Key_Return);

        qInfo() << Q_FUNC_INFO;
        return true;
    }

    bool DoChangeLinkedNode()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const int col = entry::LinkedNodeColumn(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, col);
        if (!index.isValid())
            return false;

        table->View()->edit(index);

        HandleLinkedNodeCombo();

        qInfo() << Q_FUNC_INFO;
        return true;
    }

    bool DoChangeDebit()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const auto [first_col, last_col] = entry::NumericColumnRange(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, first_col);
        if (!index.isValid())
            return false;

        return table->Model()->setData(index, RandomDouble(-10000.0, 10000.0), Qt::EditRole);
    }

    bool DoChangeCredit()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const auto [first_col, last_col] = entry::NumericColumnRange(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, last_col);
        if (!index.isValid())
            return false;

        return table->Model()->setData(index, RandomDouble(-10000.0, 10000.0), Qt::EditRole);
    }

    bool DoChangeRate()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const int col = RateColumn(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, col);
        if (!index.isValid())
            return false;

        return table->Model()->setData(index, RandomDouble(0.0, 1000.0), Qt::EditRole);
    }

    bool DoChangeDesc()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const int col = entry::DescriptionColumn(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, col);
        if (!index.isValid())
            return false;

        return table->Model()->setData(index, RandomString("desc", 8), Qt::EditRole);
    }

    bool DoChangeDocument()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const int col = DocumentColumnEntry(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, col);
        if (!index.isValid())
            return false;

        return table->Model()->setData(index, RandomStringList(), Qt::EditRole);
    }

    bool DoChangeIssuedTime()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const int col = entry::IssuedTimeColumn(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, col);
        if (!index.isValid())
            return false;

        const QDateTime issued_time = QDateTime::currentDateTime().addSecs(RandomInt(-30 * 24 * 60 * 60, 30 * 24 * 60 * 60));

        return table->Model()->setData(index, issued_time, Qt::EditRole);
    }

    bool DoChangeStatus()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const int col = entry::MarkStatusColumn(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, col);
        if (!index.isValid())
            return false;

        const int status = table->Model()->data(index, Qt::EditRole).toInt();
        if (status != 0 && status != 1)
            return false;

        return table->Model()->setData(index, 1 - status, Qt::EditRole);
    }

    bool DoChangeCode()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const int col = CodeColumnEntry(w_->sc_->section);

        const QModelIndex index = GetRandomEntryIndex(table, col);
        if (!index.isValid())
            return false;

        return table->Model()->setData(index, RandomString("code", 3), Qt::EditRole);
    }

    bool DoDeleteEntry()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        const QModelIndex index = GetRandomEntryIndex(table, 0);
        if (!index.isValid())
            return false;

        w_->on_actionDelete_triggered();
        return true;
    }

    bool DoMarkAll()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        w_->on_actionMarkAll_triggered();
        return true;
    }

    bool DoMarkNone()
    {
        auto* table = GetActiveTable();
        if (!table)
            return false;

        w_->on_actionMarkNone_triggered();
        return true;
    }

private:
    TableWidget* GetActiveTable()
    {
        if (!EnsureActive(w_))
            return nullptr;

        auto tab_widget = w_->sc_->tab_widget;
        if (!tab_widget)
            return nullptr;

        auto* current_widget = tab_widget->currentWidget();
        if (!w_->IsTableWidget(current_widget))
            return nullptr;

        return qobject_cast<TableWidget*>(current_widget);
    }

    QModelIndex GetRandomEntryIndex(TableWidget* table_widget, int col)
    {
        if (!table_widget)
            return {};

        auto* view = table_widget->View();
        auto* model = table_widget->Model();

        if (!view || !model || model->rowCount() == 0)
            return {};

        if (col < 0 || col >= model->columnCount())
            return {};

        const int row = RandomInt(0, model->rowCount() - 1);

        const QModelIndex index = model->index(row, col);
        if (!index.isValid())
            return {};

        view->scrollTo(index);
        view->setCurrentIndex(index);

        return index;
    }

private:
    MainWindow* w_ { nullptr };
    QString resource_file_ {};
};

QTEST_MAIN(TestDoubleEntry)
#include "tst_double_entry.moc"