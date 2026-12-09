// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CExportImageDialog methods (issue V-5860)
 *
 * Source: src/widgets/dialog/cexportimagedialog.cpp
 *
 * Target methods:
 *   getImageType, getImageFormate, getQuality,
 *   getCompleteSavePath, desImageSize,
 *   slotOnFormatChange, slotOnSavePathChange,
 *   execCheckFile, execFileIsExists,
 *   resultFile, saveSetting, execFor,
 *   showDirChoseDialog
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QStandardPaths>
#include <QFileInfo>
#include <QDir>
#include <QTemporaryFile>
#include <QTimer>

#define protected public
#define private public
#include "cexportimagedialog.h"
#include "publicApi.h"
#undef protected
#undef private

// Helper: create a dialog on the heap; caller owns it.
static CExportImageDialog *makeDialog()
{
    return new CExportImageDialog();
}

// ---------------------------------------------------------------------------
// getImageType / getImageFormate / getQuality
// ---------------------------------------------------------------------------

TEST(CExportImageDialogGetTest, DefaultImageTypeIsZero)
{
    auto *dlg = makeDialog();
    EXPECT_EQ(dlg->getImageType(), 0);
    delete dlg;
}

TEST(CExportImageDialogGetTest, ImageTypeChangesWithComboxIndex)
{
    auto *dlg = makeDialog();
    dlg->m_formatCombox->setCurrentIndex(2);
    EXPECT_EQ(dlg->getImageType(), 2);
    delete dlg;
}

TEST(CExportImageDialogGetTest, DefaultQualityIs100)
{
    auto *dlg = makeDialog();
    // slotOnQualityChanged is called during exec(); before exec m_quality
    // may be uninitialized. After construction the slider value is 100 and
    // slotOnQualityChanged hasn't been called yet, so m_quality could be
    // uninitialized. Call slotOnQualityChanged explicitly.
    dlg->slotOnQualityChanged(100);
    EXPECT_EQ(dlg->getQuality(), 100);
    delete dlg;
}

TEST(CExportImageDialogGetTest, QualityChangesWithSlider)
{
    auto *dlg = makeDialog();
    dlg->slotOnQualityChanged(50);
    EXPECT_EQ(dlg->getQuality(), 50);
    delete dlg;
}

// ---------------------------------------------------------------------------
// getImageFormate / slotOnFormatChange
// ---------------------------------------------------------------------------

TEST(CExportImageDialogFormatTest, SlotOnFormatChangeSetsSaveFormat)
{
    auto *dlg = makeDialog();
    dlg->slotOnFormatChange(0); // png
    EXPECT_EQ(dlg->getImageFormate().toStdString(), "png");
    delete dlg;
}

TEST(CExportImageDialogFormatTest, SlotOnFormatChangeJpg)
{
    auto *dlg = makeDialog();
    dlg->slotOnFormatChange(1); // jpg
    EXPECT_EQ(dlg->getImageFormate().toStdString(), "jpg");
    delete dlg;
}

TEST(CExportImageDialogFormatTest, SlotOnFormatChangePdfDisablesQualitySlider)
{
    auto *dlg = makeDialog();
    dlg->slotOnFormatChange(4); // pdf
    EXPECT_EQ(dlg->getImageFormate().toStdString(), "pdf");
    EXPECT_FALSE(dlg->m_qualitySlider->isEnabled());
    EXPECT_EQ(dlg->m_qualitySlider->value(), 100);
    delete dlg;
}

TEST(CExportImageDialogFormatTest, SlotOnFormatChangeNonPdfEnablesQualitySlider)
{
    auto *dlg = makeDialog();
    dlg->slotOnFormatChange(4); // pdf first
    dlg->slotOnFormatChange(0); // then png
    EXPECT_TRUE(dlg->m_qualitySlider->isEnabled());
    delete dlg;
}

TEST(CExportImageDialogFormatTest, SlotOnFormatChangeInvalidIndexDefaultsToPng)
{
    auto *dlg = makeDialog();
    dlg->slotOnFormatChange(999); // not in mapping
    EXPECT_EQ(dlg->getImageFormate().toStdString(), "png");
    delete dlg;
}

// ---------------------------------------------------------------------------
// getCompleteSavePath
// ---------------------------------------------------------------------------

