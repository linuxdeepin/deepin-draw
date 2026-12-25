// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for Application::eventFilter and Application::onAttributionChanged
 * with a valid page context (issue V-11459)
 *
 * Source: src/application.cpp
 *
 * Target methods:
 *   Application::eventFilter(QObject *o, QEvent *e)
 *     — simple delegate to QObject::eventFilter, never tested directly.
 *
 *   Application::onAttributionChanged(int attris, const QVariant &var,
 *                                     int phase, bool autoCmdStack)
 *     — previously tested only without a valid page context (the early-return
 *       branch).  These tests exercise the branch where drawBoard() and
 *       currentPage() are both non-null.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QEvent>
#include <QVariant>
#include <QCoreApplication>

#define protected public
#define private public
#include "publicApi.h"
#include "application.h"
#include "globaldefine.h"
#undef protected
#undef private

#include "test_helpers.h"

// ===========================================================================
// Application::eventFilter
// ===========================================================================

TEST(ApplicationEventFilterTest, UnknownEventReturnsFalse)
{
    QObject obj;
    QEvent event(QEvent::User);
    bool result = static_cast<QObject *>(drawApp)->eventFilter(&obj, &event);
    EXPECT_FALSE(result);
}

TEST(ApplicationEventFilterTest, NullEventReturnsFalse)
{
    QObject obj;
    bool result = static_cast<QObject *>(drawApp)->eventFilter(&obj, nullptr);
    EXPECT_FALSE(result);
}

TEST(ApplicationEventFilterTest, MouseButtonPressEventReturnsFalse)
{
    QWidget widget;
    QEvent event(QEvent::MouseButtonPress);
    bool result = static_cast<QObject *>(drawApp)->eventFilter(&widget, &event);
    EXPECT_FALSE(result);
}

// ===========================================================================
// Application::onAttributionChanged — valid page context branch
// ===========================================================================

TEST(ApplicationOnAttributionChangedTest, WithValidPageNoCrash)
{
    createNewViewByShortcutKey();
    ASSERT_NE(drawApp->drawBoard(), nullptr);
    ASSERT_NE(drawApp->drawBoard()->currentPage(), nullptr);

    QVariant var(42);
    drawApp->onAttributionChanged(1, var, 0, false);
    SUCCEED();
}

TEST(ApplicationOnAttributionChangedTest, WithInvalidVariantNoCrash)
{
    createNewViewByShortcutKey();
    ASSERT_NE(drawApp->drawBoard(), nullptr);
    ASSERT_NE(drawApp->drawBoard()->currentPage(), nullptr);

    QVariant invalid;
    drawApp->onAttributionChanged(1, invalid, 0, true);
    SUCCEED();
}

TEST(ApplicationOnAttributionChangedTest, WithNullPageNoCrash)
{
    // Close all pages so currentPage() is null — exercises early return.
    DrawBoard *board = drawApp->drawBoard();
    ASSERT_NE(board, nullptr);
    while (board->count() > 0) {
        Page *p = board->firstPage();
        if (p == nullptr || !p->close(true))
            break;
        QCoreApplication::sendPostedEvents(board, QEvent::MetaCall);
    }
    ASSERT_EQ(board->count(), 0);

    QVariant var(42);
    drawApp->onAttributionChanged(1, var, 0, false);
    SUCCEED();
}

// ===========================================================================
// Application::execPicturesLimit — count > 30 shows warning dialog
// ===========================================================================

TEST(ApplicationExecPicturesLimitTest, CountExceeds30ShowsDialogReturnsNegOne)
{
    createNewViewByShortcutKey();

    ModalDialogCloser closer;

    int result = drawApp->execPicturesLimit(31);
    closer.stop();

    // When count exceeds 30, the function shows a warning and returns -1.
    EXPECT_EQ(result, -1);
}
