// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for ColorButton class
 *
 * Target methods (3):
 *   ColorButton(const QColor &, DWidget *) — constructor
 *   color()                                — returns the button's color
 *   paintEvent(QPaintEvent *)              — renders button with color
 *   ~ColorButton()                         — destructor
 *
 * Source file:
 *   src/frame/AttributesWidgets/private/colorpanel.cpp
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QColor>
#include <QImage>
#include <QPainter>
#include <QTest>

#define protected public
#define private public
#include "colorpanel.h"
#undef protected
#undef private

// =========================================================================
// ColorButton construction
// =========================================================================

TEST(ColorButtonTest, ConstructWithRedColor)
{
    ColorButton btn(QColor(255, 0, 0));
    EXPECT_EQ(btn.color(), QColor(255, 0, 0));
}

TEST(ColorButtonTest, ConstructWithTransparentWhite)
{
    QColor transparent(Qt::white);
    transparent.setAlpha(0);
    ColorButton btn(transparent);
    EXPECT_EQ(btn.color(), transparent);
}

TEST(ColorButtonTest, ConstructWithBlackColor)
{
    ColorButton btn(QColor(Qt::black));
    EXPECT_EQ(btn.color(), QColor(Qt::black));
}

TEST(ColorButtonTest, ConstructWithParent)
{
    QWidget parent;
    ColorButton *btn = new ColorButton(QColor(0, 255, 0), &parent);
    EXPECT_EQ(btn->parent(), &parent);
    delete btn;
}

TEST(ColorButtonTest, IsCheckable)
{
    ColorButton btn(QColor(100, 100, 100));
    EXPECT_TRUE(btn.isCheckable());
}

TEST(ColorButtonTest, DefaultFixedSize)
{
    ColorButton btn(QColor(50, 50, 50));
    EXPECT_EQ(btn.size(), QSize(34, 34));
}

// =========================================================================
// ColorButton::color
// =========================================================================

TEST(ColorButtonColorTest, ReturnsConstructedColor)
{
    QColor c(128, 64, 32);
    ColorButton btn(c);
    EXPECT_EQ(btn.color(), c);
}

TEST(ColorButtonColorTest, ColorIsImmutable)
{
    ColorButton btn(QColor(10, 20, 30));
    // color() always returns the original color
    EXPECT_EQ(btn.color(), QColor(10, 20, 30));
    // Calling again should still return the same color
    EXPECT_EQ(btn.color(), QColor(10, 20, 30));
}

// =========================================================================
// ColorButton::paintEvent
// =========================================================================

TEST(ColorButtonPaintEventTest, NormalColorDoesNotCrash)
{
    ColorButton btn(QColor(255, 0, 0));
    btn.resize(34, 34);
    QImage img(34, 34, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter painter(&img);
    btn.render(&painter);
    painter.end();
    SUCCEED();
}

TEST(ColorButtonPaintEventTest, TransparentColorDoesNotCrash)
{
    QColor transparent(Qt::white);
    transparent.setAlpha(0);
    ColorButton btn(transparent);
    btn.resize(34, 34);
    QImage img(34, 34, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter painter(&img);
    btn.render(&painter);
    painter.end();
    SUCCEED();
}

TEST(ColorButtonPaintEventTest, CheckedStateDoesNotCrash)
{
    ColorButton btn(QColor(0, 128, 255));
    btn.resize(34, 34);
    btn.setChecked(true);
    QImage img(34, 34, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter painter(&img);
    btn.render(&painter);
    painter.end();
    SUCCEED();
}

TEST(ColorButtonPaintEventTest, TransparentColorCheckedDoesNotCrash)
{
    QColor transparent(Qt::white);
    transparent.setAlpha(0);
    ColorButton btn(transparent);
    btn.resize(34, 34);
    btn.setChecked(true);
    QImage img(34, 34, QImage::Format_ARGB32);
    img.fill(Qt::white);
    QPainter painter(&img);
    btn.render(&painter);
    painter.end();
    SUCCEED();
}

// =========================================================================
// ColorButton destructor
// =========================================================================

TEST(ColorButtonDestructorTest, DestructorDoesNotCrash)
{
    ColorButton *btn = new ColorButton(QColor(200, 200, 200));
    delete btn;
    SUCCEED();
}

TEST(ColorButtonDestructorTest, DestructorAfterSetCheckedDoesNotCrash)
{
    ColorButton *btn = new ColorButton(QColor(200, 200, 200));
    btn->setChecked(true);
    delete btn;
    SUCCEED();
}
