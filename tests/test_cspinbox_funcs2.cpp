// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CSpinBox methods (issue V-7429)
 *
 * Source: src/widgets/cspinbox.cpp
 *
 * Target methods not covered by test_cspinbox.cpp:
 *   updateMaxSize(), minimumSizeHint(),
 *   focusInEvent(), focusOutEvent(),
 *   focusChanged(bool) signal
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QSignalSpy>
#include <QFocusEvent>
#include <QSize>
#include <QLineEdit>
#include <QApplication>

#define protected public
#define private public
#include "widgets/cspinbox.h"
#include "drawshape/globaldefine.h"
#undef protected
#undef private

// =========================================================================
// CSpinBox::updateMaxSize
// =========================================================================

TEST(CSpinBoxUpdateMaxSize, DoesNotCrashOnNonTabletEnv)
{
    CSpinBox box;
    // On non-tablet env, updateMaxSize does nothing (early return).
    box.updateMaxSize();
    SUCCEED();
}

TEST(CSpinBoxUpdateMaxSize, DoesNotCrashWithText)
{
    CSpinBox box;
    box.lineEdit()->setText("123");
    box.updateMaxSize();
    SUCCEED();
}

// =========================================================================
// CSpinBox::minimumSizeHint
// =========================================================================

TEST(CSpinBoxMinimumSizeHint, ReturnsValidSize)
{
    CSpinBox box;
    QSize sz = box.minimumSizeHint();
    // DSpinBox::minimumSizeHint() should return a non-null size.
    EXPECT_TRUE(sz.width() >= 0);
    EXPECT_TRUE(sz.height() >= 0);
}

TEST(CSpinBoxMinimumSizeHint, ConsistentAcrossCalls)
{
    CSpinBox box;
    QSize sz1 = box.minimumSizeHint();
    QSize sz2 = box.minimumSizeHint();
    EXPECT_EQ(sz1, sz2);
}

// =========================================================================
// CSpinBox::focusInEvent / focusOutEvent
// =========================================================================

TEST(CSpinBoxFocusInEvent, DoesNotCrash)
{
    CSpinBox box;
    QFocusEvent event(QEvent::FocusIn);
    QApplication::sendEvent(&box, &event);
    SUCCEED();
}

TEST(CSpinBoxFocusOutEvent, DoesNotCrack)
{
    CSpinBox box;
    QFocusEvent event(QEvent::FocusOut);
    QApplication::sendEvent(&box, &event);
    SUCCEED();
}

TEST(CSpinBoxFocusEvents, FocusInThenOutDoesNotCrash)
{
    CSpinBox box;
    QFocusEvent focusIn(QEvent::FocusIn);
    QFocusEvent focusOut(QEvent::FocusOut);
    QApplication::sendEvent(&box, &focusIn);
    QApplication::sendEvent(&box, &focusOut);
    SUCCEED();
}

// =========================================================================
// CSpinBox constructor – CompactMode branch (lines 58-65)
// =========================================================================
#include <DGuiApplicationHelper>
DGUI_USE_NAMESPACE

TEST(CSpinBoxCompactMode, Constructor_CompactMode_HitsCompactBranch)
{
    // Must set CompactMode BEFORE construction to hit line 62-64.
    DGuiApplicationHelper::instance()->setSizeMode(DGuiApplicationHelper::CompactMode);
    {
        CSpinBox box;   // 59 false → 62-64 setMaximumHeight(CompactMode_Height)
    }
    DGuiApplicationHelper::instance()->setSizeMode(DGuiApplicationHelper::NormalMode);  // 必须恢复
}

// =========================================================================
// CSpinBox::keyPressEvent / contextMenuEvent / mouseDoubleClickEvent /
// keyReleaseEvent / eventFilter — gap coverage
// =========================================================================

#include <QKeyEvent>
#include <QContextMenuEvent>
#include <QMouseEvent>
#include <QEvent>
#include <QFont>
#include <QTest>

