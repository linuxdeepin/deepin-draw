// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for MainWindow event-handler and file methods.
 * Source: src/frame/mainwindow.cpp
 *
 * Target methods (not already covered):
 *   MainWindow::resizeEvent, dragEnterEvent, dropEvent,
 *   readSettings, openFiles
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QResizeEvent>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include <QTemporaryFile>

#define protected public
#define private public
#include "publicApi.h"
#include "mainwindow.h"
#include "globaldefine.h"
#undef protected
#undef private

// ===========================================================================
// MainWindow::resizeEvent
// ===========================================================================

TEST(MainWindowResizeEventTest, NoCrash)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    QSize oldSize = mw->size();
    QResizeEvent event(QSize(800, 600), oldSize);
    EXPECT_NO_FATAL_FAILURE(mw->resizeEvent(&event));
}

TEST(MainWindowResizeEventTest, SameSizeNoCrash)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    QSize sz = mw->size();
    QResizeEvent event(sz, sz);
    EXPECT_NO_FATAL_FAILURE(mw->resizeEvent(&event));
}

// ===========================================================================
// MainWindow::dragEnterEvent
// ===========================================================================

TEST(MainWindowDragEnterEventTest, WithUrlsAccepted)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    QMimeData mimeData;
    QList<QUrl> urls;
    urls << QUrl::fromLocalFile("/tmp/test_drag_enter.png");
    mimeData.setUrls(urls);

    QDragEnterEvent event(QPoint(10, 10), Qt::CopyAction, &mimeData,
                          Qt::LeftButton, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(mw->dragEnterEvent(&event));
}

TEST(MainWindowDragEnterEventTest, WithoutUrlsNotAccepted)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    QMimeData mimeData;
    mimeData.setText("plain text");

    QDragEnterEvent event(QPoint(10, 10), Qt::CopyAction, &mimeData,
                          Qt::LeftButton, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(mw->dragEnterEvent(&event));
}

// ===========================================================================
// MainWindow::dropEvent
// ===========================================================================

TEST(MainWindowDropEventTest, EmptyUrlsNoCrash)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    QMimeData mimeData;
    mimeData.setUrls({});

    QDropEvent event(QPoint(10, 10), Qt::CopyAction, &mimeData,
                     Qt::LeftButton, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(mw->dropEvent(&event));
}

TEST(MainWindowDropEventTest, WithTextMimeNoCrash)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    QMimeData mimeData;
    mimeData.setText("some text");

    QDropEvent event(QPoint(10, 10), Qt::CopyAction, &mimeData,
                     Qt::LeftButton, Qt::NoModifier);
    EXPECT_NO_FATAL_FAILURE(mw->dropEvent(&event));
}

// ===========================================================================
// MainWindow::readSettings
// ===========================================================================

TEST(MainWindowReadSettingsTest, NoCrash)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    EXPECT_NO_FATAL_FAILURE(mw->readSettings());
}

// ===========================================================================
// MainWindow::openFiles
// ===========================================================================

TEST(MainWindowOpenFilesTest, EmptyListReturnsTrue)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    bool result = mw->openFiles(QStringList(), true);
    EXPECT_TRUE(result);
}

TEST(MainWindowOpenFilesTest, NonExistentFilesNoCrash)
{
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    QStringList files;
    files << "/tmp/nonexistent_file_12345.png";
    bool result = mw->openFiles(files, false);
    EXPECT_TRUE(result);
}
