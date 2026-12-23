// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for FileHander error-management behaviour and additional
 * checkFileWritable branches not yet covered.
 *
 * Source: src/service/filehander.cpp
 *
 * Target methods (tested indirectly through public API):
 *   FileHander_private::setError(int, const QString&)  — via checkFileWritable,
 *     checkFileExist, checkFileReadable false branches
 *   FileHander_private::unsetError()  — via loadImage/saveToDdf which call
 *     unsetError() at entry, verified by error-code transition
 *
 * Additional branches for:
 *   FileHander::checkFileWritable — read-only file (returns false, sets EUnWritableFile)
 *                                   non-writable directory (returns false, sets EUnWritableDir)
 *   FileHander::checkFileReadable — non-readable file (returns false, sets EUnReadableFile)
 *
 * The FileHander_private class is defined inside filehander.cpp (not in a
 * header), so d_pri() returns an incomplete type. setError / unsetError are
 * therefore tested through the public methods that call them.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QTemporaryFile>
#include <QTemporaryDir>
#include <QFileInfo>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <unistd.h>

#define protected public
#define private public
#include "filehander.h"
#include "sitemdata.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// setError behaviour — tested through checkFileWritable false branches
// ---------------------------------------------------------------------------

TEST(FileHanderSetErrorTest, CheckFileWritable_ReadOnlyFile_SetsEUnWritableFile)
{
    if (geteuid() == 0) {
        GTEST_SKIP() << "Root bypasses file permissions; skip on root.";
    }

    // Arrange
    FileHander handler;
    QTemporaryFile tmp;
    ASSERT_TRUE(tmp.open());
    tmp.write("data");
    tmp.close();
    QFile::setPermissions(tmp.fileName(), QFile::ReadOwner | QFile::ReadUser);

    // Act
    bool result = handler.checkFileWritable(tmp.fileName());

    // Assert — setError(EUnWritableFile, ...) was called internally
    EXPECT_FALSE(result);
    EXPECT_EQ(handler.lastError(), FileHander::EUnWritableFile);
    EXPECT_FALSE(handler.lastErrorDescribe().isEmpty());

    // Cleanup — restore permissions so QTemporaryFile can remove the file
    QFile::setPermissions(tmp.fileName(), QFile::ReadOwner | QFile::WriteOwner);
}