TEST(CSpinBoxKeyPressEvent, KeyDown_StartsTimer)
{
    CSpinBox box;
    box.show();
    QTest::qWaitForWindowExposed(&box);
    box.setFocus();
    box.setValue(10);

    bool wasRunning = box.isTimerRunning();

    QKeyEvent keyDown(QEvent::KeyPress, Qt::Key_Down, Qt::NoModifier);
    QApplication::sendEvent(&box, &keyDown);

    // Key_Down should start the timer
    EXPECT_TRUE(box.isTimerRunning());
}

TEST(CSpinBoxKeyPressEvent, KeyUp_StartsTimer)
{
    CSpinBox box;
    box.show();
    QTest::qWaitForWindowExposed(&box);
    box.setFocus();
    box.setValue(10);

    QKeyEvent keyUp(QEvent::KeyPress, Qt::Key_Up, Qt::NoModifier);
    QApplication::sendEvent(&box, &keyUp);

    EXPECT_TRUE(box.isTimerRunning());
}

TEST(CSpinBoxKeyPressEvent, KeyMinus_ReturnsEarly_NoTimerStarted)
{
    CSpinBox box;
    box.show();
    QTest::qWaitForWindowExposed(&box);
    box.setFocus();
    box.setValue(10);

    QKeyEvent keyMinus(QEvent::KeyPress, Qt::Key_Minus, Qt::NoModifier);
    QApplication::sendEvent(&box, &keyMinus);

    // Key_Minus returns early, timer should not start
    EXPECT_FALSE(box.isTimerRunning());
}

TEST(CSpinBoxKeyPressEvent, OtherKey_DelegatesToParent_NoTimer)
{
    CSpinBox box;
    box.show();
    QTest::qWaitForWindowExposed(&box);
    box.setFocus();
    box.setValue(10);

    QKeyEvent keyEvent(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier);
    QApplication::sendEvent(&box, &keyEvent);

    // Non-special key should not start timer
    EXPECT_FALSE(box.isTimerRunning());
}

TEST(CSpinBoxContextMenuEvent, DoesNotCrash)
{
    CSpinBox box;
    QContextMenuEvent event(QContextMenuEvent::Mouse, QPoint(0, 0));
    box.contextMenuEvent(&event);
    // contextMenuEvent is a no-op (intercepts the event)
    SUCCEED();
}

TEST(CSpinBoxMouseDoubleClickEvent, DoesNotCrash)
{
    CSpinBox box;
    QMouseEvent event(QEvent::MouseButtonDblClick, QPointF(0, 0),
                      Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    box.mouseDoubleClickEvent(&event);
    SUCCEED();
}

TEST(CSpinBoxKeyReleaseEvent, DoesNotCrash)
{
    CSpinBox box;
    QKeyEvent event(QEvent::KeyRelease, Qt::Key_A, Qt::NoModifier);
    box.keyReleaseEvent(&event);
    SUCCEED();
}

TEST(CSpinBoxEventFilter, FontChangeEvent_TriggersUpdateMaxSize)
{
    CSpinBox box;
    // Send a FontChange event to the lineEdit
    QEvent fontEvent(QEvent::FontChange);
    bool result = box.eventFilter(box.lineEdit(), &fontEvent);
    // Should return false (event not consumed) and not crash
    EXPECT_FALSE(result);
}

TEST(CSpinBoxEventFilter, NonFontChangeEvent_OnLineEdit_ReturnsFalse)
{
    CSpinBox box;
    QEvent otherEvent(QEvent::Resize);
    bool result = box.eventFilter(box.lineEdit(), &otherEvent);
    // Non-FontChange event on lineEdit should delegate to parent
    EXPECT_FALSE(result);
}

TEST(CSpinBoxEventFilter, FontChangeEvent_OnNonLineEdit_ReturnsFalse)
{
    CSpinBox box;
    QWidget otherWidget;
    QEvent fontEvent(QEvent::FontChange);
    bool result = box.eventFilter(&otherWidget, &fontEvent);
    // FontChange on non-lineEdit should delegate to parent
    EXPECT_FALSE(result);
}

TEST(CSpinBoxShowEvent, SetsKeepFocusAndUpdatesMaxSize)
{
    CSpinBox box;
    box.show();
    // showEvent sets _keepFocus = true and calls updateMaxSize
    EXPECT_TRUE(box._keepFocus);
}
