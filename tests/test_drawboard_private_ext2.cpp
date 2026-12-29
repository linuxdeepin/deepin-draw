// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard page-management overloads and progress/error
 * paths that were not directly exercised by existing suites.
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods (tested through public API; DrawBoard_private is defined
 * only inside ccentralwidget.cpp and can not be reached from test TUs):
 *   DrawBoard_private::processDialog()       — lazy singleton observed via
 *     board->findChild<ProgressLayout*>() after loadFiles
 *   DrawBoard_private::showErrorMsg()        — error modal triggered through
 *     loadFiles / loadDDf on corrupt/nonexistent DDF files
 *   DrawBoard_private::isFocusFriendWgt()    — exercised through
 *     DrawBoard::eventFilter focus events
 *   DrawBoard::addPage(Page *)               — raw Page* overload
 *   DrawBoard::closePage(Page *)             — raw Page* overload
 *   DrawBoard::setCurrentPage(const Page *)  — null guard branch
 *   DrawBoard::setCurrentPage(const QString &key) — invalid key no-op branch
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QWidget>
#include <QMenu>
#include <QFocusEvent>
#include <QImage>
#include <QFile>
#include <QStringList>
#include <QTemporaryDir>
#include <QtTest>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#include "filehander.h"
#include "cviewmanagement.h"
#include "widgets/progresslayout.h"
#undef protected
#undef private

#include "test_helpers.h"

// Local fixture: each test file compiles as its own translation unit, so the
// DrawBoardPageMgmt2 fixture defined in test_drawboard_pagemgmt2.cpp is not
// visible here.  Derive locally from the shared PageStateGuard.
class DrawBoardPrivateExt2 : public PageStateGuard {};

// Helper: create a real PNG file in a temporary directory.
static QString makeExt2Png(const QTemporaryDir &dir, const QString &name,
                           int width = 100, int height = 80)
{
    QString path = dir.path() + "/" + name;
    QImage img(width, height, QImage::Format_ARGB32);
    img.fill(Qt::red);
    EXPECT_TRUE(img.save(path, "PNG"));
    return path;
}

// =========================================================================
// DrawBoard_private::processDialog — lazy init via loadFiles
// =========================================================================

TEST_F(DrawBoardPrivateExt2, LoadFilesCreatesProgressDialog)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString pngPath = makeExt2Png(tmpDir, "progress.png");

    // Act — loadFiles(reset/showInCenter) lazily creates the ProgressLayout
    board->loadFiles(QStringList() << pngPath, false, 0, false);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);

    // Assert
    ProgressLayout *dlg = board->findChild<ProgressLayout *>();
    ASSERT_NE(dlg, nullptr);
}

TEST_F(DrawBoardPrivateExt2, SecondLoadReusesSameProgressDialog)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString png1 = makeExt2Png(tmpDir, "one.png");
    QString png2 = makeExt2Png(tmpDir, "two.png");

    // Act — first load creates the dialog
    board->loadFiles(QStringList() << png1, false, 0, false);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);
    ProgressLayout *first = board->findChild<ProgressLayout *>();
    ASSERT_NE(first, nullptr);

    // Act — second load must reuse the same instance (lazy init once)
    board->loadFiles(QStringList() << png2, false, 0, false);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);
    ProgressLayout *second = board->findChild<ProgressLayout *>();

    // Assert
    EXPECT_EQ(first, second);
}

// =========================================================================
// DrawBoard_private::showErrorMsg — error modal via public load paths
// =========================================================================

TEST_F(DrawBoardPrivateExt2, LoadFilesCorruptDdfShowsErrorAndContinues)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString corruptDdf = tmpDir.path() + "/corrupt.ddf";
    QFile f(corruptDdf);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("not a real ddf file");
    f.close();
    int countBefore = board->count();

    // Act — corrupt DDF triggers showErrorMsg (modal dialog auto-dismissed)
    setQuitDialogResult(0);
    board->loadFiles(QStringList() << corruptDdf, false, 0, false);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);

    // Assert — no page was added
    EXPECT_EQ(board->count(), countBefore);
}

