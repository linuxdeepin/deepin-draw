// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CPictureTool methods not yet covered.
 * Source: src/drawshape/drawTools/cpicturetool.cpp
 *
 * Target methods:
 *   CPictureTool::attributions()       — returns empty SAttrisList
 *   CPictureTool::~CPictureTool()      — destructor cleans up _pPrivate
 *   CPictureTool::initToolButton()     — creates checkable DToolButton with shortcut
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#define protected public
#define private public
#include "publicApi.h"
#include "cdrawtoolfactory.h"
#include "cpicturetool.h"
#undef protected
#undef private

// =========================================================================
// CPictureTool::attributions
// =========================================================================

TEST(CPictureToolMisc, Attributions_ReturnsEmptyList)
{
    // Arrange
    CPictureTool tool;

    // Act
    DrawAttribution::SAttrisList result = tool.attributions();

    // Assert
    EXPECT_EQ(result.size(), 0);
    EXPECT_TRUE(result.isEmpty());
}

TEST(CPictureToolMisc, Attributions_CalledMultipleTimes_AlwaysEmpty)
{
    // Arrange
    CPictureTool tool;

    // Act
    auto result1 = tool.attributions();
    auto result2 = tool.attributions();
    auto result3 = tool.attributions();

    // Assert
    EXPECT_EQ(result1.size(), 0);
    EXPECT_EQ(result2.size(), 0);
    EXPECT_EQ(result3.size(), 0);
}

// =========================================================================
// CPictureTool destructor
// =========================================================================

TEST(CPictureToolMisc, Destructor_CleansUpPrivatePointer_NoCrash)
{
    // Arrange
    CPictureTool *tool = new CPictureTool();

    // Act & Assert — destructor should not crash
    EXPECT_NO_FATAL_FAILURE(delete tool);
}

TEST(CPictureToolMisc, Destructor_AfterAttributionsCall_NoCrash)
{
    // Arrange
    CPictureTool *tool = new CPictureTool();
    auto result = tool->attributions();
    EXPECT_EQ(result.size(), 0);

    // Act & Assert — destructor after method call should not crash
    EXPECT_NO_FATAL_FAILURE(delete tool);
}

// =========================================================================
// CPictureTool::initToolButton (additional coverage)
// =========================================================================

TEST(CPictureToolMisc, InitToolButton_ReturnsNonNullCheckable)
{
    // Arrange
    CPictureTool tool;

    // Act
    QAbstractButton *btn = tool.initToolButton();

    // Assert
    ASSERT_NE(btn, nullptr);
    EXPECT_TRUE(btn->isCheckable());
    EXPECT_FALSE(btn->toolTip().isEmpty());
    delete btn;
}

TEST(CPictureToolMisc, InitToolButton_HasShortcut)
{
    // Arrange
    CPictureTool tool;

    // Act
    QAbstractButton *btn = tool.initToolButton();

    // Assert
    ASSERT_NE(btn, nullptr);
    EXPECT_FALSE(btn->shortcut().isEmpty());
    delete btn;
}
