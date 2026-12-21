// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for TabBarWgt::key and FileSelectDialog helper methods.
 * Source: src/frame/cmultiptabbarwidget.cpp
 *
 * Target methods:
 *   TabBarWgt::key(int index)                    — returns tabData(index).toString()
 *   FileSelectDialog::borad()                    — returns qobject_cast<DrawBoard*>(parent())
 *   FileSelectDialog::extractSuffix(QString)      — parses filter string for suffix
 *   FileSelectDialog::checkAndBuildPath(QString)  — appends suffix if missing
 *   FileSelectDialog::resultFile()               — returns _resultFile (empty before exec)
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#define protected public
#define private public
#include "cmultiptabbarwidget.h"
#include "publicApi.h"
#undef protected
#undef private

// =========================================================================
// TabBarWgt::key
// =========================================================================

static TabBarWgt *createTabBarWgtForTests()
{
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    return new TabBarWgt(board);
}

TEST(TabBarWgtKeyFuncs, Key_ValidIndex_ReturnsTabData)
{
    // Arrange
    auto w = createTabBarWgtForTests();
    w->addTab("Page1");
    w->setTabData(0, "myKey123");

    // Act
    QString result = w->key(0);

    // Assert
    EXPECT_EQ(result, QString("myKey123"));
    delete w;
}

TEST(TabBarWgtKeyFuncs, Key_InvalidIndex_ReturnsEmptyString)
{
    // Arrange
    auto w = createTabBarWgtForTests();
    w->addTab("Page1");
    w->setTabData(0, "key0");

    // Act
    QString result = w->key(999);

    // Assert
    EXPECT_TRUE(result.isEmpty());
    delete w;
}

TEST(TabBarWgtKeyFuncs, Key_MultipleTabs_ReturnsCorrectData)
{
    // Arrange
    auto w = createTabBarWgtForTests();
    w->addTab("A");
    w->setTabData(0, "keyA");
    w->addTab("B");
    w->setTabData(1, "keyB");
    w->addTab("C");
    w->setTabData(2, "keyC");

    // Act
    QString key0 = w->key(0);
    QString key1 = w->key(1);
    QString key2 = w->key(2);

    // Assert
    EXPECT_EQ(key0, QString("keyA"));
    EXPECT_EQ(key1, QString("keyB"));
    EXPECT_EQ(key2, QString("keyC"));
    delete w;
}

// =========================================================================
// FileSelectDialog::extractSuffix
// =========================================================================

TEST(FileSelectDialogKeyFuncs, ExtractSuffix_PngFilter_ReturnsPng)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);

    // Act
    QString result = dlg.extractSuffix("PNG(*.png)");

    // Assert
    EXPECT_EQ(result, QString("png"));
}

TEST(FileSelectDialogKeyFuncs, ExtractSuffix_DdfFilter_ReturnsDdf)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);

    // Act
    QString result = dlg.extractSuffix("DDF Drawings(*.ddf)");

    // Assert
    EXPECT_EQ(result, QString("ddf"));
}

TEST(FileSelectDialogKeyFuncs, ExtractSuffix_NoParenthesis_ReturnsEmpty)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);

    // Act
    QString result = dlg.extractSuffix("No filter here");

    // Assert
    EXPECT_TRUE(result.isEmpty());
}

TEST(FileSelectDialogKeyFuncs, ExtractSuffix_MultipleSuffixes_ReturnsFirst)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);

    // Act
    QString result = dlg.extractSuffix("JPEG(*.jpeg *.jpg)");

    // Assert
    EXPECT_EQ(result, QString("jpeg"));
}

TEST(FileSelectDialogKeyFuncs, ExtractSuffix_EmptyFilter_ReturnsEmpty)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);

    // Act
    QString result = dlg.extractSuffix("");

    // Assert
    EXPECT_TRUE(result.isEmpty());
}

// =========================================================================
// FileSelectDialog::checkAndBuildPath
// =========================================================================

TEST(FileSelectDialogKeyFuncs, CheckAndBuildPath_PathWithSuffix_ReturnsUnchanged)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);
    QString input = "/tmp/test/file.png";

    // Act
    QString result = dlg.checkAndBuildPath(input);

    // Assert
    EXPECT_EQ(result, input);
}

TEST(FileSelectDialogKeyFuncs, CheckAndBuildPath_PathWithoutSuffix_NoFilter_ReturnsUnchanged)
{
    // Arrange — no name filter set, so extractSuffix returns empty
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);
    QString input = "/tmp/test/file_no_suffix";

    // Act
    QString result = dlg.checkAndBuildPath(input);

    // Assert — without a filter, no suffix is appended
    EXPECT_EQ(result, input);
    EXPECT_FALSE(result.contains("."));
}

// =========================================================================
// FileSelectDialog::resultFile
// =========================================================================

TEST(FileSelectDialogKeyFuncs, ResultFile_BeforeExec_ReturnsEmpty)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);

    // Act
    QString result = dlg.resultFile();

    // Assert
    EXPECT_TRUE(result.isEmpty());
}

// =========================================================================
// FileSelectDialog::borad
// =========================================================================

TEST(FileSelectDialogKeyFuncs, Borad_ReturnsParentDrawBoard)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    DrawBoard *board = mw->drawBoard();
    FileSelectDialog dlg(board);

    // Act
    DrawBoard *result = dlg.borad();

    // Assert
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result, board);
}
