// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for src/utils/baseutils.cpp
 *
 * specifiedColorList() and pickColorCursor() are the two active (non-commented)
 * functions in baseutils.cpp and had zero test coverage.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QColor>
#include <QList>
#include <QCursor>
#include <QPixmap>

#include "utils/baseutils.h"

// ---------------------------------------------------------------------------
// specifiedColorList
// ---------------------------------------------------------------------------

TEST(SpecifiedColorListFuncsTest, ReturnsNonEmptyList)
{
    QList<QColor> colors = specifiedColorList();
    EXPECT_FALSE(colors.isEmpty());
}

TEST(SpecifiedColorListFuncsTest, ReturnsExactly32Colors)
{
    QList<QColor> colors = specifiedColorList();
    EXPECT_EQ(colors.size(), 32);
}

TEST(SpecifiedColorListFuncsTest, FirstColorIsTransparentWhite)
{
    QList<QColor> colors = specifiedColorList();
    ASSERT_FALSE(colors.isEmpty());
    EXPECT_EQ(colors.first(), QColor(255, 255, 255, 0));
}

TEST(SpecifiedColorListFuncsTest, LastColorIsBlack)
{
    QList<QColor> colors = specifiedColorList();
    ASSERT_FALSE(colors.isEmpty());
    EXPECT_EQ(colors.last(), QColor("#000000"));
}

TEST(SpecifiedColorListFuncsTest, ContainsKnownColor)
{
    QList<QColor> colors = specifiedColorList();
    EXPECT_TRUE(colors.contains(QColor("#ff0c0c")));
    EXPECT_TRUE(colors.contains(QColor("#FFFFFF")));
    EXPECT_TRUE(colors.contains(QColor("#1B1B1B")));
}

TEST(SpecifiedColorListFuncsTest, MultipleCallsReturnConsistentResults)
{
    QList<QColor> first = specifiedColorList();
    QList<QColor> second = specifiedColorList();
    EXPECT_EQ(first.size(), second.size());
    for (int i = 0; i < first.size(); ++i) {
        EXPECT_EQ(first[i], second[i]);
    }
}

// ---------------------------------------------------------------------------
// pickColorCursor
// ---------------------------------------------------------------------------

TEST(PickColorCursorFuncsTest, ReturnsValidCursor)
{
    QCursor cursor = pickColorCursor();
    EXPECT_FALSE(cursor.pixmap().isNull());
}

TEST(PickColorCursorFuncsTest, CursorHasValidPixmap)
{
    QCursor cursor = pickColorCursor();
    QPixmap pixmap = cursor.pixmap();
    EXPECT_FALSE(pixmap.isNull());
    EXPECT_GT(pixmap.width(), 0);
    EXPECT_GT(pixmap.height(), 0);
}

TEST(PickColorCursorFuncsTest, CursorPixmapIsExpectedSize)
{
    QCursor cursor = pickColorCursor();
    QPixmap pixmap = cursor.pixmap();
    // The implementation creates an 11x11 pixmap
    EXPECT_EQ(pixmap.width(), 11);
    EXPECT_EQ(pixmap.height(), 11);
}

TEST(PickColorCursorFuncsTest, HotspotIsCenterOfPixmap)
{
    QCursor cursor = pickColorCursor();
    // The implementation passes hotspot (-1, -1) which Qt interprets
    // as the center of the 11x11 pixmap → (5, 5)
    EXPECT_EQ(cursor.hotSpot().x(), 5);
    EXPECT_EQ(cursor.hotSpot().y(), 5);
}