TEST(FileHanderSetErrorTest, CheckFileWritable_NonWritableDir_SetsEUnWritableDir)
{
    if (geteuid() == 0) {
        GTEST_SKIP() << "Root bypasses directory permissions; skip on root.";
    }

    // Arrange
    FileHander handler;
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString dirPath = tmpDir.path();
    QFile::setPermissions(dirPath, QFile::ReadOwner | QFile::ExeOwner);

    QString filePath = dirPath + QDir::separator() + "newfile.png";

    // Act
    bool result = handler.checkFileWritable(filePath);

    // Assert — setError(EUnWritableDir, ...) was called internally
    EXPECT_FALSE(result);
    EXPECT_EQ(handler.lastError(), FileHander::EUnWritableDir);
    EXPECT_FALSE(handler.lastErrorDescribe().isEmpty());

    // Cleanup
    QFile::setPermissions(dirPath, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
}

// ---------------------------------------------------------------------------
// setError behaviour — tested through checkFileExist and checkFileReadable
// ---------------------------------------------------------------------------

TEST(FileHanderSetErrorTest, CheckFileExist_NonExistentFile_SetsEFileNotExist)
{
    // Arrange
    FileHander handler;

    // Act
    bool result = handler.checkFileExist("/tmp/nonexistent_file_47832.png");

    // Assert — setError was called with EFileNotExist internally
    EXPECT_FALSE(result);
    EXPECT_EQ(handler.lastError(), FileHander::EFileNotExist);
    EXPECT_FALSE(handler.lastErrorDescribe().isEmpty());
}

TEST(FileHanderSetErrorTest, CheckFileReadable_NonExistentFile_SetsEUnReadableFile)
{
    // Arrange
    FileHander handler;

    // Act — checkFileReadable uses QFileInfo::isReadable(); a non-existent
    // file is not readable, so setError(EUnReadableFile, ...) is called
    bool result = handler.checkFileReadable("/tmp/nonexistent_file_91357.png");

    // Assert
    EXPECT_FALSE(result);
    EXPECT_EQ(handler.lastError(), FileHander::EUnReadableFile);
    EXPECT_FALSE(handler.lastErrorDescribe().isEmpty());
}

// ---------------------------------------------------------------------------
// setError overwrite — different errors produce different codes
// ---------------------------------------------------------------------------

TEST(FileHanderSetErrorTest, DifferentErrorsProduceDifferentCodes)
{
    if (geteuid() == 0) {
        GTEST_SKIP() << "Root bypasses file permissions; skip on root.";
    }

    // Arrange
    FileHander handler;

    // Act — trigger EFileNotExist first
    handler.checkFileExist("/tmp/nonexistent_a_11111.png");
    int firstError = handler.lastError();
    EXPECT_EQ(firstError, FileHander::EFileNotExist);

    // Act — trigger EUnWritableFile via a read-only file
    QTemporaryFile tmp;
    ASSERT_TRUE(tmp.open());
    tmp.close();
    QFile::setPermissions(tmp.fileName(), QFile::ReadOwner);

    handler.checkFileWritable(tmp.fileName());
    int secondError = handler.lastError();

    // Assert — the error code changed, proving setError overwrites the previous value
    EXPECT_EQ(secondError, FileHander::EUnWritableFile);
    EXPECT_NE(firstError, secondError);

    // Cleanup
    QFile::setPermissions(tmp.fileName(), QFile::ReadOwner | QFile::WriteOwner);
}

// ---------------------------------------------------------------------------
// unsetError behaviour — tested through loadImage which calls unsetError()
// at entry (line 786), then may set a different error via checkFileBeforeLoad
// ---------------------------------------------------------------------------

TEST(FileHanderUnsetErrorTest, LoadImage_ClearsPreviouslySetError)
{
    if (geteuid() == 0) {
        GTEST_SKIP() << "Root bypasses file permissions; skip on root.";
    }

    // Arrange — set an error via checkFileWritable on a read-only file
    FileHander handler;
    QTemporaryFile tmp;
    ASSERT_TRUE(tmp.open());
    tmp.close();
    QFile::setPermissions(tmp.fileName(), QFile::ReadOwner);

    handler.checkFileWritable(tmp.fileName());
    ASSERT_EQ(handler.lastError(), FileHander::EUnWritableFile);

    // Act — loadImage calls unsetError() at entry, then checkFileBeforeLoad
    // sets EFileNotExist for the empty path. The fact that lastError is
    // EFileNotExist (not EUnWritableFile) proves unsetError was called.
    handler.loadImage("");

    // Assert — error changed from EUnWritableFile to EFileNotExist
    EXPECT_EQ(handler.lastError(), FileHander::EFileNotExist);
    EXPECT_NE(handler.lastError(), FileHander::EUnWritableFile);

    // Cleanup
    QFile::setPermissions(tmp.fileName(), QFile::ReadOwner | QFile::WriteOwner);
}

TEST(FileHanderUnsetErrorTest, LoadImage_NoErrorAfterSuccessfulLoad)
{
    // Arrange — create a valid PNG file with .png extension (required by
    // checkFileBeforeLoad which validates the suffix against supPictureSuffix)
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString pngPath = tmpDir.path() + QDir::separator() + "test_load.png";
    QImage img(10, 10, QImage::Format_ARGB32);
    QPainter p(&img);
    p.fillRect(0, 0, 10, 10, Qt::red);
    p.end();
    ASSERT_TRUE(img.save(pngPath, "PNG"));

    // Arrange — pre-set an error
    FileHander handler;
    handler.checkFileExist("/tmp/nonexistent_preload_55555.png");
    ASSERT_EQ(handler.lastError(), FileHander::EFileNotExist);

    // Act — loadImage calls unsetError() at entry, then succeeds loading the PNG
    QImage result = handler.loadImage(pngPath);

    // Assert — image loaded successfully and error was cleared (unsetError)
    EXPECT_FALSE(result.isNull());
    EXPECT_EQ(handler.lastError(), FileHander::NoError);
    EXPECT_TRUE(handler.lastErrorDescribe().isEmpty());
}

// ---------------------------------------------------------------------------
// setError with empty error string — verify default parameter behaviour
// ---------------------------------------------------------------------------

TEST(FileHanderSetErrorTest, CheckFileExist_EmptyDescribeStillSetsErrorCode)
{
    // Arrange — checkFileExist sets both code and describe, but we verify
    // the describe is non-empty, proving setError works with a string argument
    FileHander handler;

    // Act
    handler.checkFileExist("/tmp/nonexistent_98765.png");

    // Assert
    EXPECT_EQ(handler.lastError(), FileHander::EFileNotExist);
    EXPECT_FALSE(handler.lastErrorDescribe().isEmpty());
    EXPECT_TRUE(handler.lastErrorDescribe().contains("exist", Qt::CaseInsensitive));
}
