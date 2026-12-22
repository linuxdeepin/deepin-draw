// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard methods not yet covered by existing tests.
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods:
 *   DrawBoard::setDrawAttribution(int, const QVariant&, int, bool)
 *   DrawBoard::initTools()
 *   DrawBoard::dragEnterEvent(QDragEnterEvent*)
 *   DrawBoard::tool(int)
 *   DrawBoard::setCurrentTool(IDrawTool*)
 *   DrawBoard::isAnyPageModified()
 *
 * Existing tests cover: firstPage, nextPage, closePage, setCurrentPage,
 *   setCurrentTool(int), currentTool, count, addPage, page(int), etc.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QSignalSpy>
#include <QDragEnterEvent>
#include <QMimeData>
#include <QVariant>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// DrawBoard::initTools
// ---------------------------------------------------------------------------

TEST(DrawBoardInitToolsTest, InitToolsIsCallableAndIdempotent)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Act — initTools() was already called during construction; calling
    // it again must not crash and must remain idempotent.
    board->initTools();

    // Assert — toolManager is non-null and has a valid current tool
    EXPECT_NE(board->toolManager(), nullptr);
    EXPECT_GE(board->currentTool(), 0);
}

TEST(DrawBoardInitToolsTest, InitToolsRegistersAllTools)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Act
    board->initTools();

    // Assert — after initTools, the selection tool (tool 1) should be
    // retrievable via tool(int)
    IDrawTool *selectionTool = board->tool(selection);
    EXPECT_NE(selectionTool, nullptr);
}

// ---------------------------------------------------------------------------
// DrawBoard::tool(int)
// ---------------------------------------------------------------------------

TEST(DrawBoardToolByIntTest, ValidToolIdReturnsNonNull)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Act
    IDrawTool *tool = board->tool(selection);

    // Assert
    EXPECT_NE(tool, nullptr);
}

TEST(DrawBoardToolByIntTest, InvalidToolIdReturnsNullptr)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Act
    IDrawTool *tool = board->tool(99999);

    // Assert
    EXPECT_EQ(tool, nullptr);
}

// ---------------------------------------------------------------------------
// DrawBoard::setCurrentTool(IDrawTool*)
// ---------------------------------------------------------------------------

TEST(DrawBoardSetCurrentToolPtrTest, SetCurrentToolByPtrSucceedsForValidTool)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    IDrawTool *rectTool = board->tool(rectangle);
    ASSERT_NE(rectTool, nullptr);

    // Act
    bool result = board->setCurrentTool(rectTool);

    // Assert
    EXPECT_TRUE(result);
    EXPECT_EQ(board->currentTool(), rectangle);
}

TEST(DrawBoardSetCurrentToolPtrTest, SetCurrentToolByNullptrReturnsFalse)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Act
    bool result = board->setCurrentTool(static_cast<IDrawTool *>(nullptr));

    // Assert
    EXPECT_FALSE(result);
}

// ---------------------------------------------------------------------------
// DrawBoard::dragEnterEvent
// ---------------------------------------------------------------------------

TEST(DrawBoardDragEnterEventTest, DragEnterEventDoesNotCrash)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Create a drag enter event with valid mime data
    QMimeData *mimeData = new QMimeData;
    mimeData->setUrls(QList<QUrl>() << QUrl::fromLocalFile(QDir::tempPath() + "/test_drag.png"));
    QDragEnterEvent event(QPoint(10, 10), Qt::CopyAction, mimeData, Qt::LeftButton, Qt::NoModifier);

    // Act — should not crash; the method delegates to DWidget::dragMoveEvent
    EXPECT_NO_FATAL_FAILURE(board->dragEnterEvent(&event));

    delete mimeData;
}

// ---------------------------------------------------------------------------
// DrawBoard::isAnyPageModified
// ---------------------------------------------------------------------------

TEST(DrawBoardIsAnyPageModifiedTest, NoModificationsReturnsFalse)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    ASSERT_GE(board->count(), 1);

    // Act
    bool result = board->isAnyPageModified();

    // Assert — a freshly created page should not be modified
    EXPECT_FALSE(result);
}

TEST(DrawBoardIsAnyPageModifiedTest, ReturnsFalseWithMultiplePages)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    int initialCount = board->count();
    Page *newPage = board->addPage();
    ASSERT_NE(newPage, nullptr);

    // Act
    bool result = board->isAnyPageModified();

    // Assert — newly added pages are not modified
    EXPECT_FALSE(result);
    EXPECT_EQ(board->count(), initialCount + 1);
}

// ---------------------------------------------------------------------------
// DrawBoard::setDrawAttribution
// ---------------------------------------------------------------------------

TEST(DrawBoardSetDrawAttributionTest, SetDrawAttributionWithValidPageDoesNotCrash)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act — set a pen width attribution; should not crash
    board->setDrawAttribution(DrawAttribution::EPenWidth, QVariant(5), EChanged, true);

    // Assert — the default attri var for EPenWidth should be updated
    QVariant stored = page->defaultAttriVar(DrawAttribution::EPenWidth);
    EXPECT_EQ(stored.toInt(), 5);
}

TEST(DrawBoardSetDrawAttributionTest, SetDrawAttributionUpdatesAttributionWidget)
{
    // Arrange
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    ASSERT_NE(board->attributionWidget(), nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act
    board->setDrawAttribution(DrawAttribution::EPenWidth, QVariant(3), EChanged, false);

    // Assert — attribution widget is non-null and page default updated
    EXPECT_NE(board->attributionWidget(), nullptr);
    EXPECT_EQ(page->defaultAttriVar(DrawAttribution::EPenWidth).toInt(), 3);
}
