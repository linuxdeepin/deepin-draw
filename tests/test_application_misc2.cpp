// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for Application methods not already covered.
 * Source: src/application.cpp
 *
 * Target methods (not already covered):
 *   Application::setCurrentTool — delegates to drawBoard toolManager
 *   Application::attributionsWgt — returns topToolbar attributionsWgt
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#define protected public
#define private public
#include "publicApi.h"
#include "application.h"
#include "globaldefine.h"
#undef protected
#undef private

// ===========================================================================
// Application::setCurrentTool
// ===========================================================================

TEST(ApplicationSetCurrentToolTest, SetToSelectionNoCrash)
{
    createNewViewByShortcutKey();
    drawApp->setCurrentTool(selection);
    EXPECT_EQ(drawApp->currentTool(), selection);
}

TEST(ApplicationSetCurrentToolTest, SetToRectangleNoCrash)
{
    createNewViewByShortcutKey();
    drawApp->setCurrentTool(rectangle);
    EXPECT_EQ(drawApp->currentTool(), rectangle);
}

TEST(ApplicationSetCurrentToolTest, SetToEllipseNoCrash)
{
    createNewViewByShortcutKey();
    drawApp->setCurrentTool(ellipse);
    EXPECT_EQ(drawApp->currentTool(), ellipse);
}

TEST(ApplicationSetCurrentToolTest, SwitchBetweenTools)
{
    createNewViewByShortcutKey();
    drawApp->setCurrentTool(rectangle);
    EXPECT_EQ(drawApp->currentTool(), rectangle);

    drawApp->setCurrentTool(ellipse);
    EXPECT_EQ(drawApp->currentTool(), ellipse);

    drawApp->setCurrentTool(selection);
    EXPECT_EQ(drawApp->currentTool(), selection);
}

// ===========================================================================
// Application::attributionsWgt
// ===========================================================================

TEST(ApplicationAttributionsWgtTest, ReturnsNonNull)
{
    createNewViewByShortcutKey();
    auto wgt = drawApp->attributionsWgt();
    EXPECT_NE(wgt, nullptr);
}
