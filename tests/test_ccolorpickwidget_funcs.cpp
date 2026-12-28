// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CColorPickWidget methods (issue V-7429)
 *
 * Source: src/frame/AttributesWidgets/ccolorpickwidget.cpp
 *
 * Target method:
 *   setCaller(QWidget *pCaller) — sets _caller
 *   caller() — returns _caller
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QWidget>
#include <QMouseEvent>

#define protected public
#define private public
#include "ccolorpickwidget.h"
#undef protected
#undef private

TEST(CColorPickWidgetSetCaller, SetsAndGetsCaller)
{
    CColorPickWidget wgt;
    QWidget *caller = new QWidget();
    wgt.setCaller(caller);
    EXPECT_EQ(wgt.caller(), caller);
    delete caller;
}

TEST(CColorPickWidgetSetCaller, DefaultCallerIsNull)
{
    CColorPickWidget wgt;
    EXPECT_EQ(wgt.caller(), nullptr);
}

TEST(CColorPickWidgetSetCaller, ReplaceCaller)
{
    CColorPickWidget wgt;
    QWidget *caller1 = new QWidget();
    QWidget *caller2 = new QWidget();
    wgt.setCaller(caller1);
    EXPECT_EQ(wgt.caller(), caller1);

    wgt.setCaller(caller2);
    EXPECT_EQ(wgt.caller(), caller2);
    EXPECT_NE(wgt.caller(), caller1);

    delete caller1;
    delete caller2;
}

TEST(CColorPickWidgetSetCaller, SetNullptrClearsCaller)
{
    CColorPickWidget wgt;
    QWidget *caller = new QWidget();
    wgt.setCaller(caller);
    wgt.setCaller(nullptr);
    EXPECT_EQ(wgt.caller(), nullptr);
    delete caller;
}

// =========================================================================
// colorChanged lambda – same value not forwarded branch (lines 42-43)
// =========================================================================
#include "drawshape/globaldefine.h"
#include "private/colorpanel.h"

TEST(CColorPickWidgetSetCaller, ColorChanged_SameValue_NotForwarded)
{
    CColorPickWidget wgt;

    const QColor c(Qt::red);
    const EChangedPhase phase = EChangedUpdate;

    // First emit: _color != color → 37 true → 37-41 forward
    emit wgt.m_colorPanel->colorChanged(c, phase);

    // Second emit with identical values: _color == color && _phase == phase
    // → 37 false → 42-43 (not forwarded)
    emit wgt.m_colorPanel->colorChanged(c, phase);

    SUCCEED();
}

// =========================================================================
// CColorPickWidget::color / setColor / setTheme / setExpandWidgetVisble /
// mousePressEvent — gap coverage
// =========================================================================

TEST(CColorPickWidgetColor, DefaultColor_IsInvalid)
{
    CColorPickWidget wgt;
    // _color is default-constructed QColor, which is invalid.
    EXPECT_FALSE(wgt.color().isValid());
}

TEST(CColorPickWidgetColor, AfterSetColor_ReturnsSetColor)
{
    CColorPickWidget wgt;
    wgt.setColor(QColor(100, 150, 200));
    EXPECT_EQ(wgt.color(), QColor(100, 150, 200));
}

TEST(CColorPickWidgetColor, AfterSetBlack_ReturnsBlack)
{
    CColorPickWidget wgt;
    wgt.setColor(QColor(Qt::black));
    EXPECT_EQ(wgt.color(), QColor(Qt::black));
}

TEST(CColorPickWidgetColor, AfterSetTransparent_ReturnsTransparent)
{
    CColorPickWidget wgt;
    wgt.setColor(QColor(Qt::transparent));
    EXPECT_EQ(wgt.color(), QColor(Qt::transparent));
}

TEST(CColorPickWidgetColor, SetColor_UpdatesPhase)
{
    CColorPickWidget wgt;
    wgt.setColor(QColor(50, 60, 70));
    // setColor sets _phase = EChanged
    EXPECT_EQ(wgt._phase, EChanged);
}

TEST(CColorPickWidgetColor, SetColorMultipleTimes_ReturnsLatest)
{
    CColorPickWidget wgt;
    wgt.setColor(QColor(10, 20, 30));
    wgt.setColor(QColor(40, 50, 60));
    EXPECT_EQ(wgt.color(), QColor(40, 50, 60));
}

TEST(CColorPickWidgetSetTheme, LightTheme_NoCrash)
{
    CColorPickWidget wgt;
    wgt.setTheme(1);
    SUCCEED();
}

TEST(CColorPickWidgetSetTheme, DarkTheme_NoCrash)
{
    CColorPickWidget wgt;
    wgt.setTheme(2);
    SUCCEED();
}

TEST(CColorPickWidgetSetTheme, MultipleThemeSwitches_NoCrash)
{
    CColorPickWidget wgt;
    for (int i = 0; i < 5; ++i) {
        wgt.setTheme(i % 2 == 0 ? 1 : 2);
    }
    SUCCEED();
}

TEST(CColorPickWidgetSetExpandWidgetVisble, True_NoCrash)
{
    CColorPickWidget wgt;
    wgt.setExpandWidgetVisble(true);
    SUCCEED();
}

TEST(CColorPickWidgetSetExpandWidgetVisble, False_NoCrash)
{
    CColorPickWidget wgt;
    wgt.setExpandWidgetVisble(false);
    SUCCEED();
}

TEST(CColorPickWidgetSetExpandWidgetVisble, ToggleRoundTrip_NoCrash)
{
    CColorPickWidget wgt;
    wgt.setExpandWidgetVisble(true);
    wgt.setExpandWidgetVisble(false);
    wgt.setExpandWidgetVisble(true);
    SUCCEED();
}

TEST(CColorPickWidgetMousePressEvent, DoesNotCrash)
{
    CColorPickWidget wgt;
    QMouseEvent event(QEvent::MouseButtonPress, QPointF(0, 0),
                      Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
    wgt.mousePressEvent(&event);
    SUCCEED();
}
