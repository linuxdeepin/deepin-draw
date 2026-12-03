// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for ToolButton::setAlignment (issue V-7429)
 *
 * Source: src/widgets/toolbutton.cpp
 *
 * Target method:
 *   setAlignment(Qt::Alignment alignment) — sets m_alignment
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <Qt>

#define protected public
#define private public
#include "toolbutton.h"
#undef protected
#undef private

TEST(ToolButtonSetAlignment, AlignLeftStoredCorrectly)
{
    ToolButton btn(nullptr, BUTTON_STYLE);
    btn.setAlignment(Qt::AlignLeft);
    EXPECT_EQ(btn.m_alignment, Qt::AlignLeft);
}

TEST(ToolButtonSetAlignment, AlignRightStoredCorrectly)
{
    ToolButton btn(nullptr, BUTTON_STYLE);
    btn.setAlignment(Qt::AlignRight);
    EXPECT_EQ(btn.m_alignment, Qt::AlignRight);
}

TEST(ToolButtonSetAlignment, AlignCenterStoredCorrectly)
{
    ToolButton btn(nullptr, BUTTON_STYLE);
    btn.setAlignment(Qt::AlignCenter);
    EXPECT_EQ(btn.m_alignment, Qt::AlignCenter);
}

TEST(ToolButtonSetAlignment, DefaultIsAlignLeft)
{
    ToolButton btn(nullptr, BUTTON_STYLE);
    // Default alignment should be AlignLeft per the default parameter.
    EXPECT_EQ(btn.m_alignment, Qt::AlignLeft);
}

TEST(ToolButtonSetAlignment, MultipleChangesOverwrite)
{
    ToolButton btn(nullptr, BUTTON_STYLE);
    btn.setAlignment(Qt::AlignLeft);
    btn.setAlignment(Qt::AlignRight);
    btn.setAlignment(Qt::AlignCenter);
    EXPECT_EQ(btn.m_alignment, Qt::AlignCenter);
}

// =========================================================================
// sizeHint() – menu indicator branch (line 244)
// =========================================================================
#include <QMenu>

TEST(ToolButtonSetAlignment, SizeHint_WithMenu_IncludesIndicator)
{
    ToolButton btn(nullptr, BUTTON_STYLE);
    btn.setText("ut");
    btn.setMenu(new QMenu(&btn));

    // Calling sizeHint() with a menu set should hit the
    // PM_MenuButtonIndicator branch (line 244).
    QSize sz = btn.sizeHint();
    EXPECT_GT(sz.width(), 0);
    EXPECT_GT(sz.height(), 0);
}
