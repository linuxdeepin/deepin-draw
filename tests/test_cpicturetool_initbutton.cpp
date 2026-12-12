// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CPictureTool::initToolButton and attributions.
 * Source: src/drawshape/drawTools/cpicturetool.cpp
 *
 * Target methods (not already covered):
 *   CPictureTool::initToolButton — creates DToolButton with shortcut/tooltip
 *   CPictureTool::attributions — returns empty attribute list
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <DToolButton>
#include <QKeySequence>

#define protected public
#define private public
#include "globaldefine.h"
#include "cdrawtoolfactory.h"
#include "cpicturetool.h"
#include "publicApi.h"
#undef protected
#undef private

// ===========================================================================
// CPictureTool::initToolButton
// ===========================================================================

TEST(CPictureToolInitToolButtonTest, ReturnsNonNullButton)
{
    CPictureTool *picTool = dynamic_cast<CPictureTool *>(
        CDrawToolFactory::tool(picture));
    ASSERT_NE(picTool, nullptr);

    QAbstractButton *btn = picTool->initToolButton();
    EXPECT_NE(btn, nullptr);
    delete btn;
}

TEST(CPictureToolInitToolButtonTest, ButtonIsCheckable)
{
    CPictureTool *picTool = dynamic_cast<CPictureTool *>(
        CDrawToolFactory::tool(picture));
    ASSERT_NE(picTool, nullptr);

    QAbstractButton *btn = picTool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_TRUE(btn->isCheckable());
    delete btn;
}

TEST(CPictureToolInitToolButtonTest, ButtonHasShortcut)
{
    CPictureTool *picTool = dynamic_cast<CPictureTool *>(
        CDrawToolFactory::tool(picture));
    ASSERT_NE(picTool, nullptr);

    QAbstractButton *btn = picTool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_FALSE(btn->shortcut().isEmpty());
    delete btn;
}

TEST(CPictureToolInitToolButtonTest, ButtonHasToolTip)
{
    CPictureTool *picTool = dynamic_cast<CPictureTool *>(
        CDrawToolFactory::tool(picture));
    ASSERT_NE(picTool, nullptr);

    QAbstractButton *btn = picTool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_FALSE(btn->toolTip().isEmpty());
    delete btn;
}

TEST(CPictureToolInitToolButtonTest, ButtonHasFixedFixedSize)
{
    CPictureTool *picTool = dynamic_cast<CPictureTool *>(
        CDrawToolFactory::tool(picture));
    ASSERT_NE(picTool, nullptr);

    QAbstractButton *btn = picTool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_EQ(btn->sizePolicy().horizontalPolicy(), QSizePolicy::Fixed);
    delete btn;
}

// ===========================================================================
// CPictureTool::attributions
// ===========================================================================

TEST(CPictureToolAttributionsTest, ReturnsEmptyList)
{
    CPictureTool *picTool = dynamic_cast<CPictureTool *>(
        CDrawToolFactory::tool(picture));
    ASSERT_NE(picTool, nullptr);

    DrawAttribution::SAttrisList result = picTool->attributions();
    EXPECT_TRUE(result.isEmpty());
}
