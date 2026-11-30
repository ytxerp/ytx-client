#include <QtWidgets/qcolordialog.h>
#include <QtWidgets/qcombobox.h>

#include <QLineEdit>
#include <QResource>
#include <QTest>

#include "mainwindow/mainwindow.h"
#include "testutils.h"
#include "utils/mainutils.h"
#include "utils/nodeutils.h"

using namespace test_utils;

class TestDoubleNode : public QObject {
    Q_OBJECT

private:
    MainWindow* w_ { nullptr };
    QString resource_file_ {};

private:
    bool DoInsert()
    {
        if (!EnsureActive(w_))
            return false;

        const InsertArg arg { RandomInsertArg() };
        w_->on_actionInsertNode_triggered();
        HandleInsertNodeFIT(arg);
        return true;
    }

    bool DoRename()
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

        QList<QUuid> candidates = CollectTestNodes(root);
        if (candidates.isEmpty())
            return false;

        const QUuid target_id = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));
        const QModelIndex row_idx = model->GetIndex(target_id);
        if (!row_idx.isValid())
            return false;

        tree->setCurrentIndex(row_idx);
        tree->scrollTo(row_idx);

        const QString new_name { RandomName("test_", 8) };

        w_->on_actionRename_triggered();
        HandleEditNodeName(new_name);

        qInfo() << Q_FUNC_INFO << new_name;
        return true;
    }

    bool DoChangeDirectionRule()
    {
        if (!EnsureActive(w_))
            return false;

        auto tree = w_->sc_->tree_view;
        if (!tree)
            return false;

        auto model = w_->sc_->tree_model;
        if (!model)
            return false;

        const int col = node::DirectionRuleColumn(w_->sc_->section);
        if (col < 0)
            return false;

        auto* root = model->GetNodeByIndex(QModelIndex());
        if (!root)
            return false;

        QList<QUuid> candidates = CollectTestNodes(root);
        if (candidates.isEmpty())
            return false;

        const QUuid target_id = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));
        const QModelIndex row_idx = model->GetIndex(target_id);
        if (!row_idx.isValid())
            return false;

        const QModelIndex target_idx = model->index(row_idx.row(), col, row_idx.parent());
        if (!target_idx.isValid())
            return false;

        // 选中目标列索引
        tree->setCurrentIndex(target_idx);

        const QRect rect = tree->visualRect(target_idx);
        if (!rect.isValid() || rect.width() <= 0 || rect.height() <= 0)
            return false;

        const QPoint pos = rect.center();

        // 点击并双击该列单元格
        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::qWait(100);
        QTest::mouseDClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, pos);

        auto* node { model->GetNode(target_id) };
        if (!node)
            return false;

        qInfo() << Q_FUNC_INFO << node->name;
        return true;
    }

    bool DoUpdateDesc()
    {
        if (!EnsureActive(w_))
            return false;

        auto tree = w_->sc_->tree_view;
        if (!tree)
            return false;

        auto model = w_->sc_->tree_model;
        if (!model)
            return false;

        const int col = node::DescriptionColumn(w_->sc_->section);
        if (col < 0)
            return false;

        auto* root = model->GetNodeByIndex(QModelIndex());
        if (!root)
            return false;

        QList<QUuid> candidates = CollectTestNodes(root);
        if (candidates.isEmpty())
            return false;

        const QUuid target_id = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));
        const QModelIndex row_idx = model->GetIndex(target_id);
        if (!row_idx.isValid())
            return false;

        const QModelIndex desc_idx = model->index(row_idx.row(), col, row_idx.parent());
        if (!desc_idx.isValid())
            return false;

        tree->setCurrentIndex(desc_idx);
        tree->scrollTo(desc_idx);

        auto* node { model->GetNode(target_id) };
        if (!node)
            return false;

        const QString before_desc = desc_idx.data(Qt::DisplayRole).toString();
        const QString next_desc = RandomName("desc", 8);

        if (!model->setData(desc_idx, next_desc, Qt::EditRole)) {
            qInfo() << "[update_desc] setData failed:" << node->name;
            return false;
        }

        qInfo() << Q_FUNC_INFO << node->name << before_desc << "->" << next_desc;
        return true;
    }

    bool DoChangeColor()
    {
        if (!EnsureActive(w_))
            return false;

        auto tree = w_->sc_->tree_view;
        if (!tree)
            return false;

        auto model = w_->sc_->tree_model;
        if (!model)
            return false;

        const int col = node::ColorColumn(w_->sc_->section);
        if (col < 0)
            return false;

        auto* root = model->GetNodeByIndex(QModelIndex());
        if (!root)
            return false;

        QList<QUuid> candidates = CollectTestNodes(root);
        if (candidates.isEmpty())
            return false;

        const QUuid target_id = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));
        const QModelIndex row_idx = model->GetIndex(target_id);
        if (!row_idx.isValid())
            return false;

        const QModelIndex color_idx = model->index(row_idx.row(), col, row_idx.parent());
        if (!color_idx.isValid())
            return false;

        auto* node { model->GetNode(target_id) };
        if (!node)
            return false;

        tree->setCurrentIndex(color_idx);
        tree->scrollTo(color_idx);

        const QString before_color = color_idx.data(Qt::DisplayRole).toString();
        const QColor target_color(RandomInt(0, 255), RandomInt(0, 255), RandomInt(0, 255), RandomInt(128, 255));

        if (!model->setData(color_idx, target_color, Qt::EditRole))
            return false;

        const QString after_color = color_idx.data(Qt::DisplayRole).toString();

        qInfo() << Q_FUNC_INFO << node->name << before_color << "->" << after_color;
        return true;
    }

    bool DoUpdateDocument()
    {
        if (!EnsureActive(w_))
            return false;

        auto model = w_->sc_->tree_model;
        if (!model)
            return false;

        auto* root = model->GetNodeByIndex(QModelIndex());
        if (!root)
            return false;

        const QList<QUuid> candidates = CollectTestNodes(root);
        if (candidates.isEmpty())
            return false;

        const QUuid target_id = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));

        auto* node = model->GetNode(target_id);
        if (!node)
            return false;

        const QModelIndex row_idx = model->GetIndex(target_id);
        if (!row_idx.isValid())
            return false;

        const int col = DocumentColumn(w_->sc_->section);
        if (col < 0)
            return false;

        const QModelIndex document_idx = model->index(row_idx.row(), col, row_idx.parent());

        if (!document_idx.isValid())
            return false;

        QStringList documents {};
        const int count = RandomInt(0, 5);

        for (int i = 0; i != count; ++i) {
            documents.append(QStringLiteral("documents_%1_%2.pdf").arg(RandomName("test", 3), RandomName("file", 5)));
        }

        const QStringList before = node->document;

        if (!model->setData(document_idx, documents, Qt::EditRole))
            return false;

        qInfo() << Q_FUNC_INFO << node->name << before << "->" << documents;
        return true;
    }

    bool DoDelete()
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

        QList<QUuid> candidates = CollectTestNodes(root);
        if (candidates.isEmpty())
            return false;

        const QUuid pick = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));

        const QModelIndex idx { model->GetIndex(pick) };
        if (!idx.isValid())
            return false;

        tree->setCurrentIndex(idx);
        tree->scrollTo(idx);

        const auto* node { model->GetNode(pick) };

        w_->on_actionDelete_triggered();

        if (node->kind == NodeKind::kBranch)
            HandleDeleteBranch();

        if (node->kind == NodeKind::kLeaf)
            HandleDeleteLeaf();

        qInfo() << Q_FUNC_INFO << node->name << (node->kind == NodeKind::kBranch ? "branch" : "leaf");
        return true;
    }

    bool DoClearColor()
    {
        if (!EnsureActive(w_))
            return false;

        auto tree = w_->sc_->tree_view;
        if (!tree)
            return false;

        auto model = w_->sc_->tree_model;
        if (!model)
            return false;

        const int col = node::ColorColumn(w_->sc_->section);
        if (col < 0)
            return false;

        auto* root = model->GetNodeByIndex(QModelIndex());
        if (!root)
            return false;

        const QList<QUuid> candidates = CollectColoredTestNodes(root);
        if (candidates.isEmpty())
            return false;

        const QUuid target_id = candidates.at(RandomInt(0, static_cast<int>(candidates.size()) - 1));
        const QModelIndex row_idx = model->GetIndex(target_id);
        if (!row_idx.isValid())
            return false;

        tree->setCurrentIndex(row_idx);
        tree->scrollTo(row_idx);

        w_->on_actionClearColor_triggered();

        auto* node { model->GetNode(target_id) };

        qInfo() << Q_FUNC_INFO << node->name;
        return true;
    }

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
        if (candidates.isEmpty())
            return false;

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
        if (!rect.isValid() || rect.width() <= 0 || rect.height() <= 0)
            return false;

        const QPoint pos = rect.center();
        const QString node_name = name_idx.data(Qt::DisplayRole).toString();

        QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, pos);
        QTest::qWait(50);
        QTest::mouseDClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier, pos);

        if (auto tab_widget = w_->sc_->tab_widget; tab_widget && tab_widget->count() > 0) {
            tab_widget->setCurrentIndex(0);
        }

        EnsureActive(w_);
        tree->setFocus(Qt::OtherFocusReason);
        tree->setCurrentIndex(name_idx);

        qInfo() << Q_FUNC_INFO << node_name << "tree_focus:" << tree->hasFocus();
        return true;
    }

    bool DoMoveNode()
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

        QList<QUuid> leaves;
        QList<QUuid> branches;
        CollectTestMoveNodes(root, leaves, branches);

        if (leaves.isEmpty() || branches.isEmpty()) {
            qInfo() << "[move] No test leaves or branches found, skipped.";
            return false;
        }

        const QUuid leaf_id = leaves.at(RandomInt(0, static_cast<int>(leaves.size()) - 1));

        auto* leaf = model->GetNode(leaf_id);
        if (!leaf)
            return false;

        // 排除当前父节点
        QList<QUuid> valid_branches;
        for (const auto& id : std::as_const(branches)) {
            if (id != leaf->parent->id)
                valid_branches.append(id);
        }

        if (valid_branches.isEmpty()) {
            qInfo() << "[move] No valid target branch found, skipped.";
            return false;
        }

        const QUuid target_id = valid_branches.at(RandomInt(0, static_cast<int>(valid_branches.size()) - 1));

        auto* target_branch = model->GetNode(target_id);
        if (!target_branch)
            return false;

        const QUuid old_parent_id = leaf->parent ? leaf->parent->id : QUuid();
        const QString leaf_name = leaf->name;
        const QString target_name = target_branch->name;

        const QModelIndex src_idx = model->GetIndex(leaf_id);
        const QModelIndex dst_idx = model->GetIndex(target_id);

        if (!src_idx.isValid() || !dst_idx.isValid())
            return false;

        tree->scrollTo(src_idx);
        tree->setCurrentIndex(src_idx);

        QMimeData* mime = model->mimeData({ src_idx });
        if (!mime)
            return false;

        const bool can_drop = model->canDropMimeData(mime, Qt::MoveAction, -1, 0, dst_idx);

        if (!can_drop) {
            delete mime;
            qInfo() << "[move] Drop rejected:" << leaf_name << "->" << target_name;
            return false;
        }

        const bool dropped = model->dropMimeData(mime, Qt::MoveAction, -1, 0, dst_idx);

        delete mime;

        if (!dropped)
            return false;

        const QUuid new_parent_id = leaf->parent ? leaf->parent->id : QUuid();
        const bool parent_changed = old_parent_id != new_parent_id;

        qInfo() << Q_FUNC_INFO << leaf_name << "-> branch" << target_name << "parent_changed:" << parent_changed;
        return parent_changed;
    }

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

    void cleanupTestCase()
    {
        w_->hide();
        QTest::qWait(100);
        delete w_;
        w_ = nullptr;
        QResource::unregisterResource(resource_file_);
    }

    void monkey()
    {
        QTRY_VERIFY_WITH_TIMEOUT(w_->findChild<QAction*>("actionInsertNode")->isEnabled(), 15000);

        const std::vector<std::pair<const char*, std::function<bool()>>> actions {
            { "insert", [this] { return DoInsert(); } },
            { "rename", [this] { return DoRename(); } },
            { "delete", [this] { return DoDelete(); } },
            { "direction_rule", [this] { return DoChangeDirectionRule(); } },
            { "description", [this] { return DoUpdateDesc(); } },
            { "document", [this] { return DoUpdateDocument(); } },
            { "open_tab", [this] { return DoOpenNodeTab(); } },
            { "color", [this] { return DoChangeColor(); } },
            { "clear_color", [this] { return DoClearColor(); } },
            { "move node", [this] { return DoMoveNode(); } },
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

            while (auto* m = QApplication::activeModalWidget()) {
                qWarning() << "残留模态窗口:" << m->metaObject()->className();
                m->close();
            }
        }
    }

    void testInsertNodes()
    {
        for (int i = 0; i != 20; ++i) {
            qInfo() << "[T] insert round" << (i + 1) << "/ 20";

            if (!DoInsert()) {
                qWarning() << "[T] insert skipped or unavailable at round" << (i + 1);
                break;
            }

            // 等待服务端响应、树刷新以及可能的弹窗处理
            QTest::qWait(1000);
            QVERIFY(w_->isVisible());

            // 兜底：清理残留模态窗口
            while (auto* m = QApplication::activeModalWidget()) {
                qWarning() << "[T] 残留模态窗口:" << m->metaObject()->className();
                m->close();
            }
        }

        QTest::qWait(500); // 让最后一次响应回来
    }

    void testdeleteNodes()
    {
        for (int i = 0; i != 20; ++i) {
            qInfo() << "[T] delete round" << (i + 1) << "/ 20";

            if (!DoDelete()) {
                qInfo() << "[T] no more test nodes";
                break;
            }

            // 等服务器响应和树刷新；分支确认框也在这段时间内被自动处理
            QTest::qWait(1000);
            QVERIFY(w_->isVisible());

            // 兜底：清理残留模态窗口
            while (auto* m = QApplication::activeModalWidget()) {
                qWarning() << "[T] 残留模态窗口:" << m->metaObject()->className();
                m->close();
            }
        }

        QTest::qWait(500); // 让最后一次响应回来
    }

    void manual()
    {
        w_->show();
        w_->raise();
        w_->activateWindow();

        while (w_->isVisible())
            QTest::qWait(200);
    }
};

QTEST_MAIN(TestDoubleNode)
#include "tst_double_node.moc"