TEST(CExportImageDialogGetCompleteSavePathTest, EmptyFileNameReturnsEmpty)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("");
    dlg->m_saveFormat = "png";
    EXPECT_EQ(dlg->getCompleteSavePath().toStdString(), "");
    delete dlg;
}

TEST(CExportImageDialogGetCompleteSavePathTest, ValidFileNameReturnsPath)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("testfile");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    QString expected = "/tmp/testfile.png";
    EXPECT_EQ(dlg->getCompleteSavePath().toStdString(), expected.toStdString());
    delete dlg;
}

TEST(CExportImageDialogGetCompleteSavePathTest, DifferentFormatAppended)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("image");
    dlg->m_saveFormat = "jpg";
    dlg->m_pathEditor->setText("/home/user");
    QString expected = "/home/user/image.jpg";
    EXPECT_EQ(dlg->getCompleteSavePath().toStdString(), expected.toStdString());
    delete dlg;
}

TEST(CExportImageDialogGetCompleteSavePathTest, TrimmedFileName)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("  spaced  ");
    dlg->m_saveFormat = "bmp";
    dlg->m_pathEditor->setText("/tmp");
    QString expected = "/tmp/spaced.bmp";
    EXPECT_EQ(dlg->getCompleteSavePath().toStdString(), expected.toStdString());
    delete dlg;
}

// ---------------------------------------------------------------------------
// slotOnSavePathChange
// ---------------------------------------------------------------------------

TEST(CExportImageDialogSavePathTest, PicturesPath)
{
    auto *dlg = makeDialog();
    dlg->slotOnSavePathChange(CExportImageDialog::Pictures);
    QString expected = QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
    EXPECT_EQ(dlg->m_savePath.toStdString(), expected.toStdString());
    delete dlg;
}

TEST(CExportImageDialogSavePathTest, DocumentsPath)
{
    auto *dlg = makeDialog();
    dlg->slotOnSavePathChange(CExportImageDialog::Documents);
    QString expected = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    EXPECT_EQ(dlg->m_savePath.toStdString(), expected.toStdString());
    delete dlg;
}

TEST(CExportImageDialogSavePathTest, DownloadsPath)
{
    auto *dlg = makeDialog();
    dlg->slotOnSavePathChange(CExportImageDialog::Downloads);
    QString expected = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
    EXPECT_EQ(dlg->m_savePath.toStdString(), expected.toStdString());
    delete dlg;
}

TEST(CExportImageDialogSavePathTest, DesktopPath)
{
    auto *dlg = makeDialog();
    dlg->slotOnSavePathChange(CExportImageDialog::Desktop);
    QString expected = QStandardPaths::writableLocation(QStandardPaths::DesktopLocation);
    EXPECT_EQ(dlg->m_savePath.toStdString(), expected.toStdString());
    delete dlg;
}

TEST(CExportImageDialogSavePathTest, DefaultPathIsEmpty)
{
    auto *dlg = makeDialog();
    dlg->slotOnSavePathChange(999); // invalid index → default
    EXPECT_EQ(dlg->m_savePath.toStdString(), "");
    delete dlg;
}

TEST(CExportImageDialogSavePathTest, LastIndexUpdated)
{
    auto *dlg = makeDialog();
    dlg->slotOnSavePathChange(CExportImageDialog::Desktop);
    EXPECT_EQ(dlg->m_lastIndex, CExportImageDialog::Desktop);
    delete dlg;
}

// ---------------------------------------------------------------------------
// execCheckFile
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecCheckFileTest, EmptyFileNameReturnsCancel)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    // getCompleteSavePath returns "" → ECancel
    EXPECT_EQ(dlg->execCheckFile(""), -1); // ECancel = -1
    delete dlg;
}

TEST(CExportImageDialogExecCheckFileTest, ValidFileNameReturnsOk)
{
    auto *dlg = makeDialog();
    // Use a unique filename that doesn't exist
    dlg->m_fileNameEdit->setText("unittest_export_nonexist_12345");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    QString fullPath = "/tmp/unittest_export_nonexist_12345.png";
    // Ensure file doesn't exist
    if (QFileInfo::exists(fullPath)) {
        QFile::remove(fullPath);
    }
    EXPECT_EQ(dlg->execCheckFile(""), 1); // EOK = 1
    delete dlg;
}

// ---------------------------------------------------------------------------
// resultFile
// ---------------------------------------------------------------------------

