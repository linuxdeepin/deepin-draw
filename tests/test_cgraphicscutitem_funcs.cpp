// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for uncovered CGraphicsCutItem methods
 * (src/drawshape/drawItems/bzItems/cgraphicscutitem.cpp)
 *
 * Existing tests (test_coverage_r13.cpp, test_cgraphicslineitem_ctors.cpp)
 * cover constructors, type(), setRect(), rect(), resizeCutSize(), and
 * setRatioType().  This file covers the remaining public methods:
 *   attributions, shape, contains, boundingRect, move, getHighLightPath,
 *   isPosPenetrable, isFreeMode/setIsFreeMode, getRatioType, setSize,
 *   setOriginalInitRect/setOriginalRect/originalRect, nodes, initHandle.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QRectF>
#include <QPointF>
#include <QPainterPath>
#include <QVariant>
#include <QList>

#define protected public
#define private public
#include "drawshape/drawItems/bzItems/cgraphicscutitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsitem.h"
#include "drawshape/drawItems/csizehandlerect.h"
#include "drawshape/globaldefine.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// attributions()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemAttributionsTest, ReturnsOneAttribution)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    auto attris = item.attributions();
    EXPECT_EQ(attris.size(), 1);
}

TEST(CGraphicsCutItemAttributionsTest, AttributionIsCutToolAttri)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    auto attris = item.attributions();
    ASSERT_FALSE(attris.isEmpty());
    // ECutToolAttri is defined in cattributeitemwidget.h
    EXPECT_EQ(attris.first().attri, DrawAttribution::ECutToolAttri);
}

TEST(CGraphicsCutItemAttributionsTest, AttributionVarContainsCutTypeAndSize)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    auto attris = item.attributions();
    ASSERT_FALSE(attris.isEmpty());
    QVariant var = attris.first().var;
    EXPECT_TRUE(var.canConvert<QList<QVariant>>());
    auto vars = var.value<QList<QVariant>>();
    EXPECT_EQ(vars.size(), 2);
}

// ---------------------------------------------------------------------------
// shape()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemShapeTest, ShapeMatchesRect)
{
    QRectF rect(10, 20, 100, 80);
    CGraphicsCutItem item(rect);
    QPainterPath path = item.shape();
    EXPECT_EQ(path.boundingRect(), rect);
}

TEST(CGraphicsCutItemShapeTest, ShapeIsNotEmpty)
{
    CGraphicsCutItem item(QRectF(0, 0, 50, 50));
    EXPECT_FALSE(item.shape().isEmpty());
}

// ---------------------------------------------------------------------------
// contains()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemContainsTest, ContainsPointInside)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_TRUE(item.contains(QPointF(50, 50)));
}

TEST(CGraphicsCutItemContainsTest, DoesNotContainPointOutside)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_FALSE(item.contains(QPointF(200, 200)));
}

TEST(CGraphicsCutItemContainsTest, ContainsPointOnEdge)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_TRUE(item.contains(QPointF(50, 0)));
}

// ---------------------------------------------------------------------------
// boundingRect()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemBoundingRectTest, EqualsRect)
{
    QRectF rect(10, 20, 100, 80);
    CGraphicsCutItem item(rect);
    EXPECT_EQ(item.boundingRect(), rect);
}

TEST(CGraphicsCutItemBoundingRectTest, DefaultConstructorEmptyRect)
{
    CGraphicsCutItem item;
    // Default-constructed points are (0,0), so rect is null
    QRectF r = item.boundingRect();
    EXPECT_TRUE(r.isNull());
}

// ---------------------------------------------------------------------------
// move()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemMoveTest, MovesRectByOffset)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.move(QPointF(0, 0), QPointF(10, 20));
    QRectF r = item.rect();
    EXPECT_EQ(r.x(), 10);
    EXPECT_EQ(r.y(), 20);
    EXPECT_EQ(r.width(), 100);
    EXPECT_EQ(r.height(), 100);
}

TEST(CGraphicsCutItemMoveTest, MoveByZeroIsNoOp)
{
    CGraphicsCutItem item(QRectF(10, 10, 100, 100));
    QPointF originalPos = item.rect().topLeft();
    item.move(QPointF(50, 50), QPointF(50, 50));
    EXPECT_EQ(item.rect().topLeft(), originalPos);
}

TEST(CGraphicsCutItemMoveTest, MoveNegativeOffset)
{
    CGraphicsCutItem item(QRectF(50, 50, 100, 100));
    item.move(QPointF(0, 0), QPointF(-10, -20));
    EXPECT_EQ(item.rect().x(), 40);
    EXPECT_EQ(item.rect().y(), 30);
}

// ---------------------------------------------------------------------------
// getHighLightPath()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemGetHighLightPathTest, ReturnsEmptyPath)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    QPainterPath path = item.getHighLightPath();
    EXPECT_TRUE(path.isEmpty());
}

// ---------------------------------------------------------------------------
// isPosPenetrable()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemIsPosPenetrableTest, AlwaysReturnsFalse)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_FALSE(item.isPosPenetrable(QPointF(50, 50)));
    EXPECT_FALSE(item.isPosPenetrable(QPointF(0, 0)));
    EXPECT_FALSE(item.isPosPenetrable(QPointF(-100, -100)));
}

// ---------------------------------------------------------------------------
// isFreeMode() / setIsFreeMode()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemFreeModeTest, DefaultIsFalse)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_FALSE(item.isFreeMode());
}

TEST(CGraphicsCutItemFreeModeTest, SetTrueReturnsTrue)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.setIsFreeMode(true);
    EXPECT_TRUE(item.isFreeMode());
}

