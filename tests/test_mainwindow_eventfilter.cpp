// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for MainWindow::eventFilter (issue V-11459)
 *
 * Source: src/frame/mainwindow.cpp
 *
 * Target method:
 *   MainWindow::eventFilter(QObject *o, QEvent *e)
 *
 * Branches:
 *   1. Non-widget object  → falls through to DMainWindow::eventFilter
 *   2. Widget but not titlebar → falls through
 *   3. Titlebar + Resize event + m_topToolbar != nullptr → sets geometry
 *   4. Titlebar + non-Resize event → no-op, falls through
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QEvent>
#include <QResizeEvent>
#include <DTitlebar>

#define protected public
#define private public
#include "publicApi.h"
#include "mainwindow.h"
#include "globaldefine.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// Non-widget object → base behaviour
// ---------------------------------------------------------------------------
TEST(MainWindowEventFilterTest, NonWidgetObjectReturnsBaseBehavior)
{
    MainWindow *mw = getMainWindow();
    ASSERT_NE(mw, nullptr);

    QObject nonWidget;
    QEvent event(QEvent::User);
    bool result = mw->eventFilter(&nonWidget, &event);
    EXPECT_FALSE(result);
}

// ---------------------------------------------------------------------------
// Widget but not titlebar → base behaviour
// ---------------------------------------------------------------------------
TEST(MainWindowEventFilterTest, WidgetNotTitlebarReturnsBaseBehavior)
{
    MainWindow *mw = getMainWindow();
    ASSERT_NE(mw, nullptr);

    QWidget otherWidget;
    QEvent event(QEvent::Resize);
    bool result = mw->eventFilter(&otherWidget, &event);
    EXPECT_FALSE(result);
}

// ---------------------------------------------------------------------------
// Titlebar + Resize event → sets geometry on m_topToolbar
// ---------------------------------------------------------------------------
TEST(MainWindowEventFilterTest, TitlebarResizeEventSetsTopToolbarGeometry)
{
    MainWindow *mw = getMainWindow();
    ASSERT_NE(mw, nullptr);

    QWidget *tb = mw->titlebar();
    ASSERT_NE(tb, nullptr);
    ASSERT_NE(mw->m_topToolbar, nullptr);

    QResizeEvent resizeEvent(QSize(800, 30), QSize(600, 30));
    mw->eventFilter(tb, &resizeEvent);

    QRect newGeometry = mw->m_topToolbar->geometry();
    EXPECT_EQ(newGeometry.x(), 60);
    EXPECT_EQ(newGeometry.y(), 0);
    EXPECT_EQ(newGeometry.width(), mw->titlebar()->width() - 60 - 200);
    EXPECT_EQ(newGeometry.height(), tb->height());
}

// ---------------------------------------------------------------------------
// Titlebar + non-Resize event → no crash
// ---------------------------------------------------------------------------
TEST(MainWindowEventFilterTest, TitlebarNonResizeEventNoCrash)
{
    MainWindow *mw = getMainWindow();
    ASSERT_NE(mw, nullptr);

    QWidget *tb = mw->titlebar();
    ASSERT_NE(tb, nullptr);

    QEvent moveEvent(QEvent::Move);
    bool result = mw->eventFilter(tb, &moveEvent);
    EXPECT_FALSE(result);
}
