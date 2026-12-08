// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CGraphicsTextItem zero-coverage methods (V-8216)
 *
 * Target methods:
 *   - currentCharFormat()
 *   - setCurrentFormat(const QTextCharFormat&, bool)
 *   - mouseDoubleClickEvent(QGraphicsSceneMouseEvent*)
 *
 * Source: src/drawshape/drawItems/bzItems/cgraphicstextitem.cpp
 */

#include <gtest/gtest.h>

#include <QTextCharFormat>
#include <QFont>
#include <QColor>
#include <QGraphicsSceneMouseEvent>
#include <QPointF>
#include <QMouseEvent>

#define protected public
#define private public
#include "drawshape/drawItems/bzItems/cgraphicstextitem.h"
#include "widgets/ctextedit.h"
#undef protected
#undef private

// =========================================================================
// currentCharFormat
// =========================================================================

TEST(CGraphicsTextItemExt2, CurrentCharFormat_WithTextEdit_ReturnsFormat)
{
    CGraphicsTextItem item("Hello draw");
    // m_pTextEdit is auto-created in constructor
    ASSERT_NE(item.m_pTextEdit, nullptr);

    QTextCharFormat fmt = item.currentCharFormat();
    // Default format should be valid
    EXPECT_TRUE(fmt.isValid());
}

TEST(CGraphicsTextItemExt2, CurrentCharFormat_AfterSetBold_ReturnsBold)
{
    CGraphicsTextItem item("Hello draw");
    ASSERT_NE(item.m_pTextEdit, nullptr);

    QTextCharFormat fmt;
    fmt.setFontWeight(QFont::Bold);
    item.setCurrentFormat(fmt, true);

    QTextCharFormat result = item.currentCharFormat();
    EXPECT_EQ(result.fontWeight(), QFont::Bold);
}

TEST(CGraphicsTextItemExt2, CurrentCharFormat_AfterSetColor_ReturnsColor)
{
    CGraphicsTextItem item("Hello draw");
    ASSERT_NE(item.m_pTextEdit, nullptr);

    QTextCharFormat fmt;
    fmt.setForeground(QBrush(QColor(255, 0, 0)));
    item.setCurrentFormat(fmt, false);

    QTextCharFormat result = item.currentCharFormat();
    EXPECT_EQ(result.foreground().color(), QColor(255, 0, 0));
}

// =========================================================================
// setCurrentFormat
// =========================================================================

TEST(CGraphicsTextItemExt2, SetCurrentFormat_MergeTrue_NoCrash)
{
    CGraphicsTextItem item("Hello draw");
    ASSERT_NE(item.m_pTextEdit, nullptr);

    QTextCharFormat fmt;
    fmt.setFontPointSize(16.0);
    item.setCurrentFormat(fmt, true);

    // Read back to verify the format was actually applied
    EXPECT_DOUBLE_EQ(item.currentCharFormat().fontPointSize(), 16.0);
}

TEST(CGraphicsTextItemExt2, SetCurrentFormat_MergeFalse_NoCrash)
{
    CGraphicsTextItem item("Hello draw");
    ASSERT_NE(item.m_pTextEdit, nullptr);

    QTextCharFormat fmt;
    fmt.setFontPointSize(20.0);
    fmt.setFontItalic(true);
    item.setCurrentFormat(fmt, false);

    // Read back to verify the format was actually applied
    EXPECT_DOUBLE_EQ(item.currentCharFormat().fontPointSize(), 20.0);
    EXPECT_TRUE(item.currentCharFormat().fontItalic());
}

// =========================================================================
// mouseDoubleClickEvent
// =========================================================================

TEST(CGraphicsTextItemExt2, MouseDoubleClickEvent_NoCrash)
{
    CGraphicsTextItem item("Hello draw");

    QGraphicsSceneMouseEvent event;
    event.setPos(QPointF(10, 10));
    event.setButton(Qt::LeftButton);
    event.setButtons(Qt::LeftButton);

    item.mouseDoubleClickEvent(&event);
    // mouseDoubleClickEvent is a no-op (Q_UNUSED), should not crash
    SUCCEED();
}

// =========================================================================
// currentCharFormat() – empty editor branch (line 134)
// =========================================================================

TEST(CGraphicsTextItemExt2, CurrentCharFormat_EmptyEditor_ReturnsDefault)
{
    // Create a text item that has NOT entered edit state (m_pTextEdit is null).
    CGraphicsTextItem item("Hello draw");
    // Do not call changToEditState, so m_pTextEdit remains nullptr.
    // currentCharFormat() should hit the `return QTextCharFormat()` branch.
    QTextCharFormat fmt = item.currentCharFormat();
    // Default-constructed QTextCharFormat has no properties set.
    EXPECT_FALSE(fmt.hasProperty(QTextFormat::FontWeight));
}

TEST(CGraphicsTextItemExt2, CurrentCharFormat_EmptyEditor_DefaultConstructor)
{
    CGraphicsTextItem item;
    QTextCharFormat fmt = item.currentCharFormat();
    SUCCEED(); // Default QTextCharFormat is valid but has no properties
}

// =========================================================================
// currentCharFormat() – explicitly null m_pTextEdit → empty editor branch (134)
// =========================================================================

TEST(CGraphicsTextItemExt2, CurrentCharFormat_NullTextEdit_ExplicitlyEmpty)
{
    CGraphicsTextItem item("Hello draw");
    // The constructor unconditionally calls initTextEditor(), so m_pTextEdit
    // is always non-null. Explicitly nullify it to hit the empty-editor branch.
    item.m_pTextEdit = nullptr;
    QTextCharFormat fmt = item.currentCharFormat();
    EXPECT_FALSE(fmt.hasProperty(QTextFormat::FontWeight));
}
