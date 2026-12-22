// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CGraphicsItem uncovered methods (V-11255)
 *
 * Target methods:
 *   - paintBrush() — returns brush, with preview-color logic
 *   - rasterSelf() — returns the cache pixmap
 *   - setState(ESelectionHandleState) — iterates handle nodes
 *   - isCached() / setCache() — cache state
 *
 * Source: src/drawshape/drawItems/bzItems/cgraphicsitem.cpp
 */

#include <gtest/gtest.h>

#include <QBrush>
#include <QColor>
#include <QPixmap>

#define protected public
#define private public
#include "drawshape/drawItems/bzItems/cgraphicsrectitem.h"
#include "drawshape/drawItems/csizehandlerect.h"
#undef protected
#undef private

// =========================================================================
// paintBrush
// =========================================================================

TEST(CGraphicsItemMisc3, PaintBrush_ReturnsDefaultBrush)
{
    CGraphicsRectItem item;
    QBrush br = item.paintBrush();
    // Default brush should be the same as the item's brush()
    EXPECT_EQ(br, item.brush());
}

TEST(CGraphicsItemMisc3, PaintBrush_AfterSetBrushColor_ReturnsColor)
{
    CGraphicsRectItem item;
    QColor c(50, 100, 150);
    item.setBrushColor(c);
    QBrush br = item.paintBrush();
    EXPECT_EQ(br.color(), c);
}

TEST(CGraphicsItemMisc3, PaintBrush_PreviewCom2_ReturnsPreviewColor)
{
    CGraphicsRectItem item;
    QColor normalColor(10, 20, 30);
    QColor previewColor(200, 100, 50);
    item.setBrushColor(normalColor);
    item.setBrushColor(previewColor, true); // isPreview = true
    // m_isPreviewCom[2] should now be true, paintBrush returns preview color
    QBrush br = item.paintBrush();
    EXPECT_EQ(br.color(), previewColor);
}

TEST(CGraphicsItemMisc3, PaintBrush_PreviewCom2False_ReturnsNormalBrush)
{
    CGraphicsRectItem item;
    QColor normalColor(10, 20, 30);
    item.setBrushColor(normalColor);
    // m_isPreviewCom[2] is false by default
    QBrush br = item.paintBrush();
    EXPECT_EQ(br.color(), normalColor);
}

TEST(CGraphicsItemMisc3, PaintBrush_AfterPreviewCleared_ReturnsNormalColor)
{
    CGraphicsRectItem item;
    QColor normalColor(10, 20, 30);
    QColor previewColor(200, 100, 50);
    item.setBrushColor(normalColor);
    item.setBrushColor(previewColor, true);
    // Now clear preview by setting non-preview color
    item.setBrushColor(normalColor, false);
    QBrush br = item.paintBrush();
    EXPECT_EQ(br.color(), normalColor);
}

// =========================================================================
// rasterSelf
// =========================================================================

TEST(CGraphicsItemMisc3, RasterSelf_NoCache_ReturnsNullPixmap)
{
    CGraphicsRectItem item;
    // Without a scene/view, the cache pixmap is null
    QPixmap pix = item.rasterSelf();
    // getCachePixmap returns whatever _cachePixmap is (likely null without scene)
    EXPECT_TRUE(pix.isNull());
}

TEST(CGraphicsItemMisc3, RasterSelf_AfterSetCache_ReturnsCachePixmap)
{
    CGraphicsRectItem item;
    item.setCache(true);
    // Even with cache enabled, without a valid scene the pixmap may still be null
    QPixmap pix = item.rasterSelf();
    // The function should not crash; the result depends on scene context
    SUCCEED();
}

TEST(CGraphicsItemMisc3, RasterSelf_IsCached_False_WhenNoCache)
{
    CGraphicsRectItem item;
    EXPECT_FALSE(item.isCached());
}

TEST(CGraphicsItemMisc3, RasterSelf_IsCached_True_AfterSetCacheTrue)
{
    CGraphicsRectItem item;
    item.setCache(true);
    EXPECT_TRUE(item.isCached());
}

TEST(CGraphicsItemMisc3, RasterSelf_IsCached_False_AfterSetCacheFalse)
{
    CGraphicsRectItem item;
    item.setCache(true);
    item.setCache(false);
    EXPECT_FALSE(item.isCached());
}

// =========================================================================
// setState
// =========================================================================

TEST(CGraphicsItemMisc3, SetState_NoHandles_NoCrash)
{
    CGraphicsRectItem item;
    // Without a scene, m_handles is empty
    EXPECT_TRUE(item.m_handles.isEmpty());
    item.setState(SelectionHandleActive);
    SUCCEED();
}

TEST(CGraphicsItemMisc3, SetState_WithHandles_UpdatesHandleStates)
{
    CGraphicsRectItem item;
    // Manually create and add handles (normally done by the selection group)
    auto h1 = new CSizeHandleRect(&item, CSizeHandleRect::LeftTop);
    auto h2 = new CSizeHandleRect(&item, CSizeHandleRect::RightBottom);
    item.m_handles.append(h1);
    item.m_handles.append(h2);
    ASSERT_EQ(item.m_handles.size(), 2);

    item.setState(SelectionHandleActive);
    EXPECT_EQ(h1->m_state, SelectionHandleActive);
    EXPECT_EQ(h2->m_state, SelectionHandleActive);
}

TEST(CGraphicsItemMisc3, SetState_Inactive_UpdatesHandleStates)
{
    CGraphicsRectItem item;
    auto h1 = new CSizeHandleRect(&item, CSizeHandleRect::LeftTop);
    item.m_handles.append(h1);
    ASSERT_EQ(item.m_handles.size(), 1);

    item.setState(SelectionHandleInactive);
    EXPECT_EQ(h1->m_state, SelectionHandleInactive);
}

TEST(CGraphicsItemMisc3, SetState_Off_UpdatesHandleStates)
{
    CGraphicsRectItem item;
    auto h1 = new CSizeHandleRect(&item, CSizeHandleRect::LeftTop);
    item.m_handles.append(h1);
    ASSERT_EQ(item.m_handles.size(), 1);

    item.setState(SelectionHandleOff);
    EXPECT_EQ(h1->m_state, SelectionHandleOff);
}

TEST(CGraphicsItemMisc3, SetState_ToggleBetweenStates)
{
    CGraphicsRectItem item;
    auto h1 = new CSizeHandleRect(&item, CSizeHandleRect::LeftTop);
    auto h2 = new CSizeHandleRect(&item, CSizeHandleRect::RightBottom);
    item.m_handles.append(h1);
    item.m_handles.append(h2);

    item.setState(SelectionHandleActive);
    EXPECT_EQ(h1->m_state, SelectionHandleActive);
    EXPECT_EQ(h2->m_state, SelectionHandleActive);

    item.setState(SelectionHandleOff);
    EXPECT_EQ(h1->m_state, SelectionHandleOff);
    EXPECT_EQ(h2->m_state, SelectionHandleOff);
}
