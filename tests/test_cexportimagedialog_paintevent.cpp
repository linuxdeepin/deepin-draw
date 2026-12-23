// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for PathActiveButton::paintEvent and additional
 * CExportImageDialog methods not yet covered.
 *
 * Source: src/widgets/dialog/cexportimagedialog.cpp
 *
 * Target methods:
 *   PathActiveButton::paintEvent(QPaintEvent*)
 *   CExportImageDialog::getImageType()
 *   CExportImageDialog::getImageFormate()
 *   CExportImageDialog::getQuality()
 *
 * PathActiveButton::paintEvent draws three dots on the button — the
 * existing test suite has no test that exercises this paint path.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QPaintEvent>
#include <QImage>
#include <QPainter>
#include <QVariant>

#define protected public
#define private public
#include "cexportimagedialog.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// PathActiveButton::paintEvent
// ---------------------------------------------------------------------------

TEST(PathActiveButtonPaintEventTest, PaintEventDoesNotCrashWithDefaultSize)
{
    // Arrange
    PathActiveButton btn;
    btn.resize(40, 40);

    // Act — trigger paintEvent by calling repaint
    btn.repaint();

    // Assert — the button should have painted without crashing
    EXPECT_EQ(btn.width(), 40);
    EXPECT_EQ(btn.height(), 40);
}

TEST(PathActiveButtonPaintEventTest, PaintEventRendersOnImage)
{
    // Arrange — render the button onto a QImage to verify paint path
    PathActiveButton btn;
    btn.resize(32, 32);
    QImage img(32, 32, QImage::Format_ARGB32);
    img.fill(Qt::transparent);

    // Act
    QPainter painter(&img);
    btn.render(&painter);
    painter.end();

    // Assert — the image should have non-transparent pixels (the dots)
    bool hasDrawnPixels = false;
    for (int y = 0; y < img.height() && !hasDrawnPixels; ++y) {
        for (int x = 0; x < img.width(); ++x) {
            if (qAlpha(img.pixel(x, y)) > 0) {
                hasDrawnPixels = true;
                break;
            }
        }
    }
    EXPECT_TRUE(hasDrawnPixels);
}

TEST(PathActiveButtonPaintEventTest, PaintEventWithSmallSizeDoesNotCrash)
{
    // Arrange
    PathActiveButton btn;
    btn.resize(1, 1);

    // Act
    QPaintEvent event(QRect(0, 0, 1, 1));
    btn.paintEvent(&event);

    // Assert
    EXPECT_EQ(btn.width(), 1);
    EXPECT_EQ(btn.height(), 1);
}

// ---------------------------------------------------------------------------
// CExportImageDialog::getImageType / getImageFormate / getQuality
// (verify default state after construction)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogGettersTest, GetImageTypeReturnsValidDefault)
{
    // Arrange
    CExportImageDialog dlg;

    // Act
    int type = dlg.getImageType();

    // Assert — default type should be a valid ESaveFormat enum value (0-4)
    EXPECT_GE(type, 0);
    EXPECT_LE(type, 4);
}

TEST(CExportImageDialogGettersTest, GetImageFormateIsEmptyBeforeExec)
{
    // Arrange
    CExportImageDialog dlg;

    // Act
    QString format = dlg.getImageFormate();

    // Assert — m_saveFormat is only set after exec() calls slotOnFormatChange;
    // before that it defaults to an empty string.
    EXPECT_TRUE(format.isEmpty());
}

TEST(CExportImageDialogGettersTest, GetQualityReflectsSlotOnQualityChanged)
{
    // Arrange
    CExportImageDialog dlg;

    // Act — simulate the quality slider change (private slot, accessible
    // via #define private public)
    dlg.slotOnQualityChanged(75);

    // Assert — getQuality returns the value set by slotOnQualityChanged
    EXPECT_EQ(dlg.getQuality(), 75);
}

TEST(CExportImageDialogGettersTest, GetQualityAtBoundaryMax)
{
    // Arrange
    CExportImageDialog dlg;

    // Act
    dlg.slotOnQualityChanged(100);

    // Assert
    EXPECT_EQ(dlg.getQuality(), 100);
}
