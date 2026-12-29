// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Extended unit tests for Application methods (V-9047)
 *
 * Target methods:
 *   - Application::isFileNameLegal(const QString&, int*) — all branches
 *   - Application::execPicturesLimit(int) — < 30 no dialog
 *   - Application::waitShowThenLoad(QStringList()) — empty paths adds page
 *
 * Source: src/application.cpp
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QDir>
#include <QString>
#include <QStringList>

#define protected public
#define private public
#include "application.h"
#include "mainwindow.h"
#include "ccentralwidget.h"
#include "publicApi.h"
#undef protected
#undef private

// =========================================================================
// Application::isFileNameLegal — full branch matrix
// =========================================================================

TEST(IsFileNameLegalExt, EmptyPathReturnsFalseAndSetsErrorZero)
{
    int outError = -1;
    EXPECT_FALSE(drawApp->isFileNameLegal("", &outError));
    EXPECT_EQ(outError, 0);
}

TEST(IsFileNameLegalExt, EmptyPathWithNullErrorPointer)
{
    // outErrorReson == nullptr must not crash.
    EXPECT_FALSE(drawApp->isFileNameLegal("", nullptr));
}

TEST(IsFileNameLegalExt, IllegalCharsReturnsFalseAndSetsErrorOne)
{
    int outError = -1;
    // Each illegal character individually
    EXPECT_FALSE(drawApp->isFileNameLegal("file:name.txt", &outError));
    EXPECT_EQ(outError, 1);

    EXPECT_FALSE(drawApp->isFileNameLegal("file*name.txt", &outError));
    EXPECT_EQ(outError, 1);

    EXPECT_FALSE(drawApp->isFileNameLegal("file?name.txt", &outError));
    EXPECT_EQ(outError, 1);

    EXPECT_FALSE(drawApp->isFileNameLegal("file\"name.txt", &outError));
    EXPECT_EQ(outError, 1);

    EXPECT_FALSE(drawApp->isFileNameLegal("file<name.txt", &outError));
    EXPECT_EQ(outError, 1);

    EXPECT_FALSE(drawApp->isFileNameLegal("file>name.txt", &outError));
    EXPECT_EQ(outError, 1);

    EXPECT_FALSE(drawApp->isFileNameLegal("file|name.txt", &outError));
    EXPECT_EQ(outError, 1);
}

TEST(IsFileNameLegalExt, IllegalCharsWithNullErrorPointer)
{
    EXPECT_FALSE(drawApp->isFileNameLegal("bad:file", nullptr));
    EXPECT_FALSE(drawApp->isFileNameLegal("bad*file", nullptr));
}

TEST(IsFileNameLegalExt, NonExistentDirectoryReturnsFalseAndSetsErrorTwo)
{
    int outError = -1;
    // The directory portion does not exist on disk.
    QString path = "/nonexistent_dir_12345/sub/file.txt";
    EXPECT_FALSE(drawApp->isFileNameLegal(path, &outError));
    EXPECT_EQ(outError, 2);
}

TEST(IsFileNameLegalExt, ExistingDirectoryValidFileReturnsTrue)
{
    int outError = -1;
    // Use the current directory which always exists.
    QString path = QDir::currentPath() + "/test_legal_file.txt";
    EXPECT_TRUE(drawApp->isFileNameLegal(path, &outError));
    // outError should NOT be set for a valid path (no assignment in success path).
}

TEST(IsFileNameLegalExt, PathEndingWithSlashReturnsFalse)
{
    int outError = -1;
    QString path = QDir::currentPath() + "/";
    EXPECT_FALSE(drawApp->isFileNameLegal(path, &outError));
}

TEST(IsFileNameLegalExt, PathEndingWithBackslashReturnsFalse)
{
    int outError = -1;
    // Use a Windows-style path ending with backslash; directory must exist.
    QString dir = QDir::currentPath();
    QString path = dir + "\\";
    EXPECT_FALSE(drawApp->isFileNameLegal(path, &outError));
}

// =========================================================================
// Application::execPicturesLimit — < 30 no dialog, returns 0
// =========================================================================

TEST(ExecPicturesLimitExt, EmptySceneCountBelowLimitReturnsZero)
{
    // With no items in the scene, exitPicNum stays 0.
    // count < 30 so the dialog is not shown and ret == 0.
    createNewViewByShortcutKey();
    int result = drawApp->execPicturesLimit(5);
    EXPECT_EQ(result, 0);
}

TEST(ExecPicturesLimitExt, ZeroCountReturnsZero)
{
    createNewViewByShortcutKey();
    int result = drawApp->execPicturesLimit(0);
    EXPECT_EQ(result, 0);
}

TEST(ExecPicturesLimitExt, CountAtLimitBoundaryReturnsZero)
{
    // 0 + 30 == 30, not > 30, so no dialog.
    createNewViewByShortcutKey();
    int result = drawApp->execPicturesLimit(30);
    EXPECT_EQ(result, 0);
}

// =========================================================================
// Application::waitShowThenLoad — empty paths adds blank page
// =========================================================================

