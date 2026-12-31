// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for TopTilte::initComboBox zoom callbacks (issue V-11686)
 *
 * Source: src/frame/toptoolbar.h/.cpp
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QList>

#define protected public
#define private public
#include "cviewmanagement.h"
#include "publicApi.h"
#include "toptoolbar.h"
#include "dzoommenucombobox.h"
#undef protected
#undef private

/*
 * Branch list for TopTilte::initComboBox zoom callbacks:
 *   B1: left callback has no current view
 *   B2: left callback uses the normal 10% step
 *   B3: left callback uses the 100% step above the desktop interval
 *   B4: left callback keeps the 10% minimum
 *   B5: right callback has no current view
 *   B6: right callback uses the 100% step at 200%
 *   B7: right callback keeps the 10% lower bound below the normal step
 *   B8: right callback keeps the 2000% maximum
 */

static DZoomMenuComboBox *zoomComboBox()
{
    TopTilte *title = drawApp->topMainWindow()->topTitle();
    return title != nullptr ? title->m_zoomMenuComboBox : nullptr;
}

template <typename Action>
static void emitWithoutCurrentView(Action action)
{
    auto *manager = CManageViewSigleton::GetInstance();
    const QList<PageView *> oldViews = manager->m_allViews;
    const int oldIndex = manager->m_curIndex;

    manager->m_allViews.clear();
    manager->m_curIndex = -1;
    action();

    manager->m_allViews = oldViews;
    manager->m_curIndex = oldIndex;
}

class TopTilteZoomButtonsTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ensurePageExists();
    }

    void TearDown() override
    {
    }
};

TEST_F(TopTilteZoomButtonsTest, LeftButton_WithoutCurrentView_DoesNothing)
{
    // Arrange
    ASSERT_NE(zoomComboBox(), nullptr);
    PageView *oldView = getCurView();
    ASSERT_NE(oldView, nullptr);

    // Act
    emitWithoutCurrentView([]() {
        emit zoomComboBox()->signalLeftBtnClicked();
        EXPECT_EQ(CManageViewSigleton::GetInstance()->getCurView(), nullptr);
    });

    // Assert
    EXPECT_EQ(getCurView(), oldView);
}

TEST_F(TopTilteZoomButtonsTest, LeftButton_NormalScale_DecreasesByTenPercent)
{
    // Arrange
    ensurePageExists();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    view->scale(1.0);
    EXPECT_NEAR(view->getScale(), 1.0, 0.001);

    // Act
    emit zoomComboBox()->signalLeftBtnClicked();

    // Assert
    EXPECT_NEAR(view->getScale(), 0.9, 0.001);
}

TEST_F(TopTilteZoomButtonsTest, LeftButton_AboveDesktopStep_DecreasesByWholeNumber)
{
    // Arrange
    ensurePageExists();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    view->scale(2.5);
    EXPECT_NEAR(view->getScale(), 2.5, 0.001);

    // Act
    emit zoomComboBox()->signalLeftBtnClicked();

    // Assert
    EXPECT_NEAR(view->getScale(), 1.5, 0.001);
}

TEST_F(TopTilteZoomButtonsTest, LeftButton_AtMinimum_DoesNotChangeScale)
{
    // Arrange
    ensurePageExists();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    view->scale(0.1);
    EXPECT_NEAR(view->getScale(), 0.1, 0.001);

    // Act
    emit zoomComboBox()->signalLeftBtnClicked();

    // Assert
    EXPECT_DOUBLE_EQ(view->getScale(), 0.1);
}

TEST_F(TopTilteZoomButtonsTest, RightButton_WithoutCurrentView_DoesNothing)
{
    // Arrange
    ASSERT_NE(zoomComboBox(), nullptr);
    PageView *oldView = getCurView();
    ASSERT_NE(oldView, nullptr);

    // Act
    emitWithoutCurrentView([]() {
        emit zoomComboBox()->signalRightBtnClicked();
        EXPECT_EQ(CManageViewSigleton::GetInstance()->getCurView(), nullptr);
    });

    // Assert
    EXPECT_EQ(getCurView(), oldView);
}

TEST_F(TopTilteZoomButtonsTest, RightButton_AtTwo_IncreasesByWholeNumber)
{
    // Arrange
    ensurePageExists();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    view->scale(2.0);
    EXPECT_NEAR(view->getScale(), 2.0, 0.001);

    // Act
    emit zoomComboBox()->signalRightBtnClicked();

    // Assert
    EXPECT_NEAR(view->getScale(), 3.0, 0.001);
}

TEST_F(TopTilteZoomButtonsTest, RightButton_BelowNormalStep_ClampsToMinimum)
{
    // Arrange
    ensurePageExists();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    view->m_scale = 0.05;
    EXPECT_NEAR(view->getScale(), 0.05, 0.001);

    // Act
    emit zoomComboBox()->signalRightBtnClicked();

    // Assert
    EXPECT_NEAR(view->getScale(), 0.1, 0.001);
}

TEST_F(TopTilteZoomButtonsTest, RightButton_AtMaximum_DoesNotChangeScale)
{
    // Arrange
    ensurePageExists();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    view->scale(20.0);
    EXPECT_NEAR(view->getScale(), 20.0, 0.001);

    // Act
    emit zoomComboBox()->signalRightBtnClicked();

    // Assert
    EXPECT_DOUBLE_EQ(view->getScale(), 20.0);
}
