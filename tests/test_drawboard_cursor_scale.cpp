// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for Page cursor/scale methods.
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods:
 *   Page::blockSettingDrawCursor(bool)   — sets internal block flag
 *   Page::setDrawCursor(const QCursor&)  — respects block flag
 *   Page::adjustViewScaleRatio()         — adjusts view scale to fit scene
 *   Page::currentTool_p()                — returns IDrawTool for current tool
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QCursor>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#undef protected
#undef private

// =========================================================================
// Page::blockSettingDrawCursor / Page::setDrawCursor
// =========================================================================

TEST(PageCursorScale, BlockSettingDrawCursor_True_NoCrash)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act
    page->blockSettingDrawCursor(true);

    // Assert — calling setDrawCursor while blocked should not crash
    QCursor waitCursor(Qt::WaitCursor);
    EXPECT_NO_FATAL_FAILURE(page->setDrawCursor(waitCursor));
}

TEST(PageCursorScale, BlockSettingDrawCursor_False_NoCrash)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act
    page->blockSettingDrawCursor(false);

    // Assert — calling setDrawCursor when not blocked should not crash
    QCursor crossCursor(Qt::CrossCursor);
    EXPECT_NO_FATAL_FAILURE(page->setDrawCursor(crossCursor));
}

TEST(PageCursorScale, SetDrawCursor_WhenBlocked_DoesNotChangeViewportCursor)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);
    page->blockSettingDrawCursor(true);
    QCursor originalCursor = page->view()->viewport()->cursor();

    // Act
    page->setDrawCursor(QCursor(Qt::WaitCursor));

    // Assert — cursor should remain unchanged because block is active
    EXPECT_EQ(page->view()->viewport()->cursor().shape(), originalCursor.shape());
}

TEST(PageCursorScale, SetDrawCursor_WhenNotBlocked_ChangesViewportCursor)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);
    page->blockSettingDrawCursor(false);

    // Act
    page->setDrawCursor(QCursor(Qt::CrossCursor));

    // Assert — cursor should be changed to CrossCursor
    EXPECT_EQ(page->view()->viewport()->cursor().shape(), Qt::CrossCursor);
}

// =========================================================================
// Page::adjustViewScaleRatio
// =========================================================================

TEST(PageCursorScale, AdjustViewScaleRatio_NoCrash)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act & Assert
    EXPECT_NO_FATAL_FAILURE(page->adjustViewScaleRatio());
    EXPECT_NE(page->view(), nullptr);
}

TEST(PageCursorScale, AdjustViewScaleRatio_PreservesViewPointer)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);
    PageView *viewBefore = page->view();

    // Act
    page->adjustViewScaleRatio();

    // Assert
    EXPECT_EQ(page->view(), viewBefore);
}

// =========================================================================
// Page::currentTool_p (additional coverage)
// =========================================================================

TEST(PageCursorScale, CurrentToolP_ReturnsNonNullAfterInit)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act
    IDrawTool *tool = page->currentTool_p();

    // Assert
    EXPECT_NE(tool, nullptr);
}

TEST(PageCursorScale, CurrentToolP_ReturnsCorrectToolAfterSet)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);
    page->setCurrentTool(selection);

    // Act
    IDrawTool *tool = page->currentTool_p();
    int toolId = page->currentTool();

    // Assert
    EXPECT_NE(tool, nullptr);
    EXPECT_EQ(toolId, selection);
}
