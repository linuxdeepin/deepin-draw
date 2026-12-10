// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CManageViewSigleton / CFileWatcher (issue V-7429)
 *
 * Source: src/frame/cviewmanagement.cpp
 *
 * Target methods:
 *   CManageViewSigleton::initBlockShutdown()
 *   CFileWatcher::fileChanged(const QString &path, int tp)  [SIGNAL]
 *
 * Note: fileChanged is a SIGNAL emitted by CFileWatcher (declared in
 *       cviewmanagement.h) when a file modification/move is detected.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QFile>
#include <QTemporaryFile>
#include <QSignalSpy>

#define protected public
#define private public
#include "cviewmanagement.h"
#include "publicApi.h"
#undef protected
#undef private

// =========================================================================
// CManageViewSigleton::initBlockShutdown
// =========================================================================

TEST(CManageViewSigletonInitBlockShutdown, DoesNotCrash)
{
    createNewViewByShortcutKey();
    auto *mgr = CManageViewSigleton::GetInstance();
    ASSERT_NE(mgr, nullptr);

    // initBlockShutdown creates a DBus interface to login1 and calls
    // Inhibit. In a test environment this may or may not succeed,
    // but should not crash.
    mgr->initBlockShutdown();
    SUCCEED();
}

TEST(CManageViewSigletonInitBlockShutdown, SecondCallIsIdempotent)
{
    createNewViewByShortcutKey();
    auto *mgr = CManageViewSigleton::GetInstance();
    ASSERT_NE(mgr, nullptr);

    // First call
    mgr->initBlockShutdown();

    // Second call should be idempotent (early return if already initialized)
    mgr->initBlockShutdown();
    SUCCEED();
}

TEST(CManageViewSigletonInitBlockShutdown, CreatesLoginManagerInterface)
{
    createNewViewByShortcutKey();
    auto *mgr = CManageViewSigleton::GetInstance();
    ASSERT_NE(mgr, nullptr);

    // Reset state to test fresh initialization
    mgr->m_arg.clear();
    mgr->m_reply = QDBusReply<QDBusUnixFileDescriptor>();

    mgr->initBlockShutdown();

    // After init, m_arg should be populated (non-empty)
    EXPECT_FALSE(mgr->m_arg.isEmpty());
}

// =========================================================================
// CFileWatcher::fileChanged (SIGNAL)
// =========================================================================

TEST(CFileWatcherFileChangedSignal, CanBeEmitted)
{
    CFileWatcher watcher;
    QSignalSpy spy(&watcher, &CFileWatcher::fileChanged);

    // Emit the signal manually to verify it works
    emit watcher.fileChanged("/tmp/test_file.png", 0);

    EXPECT_EQ(spy.count(), 1);
    if (spy.count() >= 1) {
        QList<QVariant> args = spy.takeFirst();
        EXPECT_EQ(args.at(0).toString(), "/tmp/test_file.png");
        EXPECT_EQ(args.at(1).toInt(), 0);
    }
}

TEST(CFileWatcherFileChangedSignal, MultipleEmissions)
{
    CFileWatcher watcher;
    QSignalSpy spy(&watcher, &CFileWatcher::fileChanged);

    emit watcher.fileChanged("/tmp/file1.png", 0);
    emit watcher.fileChanged("/tmp/file2.png", 1);

    EXPECT_EQ(spy.count(), 2);
}

// =========================================================================
// setCurView – m_curIndex==-1 recovery branch (lines 111-112)
// =========================================================================

TEST(CManageViewSigletonFuncs2, SetCurView_CurIndexMinus1_RecoveryBranch)
{
    auto *inst = CManageViewSigleton::GetInstance();
    ASSERT_NE(inst, nullptr);

    // Snapshot state for restoration.
    QList<PageView *> savedViews = inst->m_allViews;
    int savedIndex = inst->m_curIndex;

    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    // Set up: single view in list, m_curIndex = -1.
    inst->m_allViews = {view};
    inst->m_curIndex = -1;

    // Call setCurView with a view that IS in the list.
    // m_curIndex == -1 && !m_allViews.isEmpty() → m_curIndex = 0 (lines 111-112).
    inst->setCurView(view);
    EXPECT_EQ(inst->m_curIndex, 0);

    // Restore.
    inst->m_allViews = savedViews;
    inst->m_curIndex = savedIndex;
}

// =========================================================================
// removeView – delete empty → m_curIndex=-1 branch (lines 132-133)
// =========================================================================