TEST(WaitShowThenLoadExt, EmptyPathsAddsBlankPage)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    int countBefore = board->count();

    drawApp->waitShowThenLoad(QStringList());

    // The empty-paths branch calls drawBoard()->addPage("") synchronously.
    EXPECT_EQ(board->count(), countBefore + 1);
}

// =========================================================================
// Application::isWaylandPlatform — check actual return value
// =========================================================================

TEST(ApplicationIsWaylandPlatformExt, ReturnsConsistentBool)
{
    // Arrange & Act
    bool result = Application::isWaylandPlatform();

    // Assert — the return value should be deterministic for the test env;
    // in offscreen/headless it should be false
    EXPECT_FALSE(result);
}

// =========================================================================
// Application::isTabletSystemEnvir — always returns false in current impl
// =========================================================================

TEST(ApplicationIsTabletSystemEnvirExt, ReturnsFalse)
{
    // Arrange & Act
    bool result = Application::isTabletSystemEnvir();

    // Assert — current implementation always returns false
    EXPECT_FALSE(result);
}

// =========================================================================
// Application::setWidgetAccesibleName — sets object name
// =========================================================================

TEST(ApplicationSetWidgetAccesibleNameExt, SetsObjectNameOnValidWidget)
{
    // Arrange
    QWidget w;

    // Act
    drawApp->setWidgetAccesibleName(&w, "TestWidgetName");

    // Assert
    EXPECT_EQ(w.objectName().toStdString(), "TestWidgetName");
}

TEST(ApplicationSetWidgetAccesibleNameExt, NullWidgetIsNoOp)
{
    // Act — should not crash
    drawApp->setWidgetAccesibleName(nullptr, "TestWidgetName");

    // Assert
    SUCCEED();
}

// =========================================================================
// Application::setWidgetAllPosterityNoFocus — null guard and recursion
// =========================================================================

TEST(ApplicationSetWidgetAllPosterityNoFocusExt, NullWidgetIsNoOp)
{
    // Act — should not crash
    drawApp->setWidgetAllPosterityNoFocus(nullptr);

    // Assert
    SUCCEED();
}

TEST(ApplicationSetWidgetAllPosterityNoFocusExt, SetsNoFocusOnChildWidgets)
{
    // Arrange
    QWidget parent;
    QWidget *child1 = new QWidget(&parent);
    QWidget *child2 = new QWidget(&parent);
    child1->setFocusPolicy(Qt::StrongFocus);
    child2->setFocusPolicy(Qt::ClickFocus);

    // Act
    drawApp->setWidgetAllPosterityNoFocus(&parent);

    // Assert — all descendant widgets should have NoFocus
    EXPECT_EQ(child1->focusPolicy(), Qt::NoFocus);
    EXPECT_EQ(child2->focusPolicy(), Qt::NoFocus);
}

// =========================================================================
// Application::maxPicSize — returns a valid size
// =========================================================================

TEST(ApplicationMaxPicSizeExt, ReturnsPositiveSize)
{
    // Act
    QSize size = drawApp->maxPicSize();

    // Assert
    EXPECT_TRUE(size.width() > 0);
    EXPECT_TRUE(size.height() > 0);
}

// =========================================================================
// Application::defaultFileDialogPath / setDefaultFileDialogPath — round-trip
// =========================================================================

TEST(ApplicationFileDialogPathExt, RoundTrip)
{
    // Arrange
    QString original = drawApp->defaultFileDialogPath();
    // defaultFileDialogPath() returns the stored path only when it exists on
    // disk; otherwise it falls back to Pictures/Draw. Use an existing dir.
    const QString existingDir = QDir::tempPath();

    // Act
    drawApp->setDefaultFileDialogPath(existingDir);
    QString result = drawApp->defaultFileDialogPath();

    // Assert
    EXPECT_EQ(result.toStdString(), existingDir.toStdString());

    // Cleanup
    drawApp->setDefaultFileDialogPath(original);
}

// =========================================================================
// Application::defaultFileDialogNameFilter / setDefaultFileDialogNameFilter
// =========================================================================

TEST(ApplicationFileDialogNameFilterExt, RoundTrip)
{
    // Arrange
    QString original = drawApp->defaultFileDialogNameFilter();

    // Act
    drawApp->setDefaultFileDialogNameFilter("Test Filter (*.test)");
    QString result = drawApp->defaultFileDialogNameFilter();

    // Assert
    EXPECT_EQ(result.toStdString(), "Test Filter (*.test)");

    // Cleanup
    drawApp->setDefaultFileDialogNameFilter(original);
}

// =========================================================================
// Application::readableFormats / writableFormats — non-empty
// =========================================================================

TEST(ApplicationFormatsExt, ReadableFormatsNonEmpty)
{
    QStringList formats = drawApp->readableFormats();
    EXPECT_FALSE(formats.isEmpty());
}

TEST(ApplicationFormatsExt, WritableFormatsNonEmpty)
{
    QStringList formats = drawApp->writableFormats();
    EXPECT_FALSE(formats.isEmpty());
}
