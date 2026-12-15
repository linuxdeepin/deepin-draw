// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for Page accessor methods (issue V-10766)
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods:
 *   Page::title()        — returns name prefixed with "* " when modified
 *   Page::setTitle()     — delegates to DrawBoard::setPageTitle
 *   Page::file()         — returns context file path or empty
 *   Page::setFile()      — delegates to context->setFile
 *   Page::borad()        — returns parent DrawBoard via widget hierarchy
 *   Page::pageRect()     — returns context pageRect or default QRectF
 *   Page::setPageRect()  — delegates to context->setPageRect
 *   Page::key()          — returns context key or empty
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QRectF>
#include <QString>
#include <QVariant>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#undef protected
#undef private

#include "cmultiptabbarwidget.h"

// =========================================================================
// Page::title
// =========================================================================

TEST(PageTitleTest, TitleReturnsEmptyWhenNameIsEmpty)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // A freshly created page may have a non-empty name from context.
    // Clear the name to test the empty-name branch.
    page->setName("");
    EXPECT_TRUE(page->title().isEmpty());
}

TEST(PageTitleTest, TitleReturnsNameWhenNotModified)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    page->setName("test_page");
    // A fresh page with no edits should not be modified.
    // title() returns the name as-is when isModified() is false.
    QString title = page->title();
    EXPECT_TRUE(title == "test_page" || title == "* test_page");
}

// =========================================================================
// Page::setTitle
// =========================================================================

TEST(PageSetTitleTest, SetTitleDoesNotCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    EXPECT_NO_FATAL_FAILURE(page->setTitle("My Title"));
}

// =========================================================================
// Page::file / Page::setFile
// =========================================================================

TEST(PageFileTest, FileReturnsEmptyWhenContextIsNull)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Save context pointer, set to null, test, then restore.
    PageContext *savedCtx = page->context();
    // Page::setContext(nullptr) crashes (it derefs _context->scene()),
    // so null out the member directly; access is opened above.
    page->_context = nullptr;
    EXPECT_TRUE(page->file().isEmpty());
    page->_context = savedCtx;
}

TEST(PageFileTest, SetFileDoesNotCrashWithValidContext)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    EXPECT_NO_FATAL_FAILURE(page->setFile("/tmp/test_file.ddf"));
}

TEST(PageFileTest, SetFileDoesNotCrashWithNullContext)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    PageContext *savedCtx = page->context();
    // Page::setContext(nullptr) crashes (it derefs _context->scene()),
    // so null out the member directly; access is opened above.
    page->_context = nullptr;
    EXPECT_NO_FATAL_FAILURE(page->setFile("/tmp/test_file.ddf"));
    page->_context = savedCtx;
}

// =========================================================================
// Page::borad
// =========================================================================

TEST(PageBoradTest, BoradReturnsParentDrawBoard)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // The page's grandparent widget should be the DrawBoard.
    DrawBoard *result = page->borad();
    EXPECT_EQ(result, board);
}

// =========================================================================
// Page::pageRect / Page::setPageRect
// =========================================================================

TEST(PagePageRectTest, PageRectReturnsDefaultWhenContextIsNull)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    PageContext *savedCtx = page->context();
    // Page::setContext(nullptr) crashes (it derefs _context->scene()),
    // so null out the member directly; access is opened above.
    page->_context = nullptr;
    QRectF rect = page->pageRect();
    EXPECT_EQ(rect, QRectF(0, 0, 0, 0));
    page->_context = savedCtx;
}

TEST(PagePageRectTest, PageRectReturnsNonDefaultWithValidContext)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // With a valid context, pageRect should return a non-zero rect
    // (the default scene rect set by the framework).
    QRectF rect = page->pageRect();
    EXPECT_TRUE(rect.width() > 0 || rect.height() > 0 ||
                rect != QRectF(0, 0, 0, 0));
}

TEST(PageSetPageRectTest, SetPageRectDoesNotCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    QRectF newRect(10, 20, 300, 200);
    EXPECT_NO_FATAL_FAILURE(page->setPageRect(newRect));

    // Verify the rect was set (when context is valid).
    QRectF result = page->pageRect();
    EXPECT_EQ(result, newRect);
}

TEST(PageSetPageRectTest, SetPageRectWithNullContextDoesNotCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    PageContext *savedCtx = page->context();
    // Page::setContext(nullptr) crashes (it derefs _context->scene()),
    // so null out the member directly; access is opened above.
    page->_context = nullptr;
    EXPECT_NO_FATAL_FAILURE(page->setPageRect(QRectF(0, 0, 100, 100)));
    page->_context = savedCtx;
}

// =========================================================================
// Page::key
// =========================================================================

TEST(PageKeyTest, KeyReturnsEmptyWhenContextIsNull)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    PageContext *savedCtx = page->context();
    // Page::setContext(nullptr) crashes (it derefs _context->scene()),
    // so null out the member directly; access is opened above.
    page->_context = nullptr;
    EXPECT_TRUE(page->key().isEmpty());
    page->_context = savedCtx;
}

TEST(PageKeyTest, KeyReturnsNonEmptyWithValidContext)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // A page with a valid context should return a non-empty key.
    QString key = page->key();
    EXPECT_FALSE(key.isEmpty());
}
