// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CPictureTool::onStatusChanged (issue V-11459)
 *
 * Source: src/drawshape/drawTools/cpicturetool.cpp
 *
 * Target method:
 *   void CPictureTool::onStatusChanged(EStatus oldStatus, EStatus nowStatus)
 *
 * Branches:
 *   1. nowStatus != EReady (e.g. EIdle, EWorking) → no-op, no crash
 *   2. nowStatus == EReady → opens DFileDialog; in offscreen mode dialog
 *      is rejected (not Accepted), so drawBoard()->setCurrentTool(selection)
 *      is called.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QApplication>
#include <QDialog>

#define protected public
#define private public
#include "publicApi.h"
#include "cpicturetool.h"
#include "cdrawtoolfactory.h"
#include "idrawtool.h"
#include "globaldefine.h"
#undef protected
#undef private

#include "test_helpers.h"

// ---------------------------------------------------------------------------
// nowStatus = EIdle → no-op (function body only runs for EReady)
// ---------------------------------------------------------------------------
TEST(CPictureToolOnStatusChangedTest, EIdleStatusNoCrash)
{
    CPictureTool tool;
    tool.onStatusChanged(IDrawTool::EIdle, IDrawTool::EIdle);
    SUCCEED();
}

// ---------------------------------------------------------------------------
// nowStatus = EWorking → no-op
// ---------------------------------------------------------------------------
TEST(CPictureToolOnStatusChangedTest, EWorkingStatusNoCrash)
{
    CPictureTool tool;
    tool.onStatusChanged(IDrawTool::EIdle, IDrawTool::EWorking);
    SUCCEED();
}

// ---------------------------------------------------------------------------
// nowStatus = EReady → opens DFileDialog (rejected in offscreen mode),
// then calls drawBoard()->setCurrentTool(selection)
// ---------------------------------------------------------------------------
TEST(CPictureToolOnStatusChangedTest, EReadyStatusOpensDialogNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    CPictureTool tool;
    tool.setDrawBoard(board);

    // Set up a timer to close any modal dialog that appears (same pattern
    // as test_cexportimagedialog_showdir.cpp).
    ModalDialogCloser closer;

    tool.onStatusChanged(IDrawTool::EIdle, IDrawTool::EReady);
    closer.stop();

    // After dialog rejection, tool switches to selection.
    SUCCEED();
}