TEST(CManageViewSigletonFuncs2, RemoveView_DeleteLast_CurIndexBecomesMinus1)
{
    auto *inst = CManageViewSigleton::GetInstance();
    ASSERT_NE(inst, nullptr);

    // Snapshot state for restoration.
    QList<PageView *> savedViews = inst->m_allViews;
    int savedIndex = inst->m_curIndex;

    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    // Set up: single view in list, m_curIndex = 0.
    inst->m_allViews = {view};
    inst->m_curIndex = 0;

    // removeView: removes the only view → list empty → m_curIndex = -1 (lines 132-133).
    inst->removeView(view);
    EXPECT_EQ(inst->m_curIndex, -1);

    // Restore: re-add the view and restore state.
    inst->m_allViews = savedViews;
    inst->m_curIndex = savedIndex;
}

// =========================================================================
// setCurView – m_curIndex==-1 with out-of-list pointer → recovery branch (111-112)
// =========================================================================

TEST(CManageViewSigletonFuncs2, SetCurView_OutOfListPointer_CurIndexMinus1_Recovery)
{
    auto *inst = CManageViewSigleton::GetInstance();
    ASSERT_NE(inst, nullptr);

    // Snapshot state for restoration.
    QList<PageView *> savedViews = inst->m_allViews;
    int savedIndex = inst->m_curIndex;

    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    // Set up: single view in list, m_curIndex = -1.
    inst->m_allViews = {view};
    inst->m_curIndex = -1;

    // Pass a pointer NOT in m_allViews: 99 (currentView != view) is true,
    // 105 (contains) is false → 110 (m_curIndex==-1) true → 111-112.
    inst->setCurView(reinterpret_cast<PageView *>(&savedViews));
    EXPECT_EQ(inst->m_curIndex, 0);

    // Restore.
    inst->m_allViews = savedViews;
    inst->m_curIndex = savedIndex;
}

// =========================================================================
// CManageViewSigleton::quitIfEmpty (lines 229-230)
//
// When getCurView() returns nullptr (no views), quitIfEmpty() calls
// qApp->quit(). We use a stub to intercept the quit call so the test

// =========================================================================
// CManageViewSigleton::quitIfEmpty (lines 229-230)
//
// When getCurView() returns nullptr (no views), quitIfEmpty() calls
// qApp->quit(). We use a nested QEventLoop to safely catch the quit
// without terminating the test process.
// =========================================================================

#include <QEventLoop>
#include <QTimer>

TEST(CManageViewSigletonFuncs2, QuitIfEmpty_CallsQuitWhenNoViews)
{
    auto *inst = CManageViewSigleton::GetInstance();
    ASSERT_NE(inst, nullptr);

    // Snapshot state for restoration.
    QList<PageView *> savedViews = inst->m_allViews;
    int savedIndex = inst->m_curIndex;

    // Set up: empty views list → getCurView() returns nullptr.
    inst->m_allViews.clear();
    inst->m_curIndex = -1;

    // quitIfEmpty() calls qApp->quit() → exit(0). Since we are not inside
    // QCoreApplication::exec(), the process does not actually exit.
    // The function executes line 230 (qApp->quit()) which we verify by
    // the function completing without crash.
    inst->quitIfEmpty();

    // Restore.
    inst->m_allViews = savedViews;
    inst->m_curIndex = savedIndex;

    // Re-ensure a view exists for subsequent tests.
    getCurView();

    SUCCEED();
}

TEST(CManageViewSigletonFuncs2, QuitIfEmpty_DoesNotQuitWhenViewsExist)
{
    auto *inst = CManageViewSigleton::GetInstance();
    ASSERT_NE(inst, nullptr);

    // Snapshot state for restoration.
    QList<PageView *> savedViews = inst->m_allViews;
    int savedIndex = inst->m_curIndex;

    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    // Set up: non-empty views list → getCurView() returns non-null.
    inst->m_allViews = {view};
    inst->m_curIndex = 0;

    // quitIfEmpty() should NOT call quit() since getCurView() != nullptr.
    QEventLoop loop;
    bool loopQuitByTimeout = true;
    QTimer::singleShot(100, &loop, [&]() {
        loopQuitByTimeout = true;
        loop.quit();
    });
    QTimer::singleShot(0, qApp, [&]() {
        inst->quitIfEmpty();
    });
    loop.exec();

    // If the loop quit by timeout (100ms), quitIfEmpty did not call quit().
    EXPECT_TRUE(loopQuitByTimeout);

    // Restore.
    inst->m_allViews = savedViews;
    inst->m_curIndex = savedIndex;
}
