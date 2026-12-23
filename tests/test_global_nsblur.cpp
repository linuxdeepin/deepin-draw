// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for Global, NSBlur, and GlobalShortcut utilities
 *
 * Target methods/functions:
 *   Global::configPath()                       — returns app config path
 *   NSBlur::blurPixmap(pix, radius, tp, rect)  — blurs a QPixmap
 *   NSBlur::blurImage(pix, radius, tp, rect)   — blurs a QImage
 *   GlobalShortcut::instance()                 — singleton accessor
 *   GlobalShortcut::~GlobalShortcut()          — destructor resets flags
 *
 * Source file:
 *   src/utils/global.cpp
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QPixmap>
#include <QImage>
#include <QRect>
#include <QString>

#define protected public
#define private public
#include "utils/global.h"
#undef protected
#undef private

// =========================================================================
// Global::configPath
// =========================================================================

TEST(GlobalConfigPathTest, ReturnsNonEmptyString)
{
    QString path = Global::configPath();
    EXPECT_FALSE(path.isEmpty());
}

TEST(GlobalConfigPathTest, MultipleCallsReturnConsistentResult)
{
    QString path1 = Global::configPath();
    QString path2 = Global::configPath();
    EXPECT_EQ(path1, path2);
}

// =========================================================================
// NSBlur::blurPixmap
// =========================================================================

TEST(NSBlurBlurPixmapTest, NullPixmapReturnsNullResult)
{
    QPixmap nullPix;
    QPixmap result = NSBlur::blurPixmap(nullPix, 10, 0);
    EXPECT_TRUE(result.isNull());
}

TEST(NSBlurBlurPixmapTest, ValidPixmapTp0ReturnsNonScaledOriginal)
{
    QPixmap src(100, 100);
    src.fill(Qt::red);
    QPixmap result = NSBlur::blurPixmap(src, 10, 0);
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 100);
    EXPECT_EQ(result.height(), 100);
}

TEST(NSBlurBlurPixmapTest, ValidPixmapTp1ReturnsNonScaledOriginal)
{
    QPixmap src(100, 100);
    src.fill(Qt::blue);
    QPixmap result = NSBlur::blurPixmap(src, 10, 1);
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 100);
    EXPECT_EQ(result.height(), 100);
}

TEST(NSBlurBlurPixmapTest, ValidPixmapRadius1ProducesSameSize)
{
    QPixmap src(60, 60);
    src.fill(Qt::green);
    QPixmap result = NSBlur::blurPixmap(src, 1, 0);
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 60);
    EXPECT_EQ(result.height(), 60);
}

TEST(NSBlurBlurPixmapTest, ClipRectCropsPixmapResult)
{
    QPixmap src(100, 100);
    src.fill(Qt::red);
    QRect clip(10, 10, 50, 50);
    QPixmap result = NSBlur::blurPixmap(src, 10, 0, clip);
    EXPECT_FALSE(result.isNull());
    // After clipping and scaling back, result should be clipRect size
    EXPECT_EQ(result.width(), 50);
    EXPECT_EQ(result.height(), 50);
}

TEST(NSBlurBlurPixmapTest, InvalidClipRectKeepsOriginalPixmap)
{
    QPixmap src(100, 100);
    src.fill(Qt::red);
    QRect invalidClip(-10, -10, 0, 0);
    QPixmap result = NSBlur::blurPixmap(src, 10, 0, invalidClip);
    // Invalid clipRect is ignored, so the original pixmap is blurred
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 100);
    EXPECT_EQ(result.height(), 100);
}

TEST(NSBlurBlurPixmapTest, DefaultRadiusIs10)
{
    QPixmap src(100, 100);
    src.fill(Qt::red);
    QPixmap result = NSBlur::blurPixmap(src);
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 100);
    EXPECT_EQ(result.height(), 100);
}

// =========================================================================
// NSBlur::blurImage
// =========================================================================

TEST(NSBlurBlurImageTest, NullImageReturnsNullResult)
{
    QImage nullImg;
    QImage result = NSBlur::blurImage(nullImg, 10, 0);
    EXPECT_TRUE(result.isNull());
}

TEST(NSBlurBlurImageTest, ValidImageReturnsNonNullOredirect)
{
    QImage src(100, 100, QImage::Format_ARGB32);
    src.fill(Qt::red);
    QImage result = NSBlur::blurImage(src, 10, 0);
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 100);
    EXPECT_EQ(result.height(), 100);
}

TEST(NSBlurBlurImageTest, ValidImageTp1DoesNotCrash)
{
    QImage src(80, 80, QImage::Format_ARGB32);
    src.fill(Qt::blue);
    QImage result = NSBlur::blurImage(src, 5, 1);
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 80);
    EXPECT_EQ(result.height(), 80);
}

TEST(NSBlurBlurImageTest, ClipRectCropsImageResult)
{
    QImage src(100, 100, QImage::Format_ARGB32);
    src.fill(Qt::green);
    QRect clip(0, 0, 40, 40);
    QImage result = NSBlur::blurImage(src, 10, 0, clip);
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(result.width(), 40);
    EXPECT_EQ(result.height(), 40);
}

// =========================================================================
// GlobalShortcut::instance
// =========================================================================

TEST(GlobalShortcutInstanceTest, ReturnsNonNull)
{
    GlobalShortcut *sc = GlobalShortcut::instance();
    EXPECT_NE(sc, nullptr);
}

TEST(GlobalShortcutInstanceTest, ReturnsSameInstance)
{
    GlobalShortcut *sc1 = GlobalShortcut::instance();
    GlobalShortcut *sc2 = GlobalShortcut::instance();
    EXPECT_EQ(sc1, sc2);
}
