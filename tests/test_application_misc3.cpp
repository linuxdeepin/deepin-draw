// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for Application methods not yet covered.
 * Source: src/application.cpp
 *
 * Target methods:
 *   Application::maxPicSize()           — returns QSize(10000,10000)
 *   Application::drawApplication()      — returns static s_drawApp pointer
 *   Application::topMainWindowWidget()  — qobject_cast<QWidget*>(actWin)
 *   Application::topToolbar()           — actWin->topTitle() or nullptr
 *   Application::systemThemeColor()     — palette color from scene or window
 *   Application::onThemChanged()        — no-op lambda when actWin set
 *   Application::activateWindow()       — raises actWin when non-null
 *   Application::currenDefaultAttriVar()— delegates to defaultAttrivar
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QEvent>
#include <QApplication>
#include <DGuiApplicationHelper>

#define protected public
#define private public
#include "application.h"
#undef protected
#undef private

#include "publicApi.h"

// =========================================================================
// Application::maxPicSize
// =========================================================================

TEST(ApplicationMisc3, MaxPicSize_ReturnsFixedValue)
{
    // Arrange
    QSize expected(10000, 10000);

    // Act
    QSize result = drawApp->maxPicSize();

    // Assert
    EXPECT_EQ(result.width(), expected.width());
    EXPECT_EQ(result.height(), expected.height());
}

// =========================================================================
// Application::drawApplication
// =========================================================================

TEST(ApplicationMisc3, DrawApplication_ReturnsNonNullAfterInit)
{
    // Arrange — drawApp is initialised by the test harness (QTestMain)

    // Act
    Application *result = Application::drawApplication();

    // Assert
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result, drawApp);
}

// =========================================================================
// Application::topMainWindowWidget
// =========================================================================

TEST(ApplicationMisc3, TopMainWindowWidget_ReturnsValidWidget)
{
    // Arrange — actWin is set by the test harness
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    // Act
    QWidget *result = drawApp->topMainWindowWidget();

    // Assert
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result, static_cast<QWidget *>(mw));
}

// =========================================================================
// Application::topToolbar
// =========================================================================

TEST(ApplicationMisc3, TopToolbar_ReturnsNonNullWhenMainWindowExists)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    // Act
    TopTilte *result = drawApp->topToolbar();

    // Assert
    EXPECT_NE(result, nullptr);
    EXPECT_EQ(result, mw->topTitle());
}

// =========================================================================
// Application::onThemChanged
// =========================================================================

TEST(ApplicationMisc3, OnThemChanged_LightTheme_NoCrash)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    // Act
    drawApp->onThemChanged(DGuiApplicationHelper::LightType);

    // Assert — verify actWin is still valid after the call
    EXPECT_EQ(drawApp->topMainWindow(), mw);
}

TEST(ApplicationMisc3, OnThemChanged_DarkTheme_NoCrash)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    // Act
    drawApp->onThemChanged(DGuiApplicationHelper::DarkType);

    // Assert — verify actWin unchanged
    EXPECT_EQ(drawApp->topMainWindow(), mw);
}

// =========================================================================
// Application::activateWindow
// =========================================================================

TEST(ApplicationMisc3, ActivateWindow_NoCrashWhenMainWindowExists)
{
    // Arrange
    MainWindow *mw = drawApp->topMainWindow();
    ASSERT_NE(mw, nullptr);

    // Act
    drawApp->activateWindow();

    // Assert — window should not be minimised after activateWindow
    EXPECT_FALSE(mw->windowState() & Qt::WindowMinimized);
}

// =========================================================================
// Application::systemThemeColor
// =========================================================================

TEST(ApplicationMisc3, SystemThemeColor_ReturnsValidColor)
{
    // Arrange — ensure a page/scene exists
    createNewViewByShortcutKey();

    // Act
    QColor result = drawApp->systemThemeColor();

    // Assert
    EXPECT_TRUE(result.isValid());
}

// =========================================================================
// Application::currenDefaultAttriVar
// =========================================================================

TEST(ApplicationMisc3, CurrenDefaultAttriVar_NoCrashWithScene)
{
    // Arrange — ensure a page/scene exists
    createNewViewByShortcutKey();
    PageScene *scene = drawApp->currentDrawScence();
    ASSERT_NE(scene, nullptr);

    // Act — calling with a valid scene should not crash
    QVariant result = drawApp->currenDefaultAttriVar(0);

    // Assert — result may be invalid (no default set), but should not crash
    EXPECT_NO_FATAL_FAILURE(drawApp->currenDefaultAttriVar(0));
}
