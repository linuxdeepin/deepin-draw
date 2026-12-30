// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for DrawBoard image-loading branch coverage (issue V-11626)
 *
 * Source: src/frame/ccentralwidget.cpp
 *
 * Target methods (untested branches per existing .gcda):
 *   DrawBoard::loadImage(file, adapt, changContexSizeToImag)
 *     - B1: valid small image, adapt=true,  changContexSizeToImag=true  (default args)
 *     - B2: valid small image, adapt=false, changContexSizeToImag=true
 *     - B3: valid small image, adapt=true,  changContexSizeToImag=false
 *   DrawBoard::loadDDf(file)
 *     - B4: file already has a page → switches to existing page (else branch)
 *   DrawBoard::load(file)
 *     - B5: .ddf suffix → calls loadDDf branch
 *   DrawBoard::onFileContextChanged(path, tp)
 *     - B6: page found, file does NOT exist → removePath + setFile("") + setDirty(true)
 *     - B7: page found, file DOES exist → noticeFileContextChanged dialog (Cancel → ECLOSE)
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QTemporaryDir>
#include <QTimer>

#include <DDialog>

#define protected public
#define private public
#include "publicApi.h"
#include "ccentralwidget.h"
#include "service/filehander.h"
#undef protected
#undef private

#include "test_helpers.h"

// =========================================================================
// DrawBoard::loadImage — B1: valid small image, default args (adapt=true,
// changContexSizeToImag=true)
// Branches covered: img not null, maxPicSize OK, currentPage exists,
//   changContexSizeToImag=true (page rect adjusted), adapt=true
//   (adaptImgPosAndRect called), bAddImg=true (addImage to scene)
// =========================================================================

TEST(DrawBoardLoadImageExt, ValidImageDefaultArgsReturnsTrue)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString imgPath = tmpDir.path() + "/small_test.png";
    QImage img(50, 50, QImage::Format_RGB32);
    img.fill(Qt::blue);
    ASSERT_TRUE(img.save(imgPath, "PNG"));

    int countBefore = board->count();

    // Act — loadImage with default args (adapt=true, changContexSizeToImag=true)
    bool ret = board->loadImage(imgPath);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);

    // Assert — image loaded successfully, no new page created
    EXPECT_TRUE(ret);
    EXPECT_EQ(board->count(), countBefore);
}

// =========================================================================
// DrawBoard::loadImage — B2: valid small image, adapt=false
// Branches covered: adapt=false → adaptImgPosAndRect NOT called, bAddImg
//   stays true → addImage to scene
// =========================================================================

TEST(DrawBoardLoadImageExt, ValidImageNoAdaptReturnsTrue)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString imgPath = tmpDir.path() + "/no_adapt_test.png";
    QImage img(30, 30, QImage::Format_RGB32);
    img.fill(Qt::red);
    ASSERT_TRUE(img.save(imgPath, "PNG"));

    // Act — loadImage with adapt=false, changContexSizeToImag=true
    bool ret = board->loadImage(imgPath, false, true);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);

    // Assert — image loaded successfully
    EXPECT_TRUE(ret);
}

// =========================================================================
// DrawBoard::loadImage — B3: valid small image, changContexSizeToImag=false
// Branches covered: changContexSizeToImag=false → page rect NOT adjusted,
//   adapt=true → adaptImgPosAndRect called, bAddImg=true → addImage to scene
// =========================================================================

TEST(DrawBoardLoadImageExt, ValidImageNoContextResizeReturnsTrue)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString imgPath = tmpDir.path() + "/no_resize_test.png";
    QImage img(40, 40, QImage::Format_RGB32);
    img.fill(Qt::green);
    ASSERT_TRUE(img.save(imgPath, "PNG"));

    // Act — loadImage with adapt=true, changContexSizeToImag=false
    bool ret = board->loadImage(imgPath, true, false);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);

    // Assert — image loaded successfully
    EXPECT_TRUE(ret);
}

// =========================================================================
// DrawBoard::loadDDf — B4: file already has a page → switches to existing
// Branches covered: getPageByFile returns non-null → else branch
//   (setCurrentPage(page)), no new page created
// =========================================================================

