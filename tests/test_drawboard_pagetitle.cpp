// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard::setPageName / setPageTitle (issue V-10766)
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods:
 *   DrawBoard::setPageName(Page *page, const QString &name)
 *     — sets the page context name then updates the tab title.
 *   DrawBoard::setPageTitle(Page *page, const QString &title)
 *     — updates tab text/tooltip and emits currentTitleNameChange.
 *
 * These methods are referenced in comments of existing tests but not
 * directly exercised.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QSignalSpy>
#include <QString>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#undef protected
#undef private

#include "cmultiptabbarwidget.h"

// =========================================================================
// DrawBoard::setPageName
// =========================================================================

TEST(DrawBoardSetPageNameTest, SetPageNameUpdatesContextName)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    board->setPageName(page, "my_page_name");

    // The page's name should reflect the new value (via context).
    EXPECT_EQ(page->name(), "my_page_name");
}

TEST(DrawBoardSetPageNameTest, SetPageNameDoesNotCrashWithNullContext)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    PageContext *savedCtx = page->context();
    // Page::setContext(nullptr) crashes (it derefs _context->scene()),
    // so null out the member directly; access is opened above.
    page->_context = nullptr;

    // setPageTitle emits currentTitleNameChange, which MainWindow slots to
    // setWindowTitleInfo() — that reads currentPage()->context()->file()
    // without a null guard. Detach it while the context is null.
    QObject::disconnect(board, &DrawBoard::currentTitleNameChange, mw, nullptr);

    // With null context, setPageName early-returns from the context->setName
    // call but still calls setPageTitle which accesses the tab bar.
    EXPECT_NO_FATAL_FAILURE(board->setPageName(page, "null_ctx_name"));

    page->_context = savedCtx;
    QObject::connect(board, &DrawBoard::currentTitleNameChange,
                     mw, &MainWindow::setWindowTitleInfo);
}

TEST(DrawBoardSetPageNameTest, SetPageNameMultipleTimes)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    board->setPageName(page, "name1");
    EXPECT_EQ(page->name(), "name1");

    board->setPageName(page, "name2");
    EXPECT_EQ(page->name(), "name2");

    board->setPageName(page, "");
    EXPECT_TRUE(page->name().isEmpty());
}

// =========================================================================
// DrawBoard::setPageTitle
// =========================================================================

TEST(DrawBoardSetPageTitleTest, SetPageTitleEmitsCurrentTitleNameChange)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    QSignalSpy spy(board, &DrawBoard::currentTitleNameChange);
    ASSERT_TRUE(spy.isValid());

    board->setPageTitle(page, "New Title");
    EXPECT_EQ(spy.count(), 1);
}

TEST(DrawBoardSetPageTitleTest, SetPageTitleUpdatesTabText)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    board->setPageTitle(page, "Tab Title Text");

    // The tab bar's tab text for this page should be updated.
    // DrawBoard_private is defined only in cceneralwidget.cpp (incomplete in
    // any header), so reach the tab bar as a child widget instead.
    auto *tabBar = board->findChild<TabBarWgt *>();
    ASSERT_NE(tabBar, nullptr);
    int idx = tabBar->index(page->key());
    ASSERT_GE(idx, 0);
    EXPECT_EQ(tabBar->tabText(idx), "Tab Title Text");
    EXPECT_EQ(tabBar->tabToolTip(idx), "Tab Title Text");
}

TEST(DrawBoardSetPageTitleTest, SetPageTitleMultipleTimes)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    QSignalSpy spy(board, &DrawBoard::currentTitleNameChange);

    board->setPageTitle(page, "Title A");
    board->setPageTitle(page, "Title B");
    board->setPageTitle(page, "Title C");

    EXPECT_EQ(spy.count(), 3);
}

TEST(DrawBoardSetPageTitleTest, SetPageTitleEmptyString)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    EXPECT_NO_FATAL_FAILURE(board->setPageTitle(page, ""));

    auto *tabBar = board->findChild<TabBarWgt *>();
    ASSERT_NE(tabBar, nullptr);
    int idx = tabBar->index(page->key());
    ASSERT_GE(idx, 0);
    EXPECT_TRUE(tabBar->tabText(idx).isEmpty());
}
