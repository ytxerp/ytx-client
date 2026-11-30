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

    void monkey()
    {
        const std::vector<std::pair<const char*, std::function<bool()>>> actions {
            { "Append Entry", [this] { return DoAppendEntry(); } },
            { "Change Linked Node", [this] { return DoChangeLinkedNode(); } },
            { "Change Numeric", [this] { return DoChangeNumeric(); } },
            { "Change Rate", [this] { return DoChangeRate(); } },
            { "Change Linked Node", [this] { return DoChangeLinkedNode(); } },
            { "Change Numeric", [this] { return DoChangeNumeric(); } },
            { "Change Rate", [this] { return DoChangeRate(); } },
            { "Change description", [this] { return DoChangeDesc(); } },
            { "Change document", [this] { return DoChangeDocument(); } },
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

    void openTab()
    {
        QVERIFY(EnsureActive(w_));
        QVERIFY2(DoOpenNodeTab(), "DoOpenNodeTab 返回 false，见上方 [open_tab] 日志");
        QTest::qWait(1000);
    }

    void appendEntries()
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

    void manual()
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
        w_->on_actionAppendEntry_triggered();

        QTest::qWait(1000);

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
        if (!EnsureActive(w_))
            return false;

        auto tab_widget = w_->sc_->tab_widget;
        if (!tab_widget)
            return false;

        auto* current_widget = tab_widget->currentWidget();
        if (!w_->IsTableWidget(current_widget))
            return false;

        auto* table_widget = qobject_cast<TableWidget*>(current_widget);
        if (!table_widget)
            return false;

        auto* view = table_widget->View();
        auto* model = table_widget->Model();

        if (!view || !model)
            return false;

        if (model->rowCount() == 0)
            return false;

        const int row = RandomInt(0, model->rowCount() - 1);

        const int col = entry::LinkedNodeColumn(w_->sc_->section);
        if (col < 0 || col >= model->columnCount())
            return false;

        const QModelIndex index = model->index(row, col);
        if (!index.isValid())
            return false;

        view->scrollTo(index);
        view->setCurrentIndex(index);
        view->edit(index);

        HandleLinkedNodeCombo();

        qInfo() << Q_FUNC_INFO;
        return true;
    }

    bool DoChangeNumeric()
    {
        if (!EnsureActive(w_))
            return false;

        auto tab_widget = w_->sc_->tab_widget;
        if (!tab_widget)
            return false;

        auto* current_widget = tab_widget->currentWidget();
        if (!w_->IsTableWidget(current_widget))
            return false;

        auto* table_widget = qobject_cast<TableWidget*>(current_widget);
        if (!table_widget)
            return false;

        auto* view = table_widget->View();
        auto* model = table_widget->Model();

        if (!view || !model || model->rowCount() == 0)
            return false;

        const auto [first_col, last_col] = entry::NumericColumnRange(w_->sc_->section);

        if (first_col < 0 || last_col < first_col || last_col >= model->columnCount())
            return false;

        const int row = RandomInt(0, model->rowCount() - 1);
        const int col = RandomInt(first_col, last_col);

        const QModelIndex index = model->index(row, col);
        if (!index.isValid())
            return false;

        const double value = RandomDouble(-10000, 10000.0);
        return model->setData(index, value, Qt::EditRole);
    }

    bool DoChangeRate()
    {
        if (!EnsureActive(w_))
            return false;

        auto tab_widget = w_->sc_->tab_widget;
        if (!tab_widget)
            return false;

        auto* current_widget = tab_widget->currentWidget();
        if (!w_->IsTableWidget(current_widget))
            return false;

        auto* table_widget = qobject_cast<TableWidget*>(current_widget);
        if (!table_widget)
            return false;

        auto* model = table_widget->Model();
        if (!model || model->rowCount() == 0)
            return false;

        const int col = RateColumn(w_->sc_->section);
        if (col < 0 || col >= model->columnCount())
            return false;

        const int row = RandomInt(0, model->rowCount() - 1);
        const QModelIndex index = model->index(row, col);

        if (!index.isValid())
            return false;

        const double value = RandomDouble(0.0, 1000.0);

        return model->setData(index, value, Qt::EditRole);
    }

    bool DoChangeDesc()
    {
        if (!EnsureActive(w_))
            return false;

        auto tab_widget = w_->sc_->tab_widget;
        if (!tab_widget)
            return false;

        auto* current_widget = tab_widget->currentWidget();
        if (!w_->IsTableWidget(current_widget))
            return false;

        auto* table_widget = qobject_cast<TableWidget*>(current_widget);
        if (!table_widget)
            return false;

        auto* model = table_widget->Model();
        if (!model || model->rowCount() == 0)
            return false;

        const int col = entry::DescriptionColumn(w_->sc_->section);
        if (col < 0 || col >= model->columnCount())
            return false;

        const int row = RandomInt(0, model->rowCount() - 1);
        const QModelIndex index = model->index(row, col);

        if (!index.isValid())
            return false;

        const QString next_desc = RandomName("desc", 8);

        return model->setData(index, next_desc, Qt::EditRole);
    }

    bool DoChangeDocument()
    {
        if (!EnsureActive(w_))
            return false;

        auto tab_widget = w_->sc_->tab_widget;
        if (!tab_widget)
            return false;

        auto* current_widget = tab_widget->currentWidget();
        if (!w_->IsTableWidget(current_widget))
            return false;

        auto* table_widget = qobject_cast<TableWidget*>(current_widget);
        if (!table_widget)
            return false;

        auto* model = table_widget->Model();
        if (!model || model->rowCount() == 0)
            return false;

        const int col = DocumentColumnEntry(w_->sc_->section);
        if (col < 0 || col >= model->columnCount())
            return false;

        const int row = RandomInt(0, model->rowCount() - 1);
        const QModelIndex index = model->index(row, col);

        if (!index.isValid())
            return false;

        QStringList documents {};
        const int count = RandomInt(0, 5);

        for (int i = 0; i != count; ++i) {
            documents.append(QStringLiteral("%1_%2.pdf").arg(RandomName("test", 3), RandomName("file", 5)));
        }

        return model->setData(index, documents, Qt::EditRole);
    }

    bool DoDeleteEntry()
    {
        if (!EnsureActive(w_))
            return false;

        auto tab_widget = w_->sc_->tab_widget;
        if (!tab_widget)
            return false;

        auto* current_widget = tab_widget->currentWidget();
        if (!w_->IsTableWidget(current_widget))
            return false;

        auto* table_widget = qobject_cast<TableWidget*>(current_widget);
        if (!table_widget)
            return false;

        auto* view = table_widget->View();
        auto* model = table_widget->Model();

        if (!view || !model || model->rowCount() == 0)
            return false;

        const int row = RandomInt(0, model->rowCount() - 1);
        const QModelIndex index = model->index(row, 0);

        if (!index.isValid())
            return false;

        view->scrollTo(index);
        view->setCurrentIndex(index);

        w_->on_actionDelete_triggered();
        return true;
    }

private:
    MainWindow* w_ { nullptr };
    QString resource_file_ {};
};

QTEST_MAIN(TestDoubleEntry)
#include "tst_double_entry.moc"