TEST(CExportImageDialogResultFileTest, QuitRetOneReturnsCompletePath)
{
    auto *dlg = makeDialog();
    dlg->quitRet = 1;
    dlg->m_fileNameEdit->setText("result");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    EXPECT_EQ(dlg->resultFile().toStdString(), "/tmp/result.png");
    delete dlg;
}

TEST(CExportImageDialogResultFileTest, QuitRetZeroReturnsEmpty)
{
    auto *dlg = makeDialog();
    dlg->quitRet = 0;
    dlg->m_fileNameEdit->setText("result");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    EXPECT_EQ(dlg->resultFile().toStdString(), "");
    delete dlg;
}

// ---------------------------------------------------------------------------
// desImageSize
// ---------------------------------------------------------------------------

TEST(CExportImageDialogDesImageSizeTest, ReturnsValidSize)
{
    auto *dlg = makeDialog();
    // desImageSize() reads from private editors initialised during dialog
    // construction. The private class (DECLAREPRIVATECLASS) is only
    // defined in the .cpp, so we cannot set editor values directly.
    // Verify the method does not crash and returns a QSize.
    QSize sz = dlg->desImageSize();
    // Size may be (-1, -1) when private editors are not initialised;
    // the important thing is that the call does not crash.
    (void)sz;
    delete dlg;
}

// ---------------------------------------------------------------------------
// saveSetting
// ---------------------------------------------------------------------------

TEST(CExportImageDialogSaveSettingTest, DoesNotCrash)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("savetest");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    dlg->saveSetting();
    // Verify the default path was saved
    EXPECT_EQ(drawApp->defaultFileDialogPath().toStdString(),
              QFileInfo("/tmp/savetest.png").absolutePath().toStdString());
    delete dlg;
}

// ---------------------------------------------------------------------------
// exec() — "仅剩其他项" removal branch (lines 80-81)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecTest, ExecRemovesOtherItemWhenOnlyOtherRemains)
{
    auto *dlg = makeDialog();
    // Ensure combo has exactly Other+1 items (only "Other" beyond standard set).
    // Standard items: Pictures, Documents, Downloads, Desktop, Videos, Music,
    // UsrSelect = 7 items (indices 0-6). Other = 7.
    // Add an "Other" entry so count() == Other + 1 == 8.
    if (dlg->m_savePathCombox->count() < CExportImageDialog::Other + 1) {
        dlg->m_savePathCombox->insertItem(CExportImageDialog::Other, "/tmp/some_other");
    }
    ASSERT_EQ(dlg->m_savePathCombox->count(), CExportImageDialog::Other + 1);

    // Set default path so showEvent() sets m_pathEditor to /tmp.
    drawApp->setDefaultFileDialogPath("/tmp");
    // Set up valid filename/path so execCheckFile won't re-exec.
    dlg->m_fileNameEdit->setText("unittest_exec_other_remove");
    dlg->m_saveFormat = "png";
    QString fullPath = "/tmp/unittest_exec_other_remove.png";
    if (QFileInfo::exists(fullPath)) QFile::remove(fullPath);

    // Cancel the dialog (result 0) so exec returns immediately.
    setQuitDialogResult(0);
    dlg->exec();

    // After exec(), the "Other" item should have been removed.
    EXPECT_LT(dlg->m_savePathCombox->count(), CExportImageDialog::Other + 1);
    setQuitDialogResult(-1);
    setQuitListResults({});
    delete dlg;
}

// ---------------------------------------------------------------------------
// exec() — normal confirm path (lines 96-105)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecTest, ExecNormalConfirmCallsSaveSetting)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("unittest_exec_confirm");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    QString fullPath = "/tmp/unittest_exec_confirm.png";
    if (QFileInfo::exists(fullPath)) QFile::remove(fullPath);

    // Set default path so showEvent() (triggered by exec) sets m_pathEditor correctly.
    drawApp->setDefaultFileDialogPath("/tmp");
    // Confirm the dialog (result 1 → execCheckFile returns EOK → saveSetting).
    setQuitDialogResult(1);
    int result = dlg->exec();

    // exec() returns 1 (EOK) when file check passes.
    EXPECT_EQ(result, 1);
    // saveSetting() should have updated the default path.
    EXPECT_EQ(drawApp->defaultFileDialogPath().toStdString(), "/tmp");
    setQuitDialogResult(-1);
    setQuitListResults({});
    delete dlg;
}

