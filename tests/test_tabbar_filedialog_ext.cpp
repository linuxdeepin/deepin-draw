// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for TabBarWgt and FileSelectDialog (issue V-7618 group 10)
 *
 * Source: src/frame/cmultiptabbarwidget.h/.cpp
 *
 * Target methods:
 *   TabBarWgt::onTabCountChanged(int index)
 *   FileSelectDialog::checkAndBuildPath(const QString &path)
 *   FileSelectDialog::exec()
 *
 * Branch list for FileSelectDialog::exec:
 *   B1: stale result is cleared before the dialog runs
 *       | case: RejectedDialog_ClearsStaleResult_Empty
 *   B2: DFileDialog is rejected -> return QDialog::Rejected
 *       | case: RejectedDialog_ClearsStaleResult_Empty
 *   B3: accepted selection is checked and normalized by checkAndBuildPath
 *       | case: AcceptedLegalFile_PersistsSelection_Successfully
 *   B4: legal, unopened path is stored and persisted by saveSetting
 *       | case: AcceptedLegalFile_PersistsSelection_Successfully
 *   B5: accepted legal path is already open -> reject without storing it
 *       | case: AcceptedOpenedFile_RejectsSelection_ClearsResult
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QTemporaryDir>
#include <QTimer>

#define protected public
#define private public
#include "cmultiptabbarwidget.h"
#include "publicApi.h"
#undef protected
#undef private

class FileSelectDialogExecTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_NE(drawApp, nullptr);
        ASSERT_NE(drawApp->topMainWindow(), nullptr);
        ASSERT_NE(drawApp->topMainWindow()->drawBoard(), nullptr);

        oldPath = drawApp->defaultFileDialogPath();
        oldFilter = drawApp->defaultFileDialogNameFilter();
    }

    void TearDown() override
    {
        drawApp->setDefaultFileDialogPath(oldPath);
        drawApp->setDefaultFileDialogNameFilter(oldFilter);
    }

    QString oldPath;
    QString oldFilter;
    QTemporaryDir temporaryDirectory;
};

// =========================================================================
// TabBarWgt::onTabCountChanged
// =========================================================================

static TabBarWgt *createTabBarWgt()
{
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    return new TabBarWgt(board);
}

TEST(TabBarWgtOnTabCountChanged, SingleTab_OnCountZero_HidesBar)
{
    // Arrange
    auto w = createTabBarWgt();
    w->addTab("Tab1");

    // Act
    w->onTabCountChanged(0);

    // Assert
    EXPECT_FALSE(w->isVisibleTo(w->parentWidget()));
    EXPECT_EQ(w->count(), 1);
    delete w;
}

TEST(TabBarWgtOnTabCountChanged, MultipleTabs_OnCountThree_MarksVisible)
{
    // Arrange
    auto w = createTabBarWgt();
    w->addTab("Tab1");
    w->addTab("Tab2");
    w->addTab("Tab3");

    // Act
    w->onTabCountChanged(2);

    // Assert
    EXPECT_TRUE(w->isVisibleTo(w->parentWidget()));
    EXPECT_EQ(w->count(), 3);
    delete w;
}

TEST(TabBarWgtOnTabCountChanged, ZeroTabs_OnCountZero_HidesBar)
{
    // Arrange
    auto w = createTabBarWgt();

    // Act
    w->onTabCountChanged(0);

    // Assert
    EXPECT_FALSE(w->isVisibleTo(w->parentWidget()));
    EXPECT_EQ(w->count(), 0);
    delete w;
}

// =========================================================================
// FileSelectDialog::checkAndBuildPath
// =========================================================================

TEST(FileSelectDialogCheckAndBuildPath, ExistingSuffix_ReturnsOriginalPath_Unchanged)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QTemporaryDir temporaryDirectory;
    ASSERT_TRUE(temporaryDirectory.isValid());
    const QString path = temporaryDirectory.filePath("output.ddf");
    FileSelectDialog dlg(board);

    // Act
    const QString result = dlg.checkAndBuildPath(path);

    // Assert
    EXPECT_EQ(result, path);
}

