// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard::eventFilter and related private helpers.
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods (not already covered):
 *   DrawBoard::eventFilter — handles Shortcut/Hide/FocusOut/FocusIn/Mouse
 *     events; exercises DrawBoard_private::isFocusFriendWgt internally
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QEvent>
#include <QFocusEvent>
#include <QMouseEvent>
#include <QHideEvent>
#include <QTimer>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#undef protected
#undef private

// ===========================================================================
// DrawBoard::eventFilter — various event types
// ===========================================================================

TEST(DrawBoardEventFilterTest, NullEventNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QObject obj;
    // A None-type event should fall through to DWidget::eventFilter.
    QEvent e(QEvent::None);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&obj, &e));
}

TEST(DrawBoardEventFilterTest, ShortcutEventNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QObject obj;
    QEvent e(QEvent::Shortcut);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&obj, &e));
}

TEST(DrawBoardEventFilterTest, HideEventNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QWidget w;
    QHideEvent e;
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&w, &e));
}

TEST(DrawBoardEventFilterTest, FocusOutEventNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QWidget w;
    QFocusEvent e(QEvent::FocusOut, Qt::MouseFocusReason);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&w, &e));
}

TEST(DrawBoardEventFilterTest, FocusInEventNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QWidget w;
    QFocusEvent e(QEvent::FocusIn, Qt::MouseFocusReason);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&w, &e));
}

TEST(DrawBoardEventFilterTest, MouseButtonPressEventNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QWidget w;
    QMouseEvent e(QEvent::MouseButtonPress, QPointF(10, 10),
                  Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&w, &e));
}

TEST(DrawBoardEventFilterTest, MouseButtonReleaseEventNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QWidget w;
    QMouseEvent e(QEvent::MouseButtonRelease, QPointF(10, 10),
                  Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(&w, &e));
}

TEST(DrawBoardEventFilterTest, NullObjectNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QEvent e(QEvent::None);
    EXPECT_NO_FATAL_FAILURE(board->eventFilter(nullptr, &e));
}