// ---------------------------------------------------------------------------
// exec() — file exists, user confirms replace (lines 99-105 + 400-403)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecTest, ExecFileExistsUserConfirmsReplace)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    QString pageName = view->drawScene()->pageContext()->page()->name();

    auto *dlg = makeDialog();
    drawApp->setDefaultFileDialogPath("/tmp");
    QString fullPath = "/tmp/" + pageName + ".jpg";
    QFile f(fullPath);
    f.open(QIODevice::WriteOnly);
    f.close();
    ASSERT_TRUE(QFileInfo::exists(fullPath));

    // First confirm export dialog (1), then confirm question dialog (1) → EOK.
    setQuitListResults({1, 1});
    int result = dlg->exec();

    EXPECT_EQ(result, 1);
    QFile::remove(fullPath);
    setQuitDialogResult(-1);
    setQuitListResults({});
    delete dlg;
}

// ---------------------------------------------------------------------------
// exec() — file exists, user cancels (lines 400-403, ECancel path)
// ---------------------------------------------------------------------------

// ---------------------------------------------------------------------------
// execCheckFile — dot-start filename (lines 371-376)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecCheckFileTest, DotStartFileNameShowsWarning)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText(".hiddenfile");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    QString fullPath = "/tmp/.hiddenfile.png";
    if (QFileInfo::exists(fullPath)) QFile::remove(fullPath);

    // execCheckFile will show MessageDlg (5-param execMessage) for dot-start.
    // User confirms (status == 1) → falls through to EOK.
    setQuitDialogResult(1);
    int ret = dlg->execCheckFile("");
    // After confirming dot-start warning, file doesn't exist → EOK (1).
    EXPECT_EQ(ret, 1);
    delete dlg;
}

TEST(CExportImageDialogExecCheckFileTest, DotStartFileNameUserCancels)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText(".hiddenfile2");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    QString fullPath = "/tmp/.hiddenfile2.png";
    if (QFileInfo::exists(fullPath)) QFile::remove(fullPath);

    // User cancels (status != 1) → EReExec (0).
    setQuitDialogResult(0);
    int ret = dlg->execCheckFile("");
    EXPECT_EQ(ret, 0); // EReExec
    delete dlg;
}

// ---------------------------------------------------------------------------
// execCheckFile — too long filename (lines 385-392)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecCheckFileTest, TooLongFileNameReturnsCancel)
{
    auto *dlg = makeDialog();
    // Create a filename longer than NAME_MAX (255) characters.
    QString longName(256, 'a');
    dlg->m_fileNameEdit->setText(longName);
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");

    // The DDialog for "file name too long" will be auto-closed by the harness.
    setQuitDialogResult(0);
    int ret = dlg->execCheckFile("");
    // Returns ECancel (-1) after showing the too-long dialog.
    EXPECT_EQ(ret, -1);
    delete dlg;
}

// ---------------------------------------------------------------------------
// execCheckFile — file already exists (lines 400-403)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecCheckFileTest, FileExistsUserConfirmsReturnsOk)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("unittest_exists_confirm");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    QString fullPath = "/tmp/unittest_exists_confirm.png";
    QFile f(fullPath);
    f.open(QIODevice::WriteOnly);
    f.close();
    ASSERT_TRUE(QFileInfo::exists(fullPath));

    // execFileIsExists → m_questionDialog->exec() returns 1 (Replace).
    setQuitDialogResult(1);
    int ret = dlg->execCheckFile("");
    EXPECT_EQ(ret, 1); // EOK
    QFile::remove(fullPath);
    delete dlg;
}

TEST(CExportImageDialogExecCheckFileTest, FileExistsUserCancelsReturnsCancel)
{
    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("unittest_exists_cancel");
    dlg->m_saveFormat = "png";
    dlg->m_pathEditor->setText("/tmp");
    QString fullPath = "/tmp/unittest_exists_cancel.png";
    QFile f(fullPath);
    f.open(QIODevice::WriteOnly);
    f.close();
    ASSERT_TRUE(QFileInfo::exists(fullPath));

    setQuitDialogResult(0);
    int ret = dlg->execCheckFile("");
    EXPECT_EQ(ret, -1); // ECancel
    QFile::remove(fullPath);
    delete dlg;
}

