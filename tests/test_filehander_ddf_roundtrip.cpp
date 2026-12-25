// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for FileHander::loadDdf round-trip (issue V-11459)
 *
 * Source: src/service/filehander.cpp
 *
 * Target method:
 *   PageContext *FileHander::loadDdf(const QString &file)
 *
 * Previously, loadDdf was only tested with non-existent / old-version files
 * that return nullptr.  These tests exercise the success path: save a valid
 * PageContext to DDF via saveToDdf, then load it back and verify the result
 * is non-null with expected properties.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QFile>
#include <QTemporaryDir>
#include <QPointF>

#include <memory>

#include "filehander.h"
#include "cdrawparamsigleton.h"

// ---------------------------------------------------------------------------
// saveToDdf → loadDdf round-trip with a simple image context
// ---------------------------------------------------------------------------
TEST(FileHanderDdfRoundTripTest, SaveAndLoadReturnsNonNullContext)
{
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString ddfPath = tmpDir.path() + "/roundtrip_test.ddf";

    // Create a PageContext with a rectangle item and save it as DDF.
    // A RectType unit is used instead of PageContext::addImage(): image
    // units (DyLayer) store commands in QSharedPointer<JDyLayerCmdBase>,
    // and JDyLayerCmdBase has no virtual destructor upstream, which trips
    // ASan's new-delete-type-mismatch on teardown.
    auto saveCtx = std::make_unique<PageContext>();
    CGraphicsUnit unit{};
    unit.head.dataType = RectType;
    unit.head.dataLength = sizeof(SGraphicsRectUnitData);
    unit.head.zValue = 1;
    unit.data.pRect = new SGraphicsRectUnitData;
    unit.data.pRect->topLeft = QPointF(0, 0);
    unit.data.pRect->bottomRight = QPointF(50, 50);
    saveCtx->addSceneItem(unit, false, true, false);
    saveCtx->setFile(ddfPath);

    FileHander hander;
    bool saveOk = hander.saveToDdf(saveCtx.get(), ddfPath);
    EXPECT_TRUE(saveOk);
    saveCtx.reset();

    if (!saveOk)
        return;

    // Load the DDF back.
    std::unique_ptr<PageContext> loadedCtx(hander.loadDdf(ddfPath));
    ASSERT_NE(loadedCtx, nullptr);
    EXPECT_FALSE(loadedCtx->file().isEmpty());
}

// ---------------------------------------------------------------------------
// loadDdf on non-existent file returns nullptr (guard / regression)
// ---------------------------------------------------------------------------
TEST(FileHanderDdfRoundTripTest, LoadNonExistentDdfReturnsNull)
{
    FileHander hander;
    std::unique_ptr<PageContext> result(hander.loadDdf("/tmp/nonexistent_roundtrip_12345.ddf"));
    EXPECT_EQ(result, nullptr);
}

// ---------------------------------------------------------------------------
// loadDdf on empty path returns nullptr
// ---------------------------------------------------------------------------
TEST(FileHanderDdfRoundTripTest, LoadEmptyPathReturnsNull)
{
    FileHander hander;
    std::unique_ptr<PageContext> result(hander.loadDdf(""));
    EXPECT_EQ(result, nullptr);
}

// ---------------------------------------------------------------------------
// loadDdf on a non-DDF file (e.g. plain text) returns nullptr
// ---------------------------------------------------------------------------
TEST(FileHanderDdfRoundTripTest, LoadNonDdfFileReturnsNull)
{
    QTemporaryDir tmpDir;
    ASSERT_TRUE(tmpDir.isValid());
    QString txtPath = tmpDir.path() + "/not_a_ddf.txt";

    QFile txtFile(txtPath);
    ASSERT_TRUE(txtFile.open(QIODevice::WriteOnly));
    txtFile.write("This is not a DDF file.");
    txtFile.close();

    FileHander hander;
    std::unique_ptr<PageContext> result(hander.loadDdf(txtPath));
    EXPECT_EQ(result, nullptr);
}
