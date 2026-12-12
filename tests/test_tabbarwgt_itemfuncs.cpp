// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for TabBarWgt item-management methods.
 * Source: src/frame/cmultiptabbarwidget.cpp
 *
 * Target methods (not already covered):
 *   TabBarWgt::addItem, removeItem, index, key, pageManager
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#define protected public
#define private public
#include "cmultiptabbarwidget.h"
#include "publicApi.h"
#undef protected
#undef private

// Helper: create a TabBarWgt attached to the running DrawBoard.
static TabBarWgt *createTabBarWgt()
{
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    return new TabBarWgt(board);
}

// ===========================================================================
// TabBarWgt::pageManager
// ===========================================================================

TEST(TabBarWgtPageManagerTest, ReturnsParentDrawBoard)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    DrawBoard *board = w->pageManager();
    EXPECT_NE(board, nullptr);
    EXPECT_EQ(board, drawApp->topMainWindow()->drawBoard());
}

// ===========================================================================
// TabBarWgt::addItem / index / key
// ===========================================================================

TEST(TabBarWgtAddItemTest, AddItemIncreasesCount)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    int initialCount = w->count();
    w->addItem("testPage", "key1");
    EXPECT_EQ(w->count(), initialCount + 1);
}

TEST(TabBarWgtAddItemTest, AddMultipleItems)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    int initialCount = w->count();
    w->addItem("pageA", "keyA");
    w->addItem("pageB", "keyB");
    w->addItem("pageC", "keyC");
    EXPECT_EQ(w->count(), initialCount + 3);
}

TEST(TabBarWgtIndexTest, IndexOfExistingKey)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    w->addItem("findMe", "findKey");
    int idx = w->index("findKey");
    EXPECT_GE(idx, 0);
}

TEST(TabBarWgtIndexTest, IndexOfNonExistentKeyReturnsMinusOne)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    int idx = w->index("nonExistentKey_12345");
    EXPECT_EQ(idx, -1);
}

TEST(TabBarWgtKeyTest, KeyReturnsCorrectValue)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    w->addItem("myPage", "myKey123");
    int idx = w->index("myKey123");
    ASSERT_GE(idx, 0);
    EXPECT_EQ(w->key(idx).toStdString(), "myKey123");
}

TEST(TabBarWgtKeyTest, KeyRoundTripMultipleItems)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    w->addItem("alpha", "alphaKey");
    w->addItem("beta", "betaKey");

    int idxAlpha = w->index("alphaKey");
    int idxBeta = w->index("betaKey");
    ASSERT_GE(idxAlpha, 0);
    ASSERT_GE(idxBeta, 0);
    EXPECT_EQ(w->key(idxAlpha).toStdString(), "alphaKey");
    EXPECT_EQ(w->key(idxBeta).toStdString(), "betaKey");
}

// ===========================================================================
// TabBarWgt::removeItem
// ===========================================================================

TEST(TabBarWgtRemoveItemTest, RemoveItemDecreasesCount)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    w->addItem("toRemove", "removeKey");
    int countAfterAdd = w->count();
    w->removeItem("removeKey");
    EXPECT_EQ(w->count(), countAfterAdd - 1);
}

TEST(TabBarWgtRemoveItemTest, RemoveNonExistentKeyNoCrash)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    int countBefore = w->count();
    // removeItem calls index(key) which returns -1, then removeTab(-1).
    // DTabBar should handle invalid index gracefully.
    w->removeItem("nonExistentKey_999");
    // Count should not change (removeTab(-1) is a no-op).
    EXPECT_EQ(w->count(), countBefore);
}

TEST(TabBarWgtRemoveItemTest, RemoveAndReAdd)
{
    auto w = createTabBarWgt();
    ASSERT_NE(w, nullptr);

    w->addItem("temp", "tempKey");
    w->removeItem("tempKey");
    EXPECT_EQ(w->index("tempKey"), -1);

    w->addItem("temp2", "tempKey");
    EXPECT_GE(w->index("tempKey"), 0);
}