TEST(CGraphicsCutItemFreeModeTest, SetFalseAfterTrueReturnsFalse)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.setIsFreeMode(true);
    item.setIsFreeMode(false);
    EXPECT_FALSE(item.isFreeMode());
}

// ---------------------------------------------------------------------------
// getRatioType()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemGetRatioTypeTest, DefaultIsCutFree)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_EQ(item.getRatioType(), cut_free);
}

TEST(CGraphicsCutItemGetRatioTypeTest, ReflectsMCutType)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.m_cutType = cut_1_1;
    EXPECT_EQ(item.getRatioType(), cut_1_1);
    item.m_cutType = cut_16_9;
    EXPECT_EQ(item.getRatioType(), cut_16_9);
}

// ---------------------------------------------------------------------------
// setSize()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemSetSizeTest, SetsWidthAndHeight)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.setSize(200, 150);
    EXPECT_EQ(item.rect().width(), 200);
    EXPECT_EQ(item.rect().height(), 150);
}

TEST(CGraphicsCutItemSetSizeTest, KeepsPosition)
{
    CGraphicsCutItem item(QRectF(10, 20, 100, 100));
    item.setSize(50, 60);
    EXPECT_EQ(item.rect().x(), 10);
    EXPECT_EQ(item.rect().y(), 20);
}

// ---------------------------------------------------------------------------
// setOriginalInitRect() / setOriginalRect() / originalRect()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemOriginalRectTest, DefaultOriginalRectIsEmpty)
{
    CGraphicsCutItem item;
    EXPECT_TRUE(item.originalRect().isNull());
}

TEST(CGraphicsCutItemOriginalRectTest, SetOriginalRectReturnsSameValue)
{
    CGraphicsCutItem item;
    QRectF rect(5, 10, 200, 150);
    item.setOriginalRect(rect);
    EXPECT_EQ(item.originalRect(), rect);
}

TEST(CGraphicsCutItemOriginalRectTest, ConstructorSetsOriginalRect)
{
    QRectF rect(0, 0, 100, 100);
    CGraphicsCutItem item(rect);
    EXPECT_EQ(item.originalRect(), rect);
}

TEST(CGraphicsCutItemOriginalInitRectTest, SetAndVerifyViaSetRatioTypeOriginal)
{
    CGraphicsCutItem item;
    QRectF rect(0, 0, 300, 200);
    item.setOriginalInitRect(rect);
    // Verify it was stored (access via private member)
    EXPECT_EQ(item.m_originalInitRect, rect);
}

// ---------------------------------------------------------------------------
// nodes()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemNodesTest, EmptyBeforeInitHandle)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_TRUE(item.nodes().isEmpty());
}

TEST(CGraphicsCutItemNodesTest, NonEmptyAfterInitHandle)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.initHandle();
    EXPECT_FALSE(item.nodes().isEmpty());
}

TEST(CGraphicsCutItemNodesTest, HasEightHandlesAfterInitHandle)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.initHandle();
    // LeftTop(0) through Left(7) = 8 handles
    EXPECT_EQ(item.nodes().size(), 8);
}

// ---------------------------------------------------------------------------
// initHandle()
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemInitHandleTest, CreatesHandles)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    EXPECT_EQ(item.m_handles.size(), 0);
    item.initHandle();
    EXPECT_EQ(item.m_handles.size(), 8);
}

TEST(CGraphicsCutItemInitHandleTest, SetsItemNotMovable)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.initHandle();
    EXPECT_FALSE(item.flags() & QGraphicsItem::ItemIsMovable);
}

TEST(CGraphicsCutItemInitHandleTest, SetsItemSelectable)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.initHandle();
    EXPECT_TRUE(item.flags() & QGraphicsItem::ItemIsSelectable);
}

TEST(CGraphicsCutItemInitHandleTest, SetsItemSendsGeometryChanges)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.initHandle();
    EXPECT_TRUE(item.flags() & QGraphicsItem::ItemSendsGeometryChanges);
}

TEST(CGraphicsCutItemInitHandleTest, HandlesHaveJustExitLogicAbility)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.initHandle();
    for (auto *handle : item.m_handles) {
        EXPECT_TRUE(handle->m_onlyLogicAblity);
    }
}

// ---------------------------------------------------------------------------
// setRect() boundary conditions (extending existing coverage)
// ---------------------------------------------------------------------------

TEST(CGraphicsCutItemSetRectTest, RejectsRectSmallerThanMin)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    QRectF original = item.rect();
    item.setRect(QRectF(0, 0, 5, 5));
    EXPECT_EQ(item.rect(), original);
}

TEST(CGraphicsCutItemSetRectTest, RejectsRectLargerThanMax)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    QRectF original = item.rect();
    item.setRect(QRectF(0, 0, 20000, 100));
    EXPECT_EQ(item.rect(), original);
}

TEST(CGraphicsCutItemSetRectTest, AcceptsMinBoundarySize)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.setRect(QRectF(0, 0, 10, 10));
    EXPECT_EQ(item.rect().width(), 10);
    EXPECT_EQ(item.rect().height(), 10);
}

TEST(CGraphicsCutItemSetRectTest, AcceptsMaxBoundarySize)
{
    CGraphicsCutItem item(QRectF(0, 0, 100, 100));
    item.setRect(QRectF(0, 0, 10000, 10000));
    EXPECT_EQ(item.rect().width(), 10000);
    EXPECT_EQ(item.rect().height(), 10000);
}