TEST(FileSelectDialogCheckAndBuildPath, MissingSuffix_AppendsFilterSuffix_Expected)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QTemporaryDir temporaryDirectory;
    ASSERT_TRUE(temporaryDirectory.isValid());
    const QString path = temporaryDirectory.filePath("output");
    FileSelectDialog dlg(board);
    dlg.setNameFilter("Draw files (*.ddf)");

    // Act
    const QString result = dlg.checkAndBuildPath(path);

    // Assert
    EXPECT_EQ(result, path + ".ddf");
}

TEST(FileSelectDialogCheckAndBuildPath, MissingSuffix_NoFilterSuffix_ReturnsUnchanged)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QTemporaryDir temporaryDirectory;
    ASSERT_TRUE(temporaryDirectory.isValid());
    const QString path = temporaryDirectory.filePath("output");
    FileSelectDialog dlg(board);
    dlg.setNameFilter("Any file");

    // Act
    const QString result = dlg.checkAndBuildPath(path);

    // Assert
    EXPECT_EQ(result, path);
}

TEST_F(FileSelectDialogExecTest, RejectedDialog_ClearsStaleResult_Empty)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    FileSelectDialog dlg(board);
    dlg._resultFile = QStringLiteral("stale.ddf");
    QTimer::singleShot(0, &dlg, &QDialog::reject);

    // Act
    int result = dlg.exec();

    // Assert
    EXPECT_EQ(result, QDialog::Rejected);
    EXPECT_TRUE(dlg.resultFile().isEmpty());
}

TEST_F(FileSelectDialogExecTest, AcceptedLegalFile_PersistsSelection_Successfully)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    ASSERT_TRUE(temporaryDirectory.isValid());

    const QString fileName = QStringLiteral("ut-file-dialog-selection.png");
    const QString filePath = temporaryDirectory.filePath(fileName);
    FileSelectDialog dlg(board);
    dlg.setDirectory(temporaryDirectory.path());
    dlg.setNameFilter(QStringLiteral("PNG images (*.png)"));
    dlg.selectFile(fileName);

    QTimer::singleShot(0, &dlg, &QDialog::accept);

    // Act
    int result = dlg.exec();

    // Assert
    EXPECT_EQ(result, QDialog::Accepted);
    EXPECT_EQ(dlg.resultFile(), filePath);
    EXPECT_EQ(drawApp->defaultFileDialogPath(), temporaryDirectory.path());
    EXPECT_EQ(drawApp->defaultFileDialogNameFilter(), QStringLiteral("PNG images (*.png)"));
}

TEST_F(FileSelectDialogExecTest, AcceptedOpenedFile_RejectsSelection_ClearsResult)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    ASSERT_TRUE(temporaryDirectory.isValid());

    const QString fileName = QStringLiteral("ut-open-file-selection.ddf");
    const QString filePath = temporaryDirectory.filePath(fileName);
    Page *openedPage = board->addPage(filePath);
    ASSERT_NE(openedPage, nullptr);
    EXPECT_EQ(board->getPageByFile(filePath), openedPage);

    FileSelectDialog dlg(board);
    dlg.setDirectory(temporaryDirectory.path());
    dlg.setNameFilter(QStringLiteral("Draw files (*.ddf)"));
    dlg.selectFile(fileName);

    QTimer::singleShot(0, &dlg, &QDialog::accept);
    QTimer::singleShot(50, &dlg, [&dlg]() {
        QWidget *modal = QApplication::activeModalWidget();
        if (modal != nullptr && modal != &dlg) {
            modal->close();
        }
    });

    // Act
    const int result = dlg.exec();

    // Assert
    EXPECT_EQ(result, QDialog::Rejected);
    EXPECT_TRUE(dlg.resultFile().isEmpty());

    ASSERT_TRUE(openedPage->close(true));
}
