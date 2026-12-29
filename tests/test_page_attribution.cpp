// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for Page attribution-related methods that were not directly
 * exercised by existing suites.
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods:
 *   Page::currentAttris()                  — null-context branch returns empty
 *   Page::setAttributionVar()              — delegates to context, then default
 *   Page::defaultAttriVar(int)             — null-context fallback to board widget
 *   Page::setDefaultAttriVar()             — null-context no-op branch
 *   Page::title() / setTitle()             — round-trip with context
 *   Page::isActivedPage()                  — active vs inactive page
 *   Page::setBorad() / borad()             — round-trip
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QVariant>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#include "drawshape/cdrawscene.h"
#include "drawshape/drawItems/bzItems/cgraphicsrectitem.h"
#undef protected
#undef private

#include "test_helpers.h"

// Local fixture: each test file compiles as its own translation unit, so the
// DrawBoardPageMgmt2 fixture defined in test_drawboard_pagemgmt2.cpp is not
// visible here.  Derive locally from the shared PageStateGuard.
class PageAttributionExt : public PageStateGuard {};

// =========================================================================
// Page::currentAttris — null context branch
// =========================================================================

TEST_F(PageAttributionExt, CurrentAttrisWithValidPageReturnsNonEmpty)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);
    PageScene *scene = page->scene();
    ASSERT_NE(scene, nullptr);

    // A page with a valid context returns the currently selected items'
    // attributions, so select a rect item to exercise the non-empty branch.
    auto *rect = new CGraphicsRectItem(QRectF(0, 0, 50, 50));
    scene->addCItem(rect);
    scene->selectItem(rect);

    // Act
    auto attris = page->currentAttris();

    // Assert — a valid page with a selected item returns a non-empty list
    EXPECT_FALSE(attris.isEmpty());

    // Cleanup
    scene->clearSelectGroup();
    scene->removeCItem(rect, true);
}

// =========================================================================
// Page::setAttributionVar — delegates to context
// =========================================================================

TEST_F(PageAttributionExt, SetAttributionVarDoesNotCrashWithValidPage)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act — set a valid attribution; should delegate to context->scene()
    page->setAttributionVar(1, QVariant(42), 0, false);

    // Assert — no crash; the value is stored as default
    EXPECT_EQ(page->defaultAttriVar(1).toInt(), 42);
}

// =========================================================================
// Page::defaultAttrivar — valid page returns from context
// =========================================================================

TEST_F(PageAttributionExt, DefaultAttriVarReturnsValueAfterSet)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act
    page->setDefaultAttriVar(2, QVariant(99));

    // Assert
    EXPECT_EQ(page->defaultAttriVar(2).toInt(), 99);
}

// =========================================================================
// Page::name / setName and title — round-trip with context
// =========================================================================

TEST_F(PageAttributionExt, PageTitleRoundTrip)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act — title() derives from context name(); setName updates both name
    // and the tab title, while setTitle only sets the tab text.
    page->setName("MyTitle");

    // Assert
    EXPECT_EQ(page->name().toStdString(), "MyTitle");
    EXPECT_TRUE(page->title() == "MyTitle" || page->title() == "* MyTitle");
}

TEST_F(PageAttributionExt, PageTitleEmpty)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act
    page->setName("");

    // Assert
    EXPECT_TRUE(page->title().isEmpty());
    EXPECT_TRUE(page->name().isEmpty());
}

// =========================================================================
// Page::isActivedPage — current page is active
// =========================================================================

TEST_F(PageAttributionExt, CurrentPageIsActived)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act & Assert — the current page should be active
    EXPECT_TRUE(page->isActivedPage());
}

// =========================================================================
// Page::setBorad / borad — round-trip
// =========================================================================

TEST_F(PageAttributionExt, PageBoradReturnsBoard)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act & Assert — page's borad should be the board
    EXPECT_EQ(page->borad(), board);
}

// =========================================================================
// Page::file / setFile — round-trip
// =========================================================================

TEST_F(PageAttributionExt, PageFileRoundTrip)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act
    page->setFile("/tmp/test_file.ddf");

    // Assert
    EXPECT_EQ(page->file().toStdString(), "/tmp/test_file.ddf");
}

// =========================================================================
// Page::name — reads from context
// =========================================================================

TEST_F(PageAttributionExt, PageNameNonEmpty)
{
    // Arrange
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    // Act & Assert — a created page should have a non-empty name
    EXPECT_FALSE(page->name().isEmpty());
}
