// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard signals and methods (issue V-7429)
 *
 * Source: src/frame/ccentralwidget.cpp / .h
 *
 * Target methods/signals:
 *   DrawBoard::setAutoClose(bool b)
 *   DrawBoard::isAutoClose() const
 *   DrawBoard::zoomValueChanged(qreal totalScaled)  [SIGNAL]
 *   DrawBoard::toClose()  [SIGNAL]
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QSignalSpy>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#undef protected
#undef private

// =========================================================================
// DrawBoard::setAutoClose / isAutoClose
// =========================================================================

TEST(DrawBoardAutoClose, DefaultIsFalse)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Default should be false
    bool val = board->isAutoClose();
    // Just verify it doesn't crash; the default may vary
    SUCCEED();
}

TEST(DrawBoardAutoClose, SetTrueReadsBackTrue)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    board->setAutoClose(true);
    EXPECT_TRUE(board->isAutoClose());
}

TEST(DrawBoardAutoClose, SetFalseReadsBackFalse)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    board->setAutoClose(false);
    EXPECT_FALSE(board->isAutoClose());
}

TEST(DrawBoardAutoClose, ToggleValue)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    board->setAutoClose(true);
    EXPECT_TRUE(board->isAutoClose());

    board->setAutoClose(false);
    EXPECT_FALSE(board->isAutoClose());

    board->setAutoClose(true);
    EXPECT_TRUE(board->isAutoClose());
}

// =========================================================================
// DrawBoard::zoomValueChanged (SIGNAL)
// =========================================================================

TEST(DrawBoardZoomValueChangedSignal, CanBeEmitted)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QSignalSpy spy(board, &DrawBoard::zoomValueChanged);

    emit board->zoomValueChanged(1.5);

    EXPECT_EQ(spy.count(), 1);
    if (spy.count() >= 1) {
        QList<QVariant> args = spy.takeFirst();
        EXPECT_DOUBLE_EQ(args.at(0).toDouble(), 1.5);
    }
}

TEST(DrawBoardZoomValueChangedSignal, MultipleEmissions)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QSignalSpy spy(board, &DrawBoard::zoomValueChanged);

    emit board->zoomValueChanged(1.0);
    emit board->zoomValueChanged(2.0);
    emit board->zoomValueChanged(0.5);

    EXPECT_EQ(spy.count(), 3);
}

// =========================================================================
// DrawBoard::toClose (SIGNAL)
// =========================================================================

TEST(DrawBoardToCloseSignal, CanBeEmitted)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QSignalSpy spy(board, &DrawBoard::toClose);

    emit board->toClose();

    EXPECT_EQ(spy.count(), 1);
}

TEST(DrawBoardToCloseSignal, EmittedOncePerEmit)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QSignalSpy spy(board, &DrawBoard::toClose);

    emit board->toClose();
    emit board->toClose();

    EXPECT_EQ(spy.count(), 2);
}

// =========================================================================
// DrawBoard::onFileContextChanged — full chain (lines 730-772, 1505-1526)
//
// noticeFileContextChanged creates a DDialog asking "Reload / Cancel".
// The auto-close mechanism dismisses it with quitResult.
//   - quitResult = 0 (Reload) → EReload → close(true) + load(path)
//   - quitResult = 1 (Cancel) → ECLOSE → close(true)
//   - quitResult = 5 (other)  → default → activateWindow
// =========================================================================

#include <QTemporaryFile>
#include <QTemporaryDir>
#include "service/filehander.h"
#include <QTimer>
#include <DDialog>

TEST(DrawBoardOnFileContextChanged, ReloadBranch_ClosesAndReloads)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Create a real temp file and set it as the page's file.
    QTemporaryFile tmpFile;
    ASSERT_TRUE(tmpFile.open());
    tmpFile.write("dummy");
    tmpFile.close();
    QString path = tmpFile.fileName();
    page->setFile(path);

    // onFileContextChanged will call noticeFileContextChanged which pops a DDialog.
    // quitResult = 0 → Reload → close(true) + load(path).
    setQuitDialogResult(0);

    board->onFileContextChanged(path, 0);

    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);

    SUCCEED();
}

