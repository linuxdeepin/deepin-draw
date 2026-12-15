// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CGraphicsLayer::addCItem / removeCItem (issue V-10766)
 *
 * Source: src/drawshape/drawItems/cgraphicslayer.cpp
 *
 * Target methods:
 *   CGraphicsLayer::addCItem(CGraphicsItem *pItem, bool calZ)
 *     — adds item to layer's internal list, sets item's layer pointer.
 *   CGraphicsLayer::removeCItem(CGraphicsItem *pItem)
 *     — removes item from layer's internal list, clears item's layer pointer.
 *
 * Existing tests exercise scene->addCItem(layer) (adding the layer to the
 * scene) but not layer->addCItem(item) (adding items to the layer).
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QRectF>
#include <QImage>
#include <QPainter>

// NOTE: publicApi.h -> application.h does "#undef protected", so headers
// included after publicApi.h would lose the access-opening macros. Include
// the headers with protected members we access BEFORE publicApi.h instead.
#define protected public
#define private public
#include "drawshape/drawItems/cgraphicslayer.h"
#include "drawshape/drawItems/bzItems/cgraphicsrectitem.h"
#include "drawshape/globaldefine.h"
#include "publicApi.h"
#undef protected
#undef private

// =========================================================================
// CGraphicsLayer::addCItem
// =========================================================================

TEST(CGraphicsLayerAddCItemTest, AddNullItemDoesNothing)
{
    CGraphicsLayer layer;
    int countBefore = layer.m_items.size();
    layer.addCItem(nullptr);
    EXPECT_EQ(layer.m_items.size(), countBefore);
}

TEST(CGraphicsLayerAddCItemTest, AddSelfDoesNothing)
{
    CGraphicsLayer layer;
    int countBefore = layer.m_items.size();
    layer.addCItem(&layer);
    EXPECT_EQ(layer.m_items.size(), countBefore);
}

TEST(CGraphicsLayerAddCItemTest, AddValidItemAppendsToList)
{
    createNewViewByShortcutKey();
    PageScene *scene = getCurView()->drawScene();
    ASSERT_NE(scene, nullptr);

    CGraphicsLayer *layer = new CGraphicsLayer();
    scene->addItem(layer);

    CGraphicsRectItem *item = new CGraphicsRectItem(QRectF(0, 0, 100, 80));
    scene->addCItem(item);

    int countBefore = layer->m_items.size();
    layer->addCItem(item);
    EXPECT_EQ(layer->m_items.size(), countBefore + 1);
    EXPECT_TRUE(layer->m_items.contains(item));

    delete layer;
    delete item;
}

TEST(CGraphicsLayerAddCItemTest, AddDuplicateItemDoesNotDuplicate)
{
    createNewViewByShortcutKey();
    PageScene *scene = getCurView()->drawScene();
    ASSERT_NE(scene, nullptr);

    CGraphicsLayer *layer = new CGraphicsLayer();
    scene->addItem(layer);

    CGraphicsRectItem *item = new CGraphicsRectItem(QRectF(0, 0, 100, 80));
    scene->addCItem(item);

    layer->addCItem(item);
    int countAfterFirst = layer->m_items.size();

    // Adding the same item again should not increase count.
    layer->addCItem(item);
    EXPECT_EQ(layer->m_items.size(), countAfterFirst);

    delete layer;
    delete item;
}

TEST(CGraphicsLayerAddCItemTest, AddMultipleItemsAllAppended)
{
    createNewViewByShortcutKey();
    PageScene *scene = getCurView()->drawScene();
    ASSERT_NE(scene, nullptr);

    CGraphicsLayer *layer = new CGraphicsLayer();
    scene->addItem(layer);

    CGraphicsRectItem *item1 = new CGraphicsRectItem(QRectF(0, 0, 50, 40));
    CGraphicsRectItem *item2 = new CGraphicsRectItem(QRectF(10, 10, 60, 50));
    scene->addCItem(item1);
    scene->addCItem(item2);

    layer->addCItem(item1);
    layer->addCItem(item2);
    EXPECT_EQ(layer->m_items.size(), 2);

    delete layer;
    delete item1;
    delete item2;
}

// =========================================================================
// CGraphicsLayer::removeCItem
// =========================================================================

TEST(CGraphicsLayerRemoveCItemTest, RemoveItemNotInListDoesNothing)
{
    CGraphicsLayer layer;
    CGraphicsRectItem *item = new CGraphicsRectItem(QRectF(0, 0, 50, 40));
    int countBefore = layer.m_items.size();
    layer.removeCItem(item);
    EXPECT_EQ(layer.m_items.size(), countBefore);
    delete item;
}

TEST(CGraphicsLayerRemoveCItemTest, RemoveAddedItemDecreasesCount)
{
    createNewViewByShortcutKey();
    PageScene *scene = getCurView()->drawScene();
    ASSERT_NE(scene, nullptr);

    CGraphicsLayer *layer = new CGraphicsLayer();
    scene->addItem(layer);

    CGraphicsRectItem *item = new CGraphicsRectItem(QRectF(0, 0, 100, 80));
    scene->addCItem(item);

    layer->addCItem(item);
    ASSERT_TRUE(layer->m_items.contains(item));

    layer->removeCItem(item);
    EXPECT_FALSE(layer->m_items.contains(item));

    delete layer;
    delete item;
}

TEST(CGraphicsLayerRemoveCItemTest, RemoveNullItemDoesNothing)
{
    CGraphicsLayer layer;
    int countBefore = layer.m_items.size();
    layer.removeCItem(nullptr);
    EXPECT_EQ(layer.m_items.size(), countBefore);
}

TEST(CGraphicsLayerRemoveCItemTest, AddRemoveReaddWorks)
{
    createNewViewByShortcutKey();
    PageScene *scene = getCurView()->drawScene();
    ASSERT_NE(scene, nullptr);

    CGraphicsLayer *layer = new CGraphicsLayer();
    scene->addItem(layer);

    CGraphicsRectItem *item = new CGraphicsRectItem(QRectF(0, 0, 100, 80));
    scene->addCItem(item);

    layer->addCItem(item);
    EXPECT_EQ(layer->m_items.size(), 1);

    layer->removeCItem(item);
    EXPECT_EQ(layer->m_items.size(), 0);

    layer->addCItem(item);
    EXPECT_EQ(layer->m_items.size(), 1);

    delete layer;
    delete item;
}

// =========================================================================
// CGraphicsLayer::setRect
// =========================================================================

TEST(CGraphicsLayerSetRectTest, InvalidRectDoesNothing)
{
    CGraphicsLayer layer;
    QRectF oldRect = layer.m_boundingRect;
    layer.setRect(QRectF());  // invalid rect
    EXPECT_EQ(layer.m_boundingRect, oldRect);
}

TEST(CGraphicsLayerSetRectTest, ValidRectUpdatesBoundingRect)
{
    CGraphicsLayer layer;
    QRectF newRect(10, 20, 300, 200);
    layer.setRect(newRect);
    EXPECT_EQ(layer.m_boundingRect, newRect);
    EXPECT_EQ(layer.m_boundingRectTrue, newRect);
}
