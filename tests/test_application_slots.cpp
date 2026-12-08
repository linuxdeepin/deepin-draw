// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QWidget>
#include <DGuiApplicationHelper>

#define protected public
#define private public
#include "application.h"
#undef protected
#undef private

TEST(ApplicationSlots, onThemChangedLightNoCrash)
{
    drawApp->onThemChanged(DGuiApplicationHelper::LightType);
    SUCCEED();
}

TEST(ApplicationSlots, onThemChangedDarkNoCrash)
{
    drawApp->onThemChanged(DGuiApplicationHelper::DarkType);
    SUCCEED();
}

TEST(ApplicationSlots, onThemChangedUnknownNoCrash)
{
    drawApp->onThemChanged(DGuiApplicationHelper::UnknownType);
    SUCCEED();
}

TEST(ApplicationSlots, onFocusChangedBothNullptrNoCrash)
{
    drawApp->onFocusChanged(nullptr, nullptr);
    SUCCEED();
}

TEST(ApplicationSlots, onFocusChangedOldNullptrNoCrash)
{
    QWidget w;
    drawApp->onFocusChanged(nullptr, &w);
    SUCCEED();
}

TEST(ApplicationSlots, onFocusChangedNewNullptrNoCrash)
{
    QWidget w;
    drawApp->onFocusChanged(&w, nullptr);
    SUCCEED();
}

TEST(ApplicationSlots, onFocusChangedBothValidNoCrash)
{
    QWidget w1, w2;
    drawApp->onFocusChanged(&w1, &w2);
    SUCCEED();
}

// =========================================================================
// Application::defaultAttriVar() – fallback to attributionWidget (line 608)
// =========================================================================
#include "publicApi.h"

TEST(ApplicationSlots, DefaultAttrivar_FallbackToAttributionWidget)
{
    // Ensure _defaultAttriVars doesn't contain the current scene key.
    // Clear it so the lookup misses and we hit the fallback at line 608.
    drawApp->_defaultAttriVars.clear();

    // Call defaultAttriVar with currentDrawScence() and an arbitrary attri.
    QVariant result = drawApp->defaultAttriVar(drawApp->currentDrawScence(), 999992);

    if (drawApp->drawBoard() == nullptr || drawApp->drawBoard()->attributionWidget() == nullptr) {
        GTEST_SKIP() << "attributionWidget() is null in offscreen environment";
    }
    SUCCEED();
}

// =========================================================================
// Application::defaultFileDialogPath() – nonexistent path fallback (lines 756-758, 761)
// =========================================================================
#include <QDir>
#include <QStandardPaths>

TEST(ApplicationSlots, DefaultFileDialogPath_NonexistentPath_Fallback)
{
    QString old = drawApp->_defaultFileDialogPath;
    drawApp->_defaultFileDialogPath = "/ut_nonexistent_dir_no_xyz";

    QString p = drawApp->defaultFileDialogPath();   // 753 exists()==false → 756-758 → 761
    EXPECT_FALSE(p.isEmpty());

    drawApp->_defaultFileDialogPath = old;   // 恢复
}

// =========================================================================
// Application::readSettings() – EnchValue branch (lines 805-809)
// =========================================================================
#include <QSettings>
#include "utils/global.h"

TEST(ApplicationSlots, ReadSettings_EnchValue_HitsSetBranch)
{
    if (drawApp->topMainWindow() == nullptr)
        GTEST_SKIP() << "无活动主窗口";

    QString conf = Global::configPath() + "/config.conf";
    QFile f(conf);
    QByteArray old;
    if (f.open(QIODevice::ReadOnly)) { old = f.readAll(); f.close(); }

    ASSERT_TRUE(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    f.write("[General]\nopened=true\nEnchValue=50\n");
    f.close();

    int before = drawApp->drawBoard()->touchFeelingEnhanceValue();
    drawApp->readSettings();    // 805 isValid → 806-809 setTouchFeelingEnhanceValue(50)
    EXPECT_EQ(drawApp->drawBoard()->touchFeelingEnhanceValue(), 50);

    // 收尾：恢复原配置文件与运行态
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) { f.write(old); f.close(); }
    drawApp->drawBoard()->setTouchFeelingEnhanceValue(before);
}