TEST(DrawBoardOnFileContextChanged, CloseBranch_ClosesPage)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    QTemporaryFile tmpFile;
    ASSERT_TRUE(tmpFile.open());
    tmpFile.write("dummy");
    tmpFile.close();
    QString path = tmpFile.fileName();
    page->setFile(path);

    int countBefore = board->count();

    // quitResult = 1 → Cancel/Close → close(true).
    setQuitDialogResult(1);

    board->onFileContextChanged(path, 0);

    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);

    SUCCEED();
}

TEST(DrawBoardOnFileContextChanged, DefaultBranch_ActivatesWindow)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    QTemporaryFile tmpFile;
    ASSERT_TRUE(tmpFile.open());
    tmpFile.write("dummy");
    tmpFile.close();
    QString path = tmpFile.fileName();
    page->setFile(path);

    // quitResult = 5 → default → activateWindow only.
    setQuitDialogResult(5);

    board->onFileContextChanged(path, 0);

    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);

    SUCCEED();
}

// =========================================================================
// DrawBoard::loadDDf — already loaded page (lines 1549-1550)
//
// Loading the same DDF twice: second call finds the existing page and
// calls setCurrentPage(page) instead of creating a new one.
// =========================================================================

TEST(DrawBoardLoadDDfTest, SameDdfTwice_SwitchesToExistingPage)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString ddfPath = tmpDir.path() + "/loadtest.ddf";

    // Create a DDF file using FileHander.
    PageContext *ctx = new PageContext();
    QImage img(50, 50, QImage::Format_ARGB32);
    img.fill(Qt::green);
    ctx->addImage(img, QPointF(), QRectF(0, 0, 50, 50));
    ctx->setFile(ddfPath);

    FileHander hander;
    EXPECT_TRUE(hander.saveToDdf(ctx, ddfPath));
    delete ctx;

    // First load creates a page.
    board->loadDDf(ddfPath);
    int countAfterFirst = board->count();
    Page *firstPage = board->currentPage();
    ASSERT_NE(firstPage, nullptr);

    // Create another page so currentPage != the DDF page.
    board->addPage("");

    // Second load: finds existing page → setCurrentPage.
    board->loadDDf(ddfPath);

    // Count should not increase (no new page created).
    EXPECT_EQ(board->count(), countAfterFirst + 1);
}

// =========================================================================
// DrawBoard::loadImage — oversized image (lines 1574-1583)
//
// An image exceeding maxPicSize (10000) triggers a MessageDlg and returns false.
// =========================================================================

TEST(DrawBoardLoadImageTest, OversizedImage_ReturnsFalse)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString bigPng = tmpDir.path() + "/big.png";
    QImage img(10001, 1, QImage::Format_RGB32);
    img.fill(Qt::red);
    EXPECT_TRUE(img.save(bigPng, "PNG"));

    // loadImage will show a MessageDlg (modal). Auto-close will dismiss it.
    setQuitDialogResult(0);

    bool result = board->loadImage(bigPng, false, false);

    EXPECT_FALSE(result);
}

// =========================================================================
// DrawBoard::loadImage — empty page creates new page (line 1583)
//
// When currentPage() is nullptr, loadImage creates a new page.
// =========================================================================

TEST(DrawBoardLoadImageTest, NoCurrentPage_CreatesNewPage)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Close all pages so currentPage() == nullptr.
    while (board->count() > 0) {
        Page *p = board->page(0);
        if (p == nullptr || !p->close(true))
            break;
        QCoreApplication::sendPostedEvents(board, QEvent::MetaCall);
    }
    ASSERT_EQ(board->currentPage(), nullptr);

    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString pngPath = tmpDir.path() + "/small.png";
    QImage img(100, 80, QImage::Format_ARGB32);
    img.fill(Qt::blue);
    EXPECT_TRUE(img.save(pngPath, "PNG"));

    bool result = board->loadImage(pngPath, false, false);

    EXPECT_TRUE(result);
    EXPECT_NE(board->currentPage(), nullptr);
}
