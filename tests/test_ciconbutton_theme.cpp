// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CIconButton::setTheme (issue V-10766)
 *
 * Source: src/widgets/ciconbutton.cpp
 *
 * Target method:
 *   CIconButton::setTheme(int currentTheme) — updates m_currentTheme
 *   and calls updateImage() to refresh the displayed icon.
 *
 * Existing tests (test_ciconbutton.cpp, test_ciconbutton_funcs2.cpp)
 * cover constructors, setChecked, isChecked, setIconMode,
 * mousePressEvent, mouseReleaseEvent, enterEvent, leaveEvent,
 * updateImage — but setTheme is not exercised.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QMap>
#include <QSize>
#include <DGuiApplicationHelper>

#define protected public
#define private public
#include "ciconbutton.h"
#undef protected
#undef private

static CIconButton *createThemeButton(bool isCheckLock = true)
{
    QMap<int, QMap<CIconButton::EIconButtonSattus, QString>> pictureMap;
    return new CIconButton(pictureMap, QSize(55, 36), nullptr, isCheckLock);
}

// =========================================================================
// CIconButton::setTheme
// =========================================================================

TEST(CIconButtonSetThemeTest, SetThemeChangesCurrentThemeValue)
{
    auto *btn = createThemeButton();

    btn->setTheme(DGuiApplicationHelper::DarkType);
    EXPECT_EQ(btn->m_currentTheme, DGuiApplicationHelper::DarkType);

    btn->setTheme(DGuiApplicationHelper::LightType);
    EXPECT_EQ(btn->m_currentTheme, DGuiApplicationHelper::LightType);

    delete btn;
}

TEST(CIconButtonSetThemeTest, SetThemeDoesNotCrashWithEmptyMap)
{
    auto *btn = createThemeButton();

    // updateImage() is called internally; with an empty picture map the
    // icon path is empty but it should not crash.
    EXPECT_NO_FATAL_FAILURE(btn->setTheme(DGuiApplicationHelper::DarkType));
    EXPECT_NO_FATAL_FAILURE(btn->setTheme(DGuiApplicationHelper::LightType));

    delete btn;
}

TEST(CIconButtonSetThemeTest, SetThemeWithArbitraryValue)
{
    auto *btn = createThemeButton();

    // setTheme accepts any int; verify it stores the value and does not crash.
    EXPECT_NO_FATAL_FAILURE(btn->setTheme(0));
    EXPECT_EQ(btn->m_currentTheme, 0);

    EXPECT_NO_FATAL_FAILURE(btn->setTheme(999));
    EXPECT_EQ(btn->m_currentTheme, 999);

    delete btn;
}

TEST(CIconButtonSetThemeTest, SetThemeAfterSetIconModeDoesNotCrash)
{
    auto *btn = createThemeButton();

    // When m_iconMode is true, updateImage() is a no-op (skips setIcon).
    btn->setIconMode();
    EXPECT_NO_FATAL_FAILURE(btn->setTheme(DGuiApplicationHelper::DarkType));
    EXPECT_EQ(btn->m_currentTheme, DGuiApplicationHelper::DarkType);

    delete btn;
}

TEST(CIconButtonSetThemeTest, SetThemeAfterCheckedState)
{
    auto *btn = createThemeButton();

    btn->setChecked(true);
    EXPECT_EQ(btn->m_currentStatus, CIconButton::Active);

    // setTheme should not interfere with the checked state.
    btn->setTheme(DGuiApplicationHelper::DarkType);
    EXPECT_EQ(btn->m_currentTheme, DGuiApplicationHelper::DarkType);
    EXPECT_TRUE(btn->isChecked());

    delete btn;
}