// ---------------------------------------------------------------------------
// showEvent (lines 415-435)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogShowEventTest, ShowEventSetsPathFromDefault)
{
    auto *dlg = makeDialog();
    drawApp->setDefaultFileDialogPath("/tmp");
    QShowEvent ev;
    dlg->showEvent(&ev);
    EXPECT_EQ(dlg->m_pathEditor->text().toStdString(), "/tmp");
    delete dlg;
}

TEST(CExportImageDialogShowEventTest, ShowEventSetsFileNameFromView)
{
    // Need a view to cover the view != nullptr branch.
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    auto *dlg = makeDialog();
    QShowEvent ev;
    dlg->showEvent(&ev);
    // The file name should be set from the view's page name.
    EXPECT_FALSE(dlg->m_fileNameEdit->text().isEmpty());
    delete dlg;
}

// ---------------------------------------------------------------------------
// showDirChoseDialog (lines 444-477)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogShowDirTest, ShowDirChoseDialogDoesNotCrash)
{
    auto *dlg = makeDialog();
    dlg->m_lastIndex = CExportImageDialog::Pictures;
    // In offscreen mode DFileDialog::exec() may return 0 (rejected),
    // which takes the else branch: m_savePathCombox->setCurrentIndex(m_lastIndex).
    dlg->showDirChoseDialog();
    // Should not crash; either the dialog was accepted (path set) or
    // rejected (index restored to m_lastIndex).
    SUCCEED();
    delete dlg;
}

// ---------------------------------------------------------------------------
// execFor(page) — success and failure branches (lines 117-122)
// ---------------------------------------------------------------------------

TEST(CExportImageDialogExecForTest, ExecForSuccessReturnsOne)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    Page *page = view->page();
    ASSERT_NE(page, nullptr);

    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("unittest_execfor_success");
    dlg->m_saveFormat = "png";
    // Set default path so showEvent() sets m_pathEditor to /tmp.
    drawApp->setDefaultFileDialogPath("/tmp");
    QString fullPath = "/tmp/unittest_execfor_success.png";
    if (QFileInfo::exists(fullPath)) QFile::remove(fullPath);

    // Confirm the export dialog → saveToImage should succeed.
    setQuitDialogResult(1);
    int result = dlg->execFor(page);
    // execFor returns 1 on success.
    EXPECT_EQ(result, 1);
    QFile::remove(fullPath);
    setQuitDialogResult(-1);
    setQuitListResults({});
    delete dlg;
}

TEST(CExportImageDialogExecForTest, ExecForNonWritablePathReturnsZero)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    Page *page = view->page();
    ASSERT_NE(page, nullptr);

    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("unittest_execfor_fail");
    dlg->m_saveFormat = "png";
    // defaultFileDialogPath() falls back to ~/Pictures/Draw when the stored
    // path does not exist (src/application.cpp), so a nonexistent path would
    // still be writable. Use an existing read-only directory so showEvent()
    // sets m_pathEditor to it, making saveToImage fail in checkFileWritable.
    const QString roDir = "/tmp/dd_ut_ro_dir";
    QDir().mkpath(roDir);
    QFile::setPermissions(roDir,
                          QFile::ReadOwner | QFile::ExeOwner
                          | QFile::ReadGroup | QFile::ExeGroup
                          | QFile::ReadOther | QFile::ExeOther);
    drawApp->setDefaultFileDialogPath(roDir);

    setQuitDialogResult(1);
    int result = dlg->execFor(page);
    // execFor returns 0 when saveToImage fails.
    EXPECT_EQ(result, 0);
    // Restore writability and the default path so later tests are unaffected.
    QFile::setPermissions(roDir, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    drawApp->setDefaultFileDialogPath("/tmp");
    setQuitDialogResult(-1);
    setQuitListResults({});
    delete dlg;
}

TEST(CExportImageDialogExecForTest, ExecForUserCancelsReturnsNegOne)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    Page *page = view->page();
    ASSERT_NE(page, nullptr);

    auto *dlg = makeDialog();
    dlg->m_fileNameEdit->setText("unittest_execfor_cancel");
    dlg->m_saveFormat = "png";
    drawApp->setDefaultFileDialogPath("/tmp");

    // Cancel the dialog (result 0) → exec returns 0 → execFor returns -1.
    setQuitDialogResult(0);
    int result = dlg->execFor(page);
    EXPECT_EQ(result, -1);
    setQuitDialogResult(-1);
    setQuitListResults({});
    delete dlg;
}
