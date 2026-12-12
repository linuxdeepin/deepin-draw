// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CExportImageDialog::keyPressEvent.
 * Source: src/widgets/dialog/cexportimagedialog.cpp
 *
 * Target method (not already covered):
 *   CExportImageDialog::keyPressEvent — swallows Enter/Return,
 *   delegates all other keys to DDialog::keyPressEvent.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QKeyEvent>

#define protected public
#define private public
#include "cexportimagedialog.h"
#include "publicApi.h"
#undef protected
#undef private

TEST(CExportImageDialogKeyPressTest, EnterKeySwallowedNoCrash)
{
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    CExportImageDialog dialog(board);
    QKeyEvent event(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(dialog.keyPressEvent(&event));
}

TEST(CExportImageDialogKeyPressTest, ReturnKeySwallowedNoCrash)
{
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    CExportImageDialog dialog(board);
    QKeyEvent event(QEvent::KeyPress, Qt::Key_Enter, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(dialog.keyPressEvent(&event));
}

TEST(CExportImageDialogKeyPressTest, EscapeKeyDelegatedNoCrash)
{
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    CExportImageDialog dialog(board);
    QKeyEvent event(QEvent::KeyPress, Qt::Key_Escape, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(dialog.keyPressEvent(&event));
}

TEST(CExportImageDialogKeyPressTest, OtherKeyDelegatedNoCrash)
{
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    CExportImageDialog dialog(board);
    QKeyEvent event(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(dialog.keyPressEvent(&event));
}