TEST_F(DrawBoardPrivateExt2, LoadDDfCorruptFileReturnsFalse)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString corruptDdf = tmpDir.path() + "/bad.ddf";
    QFile f(corruptDdf);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("not a real ddf file");
    f.close();
    int countBefore = board->count();

    // Act — loadDDf is synchronous and shows the error dialog
    setQuitDialogResult(0);
    bool ret = board->loadDDf(corruptDdf);

    // Assert
    EXPECT_FALSE(ret);
    EXPECT_EQ(board->count(), countBefore);
}

// =========================================================================
// DrawBoard_private::isFocusFriendWgt — reachable via eventFilter
// =========================================================================

TEST_F(DrawBoardPrivateExt2, EventFilterFocusEventsNoCrash)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    QWidget w;

    // Act & Assert — focus events go through isFocusFriendWgt internally
    QFocusEvent focusIn(QEvent::FocusIn, Qt::MouseFocusReason);
    QFocusEvent focusOut(QEvent::FocusOut, Qt::MouseFocusReason);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&w, &focusIn));
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&w, &focusOut));
}

// =========================================================================
// DrawBoard::setCurrentPage(const Page *) — null guard
// =========================================================================

TEST_F(DrawBoardPrivateExt2, SetCurrentPageNullPtrIsNoOp)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *before = board->currentPage();
    ASSERT_NE(before, nullptr);

    // Act — null page must be silently ignored
    board->setCurrentPage(static_cast<Page *>(nullptr));

    // Assert — current page unchanged
    EXPECT_EQ(board->currentPage(), before);
}

// =========================================================================
// DrawBoard::setCurrentPage(const QString &key) — invalid key
// =========================================================================

TEST_F(DrawBoardPrivateExt2, SetCurrentPageInvalidKeyIsNoOp)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *before = board->currentPage();
    ASSERT_NE(before, nullptr);

    // Act — a key that doesn't match any page
    board->setCurrentPage(QString("___nonexistent_key___"));

    // Assert — current page unchanged
    EXPECT_EQ(board->currentPage(), before);
}

// =========================================================================
// DrawBoard::closePage(Page *) — direct Page* overload
// =========================================================================

TEST_F(DrawBoardPrivateExt2, ClosePageByPtrClosesPage)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    int baseline = board->count();
    Page *page = board->addPage();
    ASSERT_NE(page, nullptr);
    EXPECT_EQ(board->count(), baseline + 1);

    // Act — call the Page* overload directly (not the key overload)
    bool result = board->closePage(page);

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(board->count(), baseline);
}

// =========================================================================
// DrawBoard::addPage(Page *) — direct Page* overload
// =========================================================================

TEST_F(DrawBoardPrivateExt2, AddPageByPtrIncreasesCount)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *existingPage = board->currentPage();
    ASSERT_NE(existingPage, nullptr);
    int baseline = board->count();

    // Act — Page(DrawBoard*) registers itself via setBorad(parent) ->
    // board->addPage(this), so we must not call addPage() a second time.
    const bool wasBlocked = board->signalsBlocked();
    board->blockSignals(true);
    {
        Page page(board);
        EXPECT_EQ(page.borad(), board);
        EXPECT_EQ(board->count(), baseline + 1);
        QTest::qWait(1000);
        page.close(true);
        CManageViewSigleton::GetInstance()->removeView(page.view());
    }
    board->blockSignals(wasBlocked);

    // Restore a valid current page after closing the temporary one.
    board->setCurrentPage(existingPage);
    EXPECT_EQ(board->currentPage(), existingPage);
}

// =========================================================================
// DrawBoard::page(int index) — boundary
// =========================================================================

TEST_F(DrawBoardPrivateExt2, PageByInvalidIndexReturnsNullptr)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Act
    Page *result = board->page(-1);

    // Assert
    EXPECT_EQ(result, nullptr);
}

TEST_F(DrawBoardPrivateExt2, PageByLargeIndexReturnsNullptr)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Act
    Page *result = board->page(9999);

    // Assert
    EXPECT_EQ(result, nullptr);
}
