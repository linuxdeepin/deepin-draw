// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard file-hander accessor and getPageByFile edge cases.
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods:
 *   DrawBoard::fileHander()
 *   DrawBoard::fileWatcher()
 *   DrawBoard::getPageByFile(const QString &)
 *   DrawBoard::currentAttris()
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "globaldefine.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// DrawBoard::fileHander
// ---------------------------------------------------------------------------

TEST(DrawBoardFileHanderExt, ReturnsNonNull)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    EXPECT_NE(board->fileHander(), nullptr);
}

TEST(DrawBoardFileHanderExt, SameInstanceAcrossCalls)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto *first = board->fileHander();
    auto *second = board->fileHander();
    EXPECT_EQ(first, second);
}

// ---------------------------------------------------------------------------
// DrawBoard::fileWatcher
// ---------------------------------------------------------------------------

TEST(DrawBoardFileWatcherExt, ReturnsNonNull)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    EXPECT_NE(board->fileWatcher(), nullptr);
}

TEST(DrawBoardFileWatcherExt, SameInstanceAcrossCalls)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto *first = board->fileWatcher();
    auto *second = board->fileWatcher();
    EXPECT_EQ(first, second);
}

// ---------------------------------------------------------------------------
// DrawBoard::getPageByFile
// ---------------------------------------------------------------------------

TEST(DrawBoardGetPageByFileExt, EmptyPathReturnsNullptr)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // toLegalFile("") returns empty → getPageByFile returns nullptr.
    EXPECT_EQ(board->getPageByFile(QString()), nullptr);
}

TEST(DrawBoardGetPageByFileExt, NonExistentFileReturnsNullptr)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // A legal but non-loaded file path should not match any page.
    EXPECT_EQ(board->getPageByFile(QStringLiteral("/tmp/nonexistent-ddraw-file.png")), nullptr);
}

// ---------------------------------------------------------------------------
// DrawBoard::currentAttris (smoke: non-empty after page creation)
// ---------------------------------------------------------------------------

TEST(DrawBoardCurrentAttrisExt, ReturnsNonEmptyAfterPageCreated)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto attris = board->currentAttris();
    EXPECT_FALSE(attris.isEmpty());
}
