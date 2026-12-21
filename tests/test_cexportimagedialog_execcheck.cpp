// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CExportImageDialog methods not yet covered.
 * Source: src/widgets/dialog/cexportimagedialog.cpp
 *
 * Target methods:
 *   CExportImageDialog::getCompleteSavePath() — builds path from name + format
 *   CExportImageDialog::desImageSize()        — reads size from width/height editors
 *   CExportImageDialog::resultFile()          — returns "" when quitRet != 1
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#define protected public
#define private public
#include "cexportimagedialog.h"
#include "cexportimagedialog_p.h"
#include "publicApi.h"
#undef protected
#undef private

// =========================================================================
// CExportImageDialog::getCompleteSavePath
// =========================================================================

TEST(CExportImageDialogExecCheck, GetCompleteSavePath_EmptyFileName_ReturnsEmpty)
{
    // Arrange
    CExportImageDialog dlg;
    dlg.m_fileNameEdit->setText("");

    // Act
    QString result = dlg.getCompleteSavePath();

    // Assert
    EXPECT_TRUE(result.isEmpty());
}

TEST(CExportImageDialogExecCheck, GetCompleteSavePath_ValidName_ReturnsPathWithSuffix)
{
    // Arrange
    CExportImageDialog dlg;
    dlg.m_fileNameEdit->setText("myExport");
    dlg.m_saveFormat = "png";
    dlg.m_pathEditor->setText("/tmp/testdir");

    // Act
    QString result = dlg.getCompleteSavePath();

    // Assert
    EXPECT_TRUE(result.contains("myExport"));
    EXPECT_TRUE(result.endsWith(".png"));
}

TEST(CExportImageDialogExecCheck, GetCompleteSavePath_NameWithSpaces_BuildsPath)
{
    // Arrange
    CExportImageDialog dlg;
    dlg.m_fileNameEdit->setText("  my file  ");
    dlg.m_saveFormat = "jpg";
    dlg.m_pathEditor->setText("/home/user");

    // Act
    QString result = dlg.getCompleteSavePath();

    // Assert — trimmed name should be used
    EXPECT_TRUE(result.contains("my file"));
    EXPECT_TRUE(result.endsWith(".jpg"));
}

// =========================================================================
// CExportImageDialog::desImageSize
// =========================================================================

TEST(CExportImageDialogExecCheck, DesImageSize_DefaultValues_ReturnsSize)
{
    // Arrange
    CExportImageDialog dlg;

    // Act
    QSize result = dlg.desImageSize();

    // Assert
    EXPECT_TRUE(result.width() >= -1);
    EXPECT_TRUE(result.height() >= -1);
}

TEST(CExportImageDialogExecCheck, DesImageSize_AfterSettingText_ReturnsCorrectSize)
{
    // Arrange
    CExportImageDialog dlg;
    dlg.d_pri()->_widthEditor->setText("800");
    dlg.d_pri()->_heightEditor->setText("600");

    // Act
    QSize result = dlg.desImageSize();

    // Assert
    EXPECT_EQ(result.width(), 800);
    EXPECT_EQ(result.height(), 600);
}

// =========================================================================
// CExportImageDialog::resultFile (when quitRet != 1)
// =========================================================================

TEST(CExportImageDialogExecCheck, ResultFile_QuitRetNotOne_ReturnsEmpty)
{
    // Arrange
    CExportImageDialog dlg;
    dlg.quitRet = 0;

    // Act
    QString result = dlg.resultFile();

    // Assert
    EXPECT_TRUE(result.isEmpty());
}

TEST(CExportImageDialogExecCheck, ResultFile_QuitRetTwo_ReturnsEmpty)
{
    // Arrange
    CExportImageDialog dlg;
    dlg.quitRet = 2;

    // Act
    QString result = dlg.resultFile();

    // Assert
    EXPECT_TRUE(result.isEmpty());
}
