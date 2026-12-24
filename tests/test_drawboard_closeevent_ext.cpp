// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard::closeEvent with pages (issue V-11459)
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target method:
 *   void DrawBoard::closeEvent(QCloseEvent *event)
 *
 * Previously only tested with no pages (test_zerocoverage_ext.cpp).
 * These tests exercise the branch where pages exist and close successfully,
 * verifying event->accept() and the toClose() signal.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QCloseEvent>
#include <QSignalSpy>
#include <QStackedWidget>
#include <QCoreApplication>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// Helper: force-close all pages on the board.
// ---------------------------------------------------------------------------
static void forceCloseAllPages(DrawBoard *board)
{
    while (board->count() > 0) {
        Page *pg = board->firstPage();
        if (pg == nullptr)
            break;
        if (!pg->close(true))
            break;
        QCoreApplication::sendPostedEvents(board, QEvent::MetaCall);
    }
}

// ---------------------------------------------------------------------------
// closeEvent with pages that force-close successfully → event accepted
// ---------------------------------------------------------------------------
TEST(DrawBoardCloseEventExtTest, CloseEventWithPagesAcceptsAndEmitsToClose)
{
    MainWindow *mw = getMainWindow();
    ASSERT_NE(mw, nullptr);
    DrawBoard *board = mw->drawBoard();
    ASSERT_NE(board, nullptr);

    // Start clean.
    forceCloseAllPages(board);

    // Add a blank page so the board has at least one page.
    board->addPage("");
    ASSERT_GE(board->count(), 1);

    // Set autoClose to false so closePage won't trigger autoClose logic.
    board->setAutoClose(false);

    // Watch the toClose signal.
    QSignalSpy spy(board, &DrawBoard::toClose);

    QCloseEvent event;
    board->closeEvent(&event);

    // When all pages close successfully, event is accepted and toClose emitted.
    EXPECT_TRUE(event.isAccepted());
    EXPECT_EQ(spy.count(), 1);
}

// ---------------------------------------------------------------------------
// closeEvent with no pages → event accepted (regression for existing test)
// ---------------------------------------------------------------------------
TEST(DrawBoardCloseEventExtTest, CloseEventWithNoPagesAccepts)
{
    MainWindow *mw = getMainWindow();
    ASSERT_NE(mw, nullptr);
    DrawBoard *board = mw->drawBoard();
    ASSERT_NE(board, nullptr);

    forceCloseAllPages(board);
    ASSERT_EQ(board->count(), 0);

    QCloseEvent event;
    board->closeEvent(&event);
    EXPECT_TRUE(event.isAccepted());
}
