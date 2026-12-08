// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include "publicApi.h"  // drawApp, MainWindow, DrawBoard (internally define/undef private)

// TabBarWgt's constructor and destructor are private by design (factory-managed);
// expose them so the ctor can be exercised directly. private/protected are kept
// public for the test bodies below so the stack object's dtor is accessible.
#define protected public
#define private public
#include "cmultiptabbarwidget.h"

/*
 * TabBarWgt extends DTK's DTabBar. Its constructor (TabBarWgt(DrawBoard*))
 * configures a set of standard tab-bar properties, wires up the add/close/
 * switch signals to the parent DrawBoard's page manager, and finally hides
 * itself. These tests construct one against the running application's
 * DrawBoard and assert the stable, observable properties set in the ctor.
 */
TEST(TabBarWgtCtorTest, SetsStandardPropertiesAndHidesItself)
{
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    TabBarWgt bar(board);

    // Properties set unconditionally in the ctor.
    EXPECT_TRUE(bar.isMovable());
    EXPECT_TRUE(bar.tabsClosable());
    EXPECT_EQ(bar.focusPolicy(), Qt::NoFocus);

    // The ctor ends with hide(); an un-shown, hidden widget is not visible.
    EXPECT_FALSE(bar.isVisible());

    // pageManager() delegates to the parent DrawBoard and must resolve to it.
    EXPECT_NE(bar.pageManager(), nullptr);
    EXPECT_EQ(bar.pageManager(), board);
}

// =========================================================================
// addItem – CompactMode setTabMinimumSize branch (line 107)
// =========================================================================
#include <DGuiApplicationHelper>

TEST(TabBarWgtTest, AddItem_CompactMode_HitsSetTabMinimumSize)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);
    DrawBoard *board = mw->drawBoard();
    ASSERT_NE(board, nullptr);

    TabBarWgt bar(board);

    // Set CompactMode → addItem hits the CompactMode branch (line 107).
    DGuiApplicationHelper::instance()->setSizeMode(DGuiApplicationHelper::CompactMode);
    bar.addItem("ut", "ut-key");

    EXPECT_GT(bar.count(), 0);

    // Cleanup.
    bar.removeItem("ut-key");
    DGuiApplicationHelper::instance()->setSizeMode(DGuiApplicationHelper::NormalMode);
}

// =========================================================================
// Constructor – CompactMode AddButton branch (lines 42-43)
// =========================================================================
#include <DGuiApplicationHelper>

TEST(TabBarWgtCtorTest, Constructor_CompactMode_HitsAddButtonCompactBranch)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);
    DrawBoard *board = mw->drawBoard();
    ASSERT_NE(board, nullptr);

    // Must set CompactMode BEFORE construction to hit line 43.
    DGuiApplicationHelper::instance()->setSizeMode(DGuiApplicationHelper::CompactMode);
    {
        TabBarWgt bar(board);   // 42 findChild("AddButton") non-null → 43 CompactMode
    }
    DGuiApplicationHelper::instance()->setSizeMode(DGuiApplicationHelper::NormalMode);  // 必须恢复
}