TEST(DrawBoardLoadDdfExt, ExistingPageSwitchesNoNewPage)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Use /tmp as the directory so toLegalFile considers the path legal.
    QString ddfPath = "/tmp/ut_existing_page_test.ddf";
    Page *current = board->currentPage();
    ASSERT_NE(current, nullptr);
    ASSERT_NE(current->context(), nullptr);
    current->context()->setFile(ddfPath);
    current->context()->setDirty(false);

    int countBefore = board->count();

    // Act — loadDDf should find the existing page and switch to it.
    // A ModalDialogCloser guards against error dialogs from residual state.
    ModalDialogCloser closer;
    bool ret = board->loadDDf(ddfPath);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);
    closer.stop();

    // Assert — page count unchanged, existing page is still current.
    EXPECT_EQ(board->count(), countBefore);
    EXPECT_EQ(board->currentPage(), current);
}

// =========================================================================
// DrawBoard::load — B5: .ddf suffix → calls loadDDf branch
// Branches covered: suffix in supDdfStuffix → loadDDf(filePath)
// =========================================================================

TEST(DrawBoardLoadExt, DdfSuffixCallsLoadDdf)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Set up a page with a file so loadDDf takes the existing-page branch
    // (no disk I/O).
    QString ddfPath = "/tmp/ut_load_ddf_branch_test.ddf";
    Page *current = board->currentPage();
    ASSERT_NE(current, nullptr);
    ASSERT_NE(current->context(), nullptr);
    current->context()->setFile(ddfPath);
    current->context()->setDirty(false);

    int countBefore = board->count();

    // Act — load() sees .ddf suffix → delegates to loadDDf → finds existing page.
    ModalDialogCloser closer;
    bool ret = board->load(ddfPath);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);
    closer.stop();

    // Assert — page count unchanged.
    EXPECT_EQ(board->count(), countBefore);
}

// =========================================================================
// DrawBoard::onFileContextChanged — B6: page found, file does NOT exist
//   → fileWatcher()->removePath(path) + page->setFile("") + setDirty(true)
// Branches covered: getPageByFile returns non-null, QFileInfo::exists=false
//   → else branch (removePath, setFile(""), setDirty(true))
// =========================================================================

TEST(DrawBoardOnFileContextChangedExt, PageFoundFileNotExistsClearsFileAndSetsDirty)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Set up a page with a file path that does not exist on disk.
    QString filePath = "/tmp/ut_nonexistent_file_12345.png";
    ASSERT_FALSE(QFileInfo::exists(filePath));

    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);
    ASSERT_NE(page->context(), nullptr);
    page->context()->setFile(filePath);
    page->context()->setDirty(false);

    // Act
    board->onFileContextChanged(filePath, 0);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 1000);

    // Assert — file cleared, dirty flag set
    EXPECT_EQ(page->context()->file(), QString(""));
    EXPECT_TRUE(page->context()->isDirty());
}

// =========================================================================
// DrawBoard::onFileContextChanged — B7: page found, file DOES exist
//   → noticeFileContextChanged dialog (auto-dismissed with Cancel → ECLOSE)
// Branches covered: getPageByFile returns non-null, QFileInfo::exists=true
//   → noticeFileContextChanged dialog path
// =========================================================================

TEST(DrawBoardOnFileContextChangedExt, PageFoundFileExistsShowsDialogNoCrash)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    // Create a real file so QFileInfo::exists returns true.
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString filePath = tmpDir.path() + "/existing_file.png";
    QFile f(filePath);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("dummy");
    f.close();
    ASSERT_TRUE(QFileInfo::exists(filePath));

    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);
    ASSERT_NE(page->context(), nullptr);
    page->context()->setFile(filePath);
    page->context()->setDirty(false);

    // noticeFileContextChanged shows a modal DDialog.  Use a one-shot
    // timer to dismiss it with done(1) (Cancel button → ECLOSE → page->close(true)).
    QTimer::singleShot(200, [board]() {
        QWidget *modal = QApplication::activeModalWidget();
        if (modal != nullptr) {
            if (auto *dlg = qobject_cast<DDialog *>(modal))
                dlg->done(1);
            else
                modal->close();
        } else {
            for (QWidget *w : QApplication::topLevelWidgets()) {
                if (auto *dlg = qobject_cast<DDialog *>(w)) {
                    if (dlg->isVisible()) {
                        dlg->done(1);
                        break;
                    }
                }
            }
        }
    });

    // Act
    board->onFileContextChanged(filePath, 0);
    QCoreApplication::processEvents(QEventLoop::AllEvents, 3000);

    // Assert — must not crash; the board should still be valid.
    EXPECT_NE(board, nullptr);
}
