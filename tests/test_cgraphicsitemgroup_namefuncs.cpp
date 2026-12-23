// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CGraphicsItemGroup name/count/type methods
 *
 * Target methods (5):
 *   name()           — returns the group's name
 *   setName()        — sets the group's name
 *   incLength()      — returns incremental length (always 0)
 *   count()          — returns direct child item count
 *   type()           — returns MgrType constant
 *
 * Source file:
 *   src/drawshape/drawItems/cgraphicsitemselectedmgr.cpp
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QGraphicsScene>

#define protected public
#define private public
#include "drawshape/drawItems/bzItems/cgraphicsitem.h"
#include "drawshape/drawItems/cgraphicsitemselectedmgr.h"
#include "drawshape/drawItems/bzItems/cgraphicsrectitem.h"
#include "drawshape/globaldefine.h"
#undef protected
#undef private

// =========================================================================
// CGraphicsItemGroup::name / setName
// =========================================================================

TEST(CGraphicsItemGroupNameFuncTest, DefaultNameIsEmpty)
{
    CGraphicsItemGroup group;
    EXPECT_TRUE(group.name().isEmpty());
}

TEST(CGraphicsItemGroupNameFuncTest, NameFromConstructor)
{
    CGraphicsItemGroup group(CGraphicsItemGroup::ENormalGroup, "myGroup");
    EXPECT_EQ(group.name().toStdString(), "myGroup");
}

TEST(CGraphicsItemGroupNameFuncTest, SetNameUpdatesName)
{
    CGraphicsItemGroup group;
    group.setName("renamed");
    EXPECT_EQ(group.name().toStdString(), "renamed");
}

TEST(CGraphicsItemGroupNameFuncTest, SetNameEmptyString)
{
    CGraphicsItemGroup group(CGraphicsItemGroup::ENormalGroup, "initial");
    group.setName("");
    EXPECT_TRUE(group.name().isEmpty());
}

TEST(CGraphicsItemGroupNameFuncTest, SetNameOverwrite)
{
    CGraphicsItemGroup group(CGraphicsItemGroup::ENormalGroup, "first");
    group.setName("second");
    EXPECT_EQ(group.name().toStdString(), "second");
}

// =========================================================================
// CGraphicsItemGroup::incLength
// =========================================================================

TEST(CGraphicsItemGroupIncLengthTest, ReturnsZero)
{
    CGraphicsItemGroup group;
    EXPECT_EQ(group.incLength(), 0.0);
}

TEST(CGraphicsItemGroupIncLengthTest, ReturnsZeroAfterAdd)
{
    CGraphicsItemGroup group;
    CGraphicsRectItem *rect = new CGraphicsRectItem(QRectF(0, 0, 100, 100));
    group.add(rect);
    EXPECT_EQ(group.incLength(), 0.0);
    delete rect;
}

// =========================================================================
// CGraphicsItemGroup::count
// =========================================================================

TEST(CGraphicsItemGroupCountTest, EmptyGroupReturnsZero)
{
    CGraphicsItemGroup group;
    EXPECT_EQ(group.count(), 0);
}

TEST(CGraphicsItemGroupCountTest, AfterAddReturnsOne)
{
    CGraphicsItemGroup group;
    CGraphicsRectItem *rect = new CGraphicsRectItem(QRectF(0, 0, 100, 100));
    group.add(rect);
    EXPECT_EQ(group.count(), 1);
    delete rect;
}

TEST(CGraphicsItemGroupCountTest, AfterMultipleAddsReturnsCount)
{
    CGraphicsItemGroup group;
    CGraphicsRectItem *r1 = new CGraphicsRectItem(QRectF(0, 0, 100, 100));
    CGraphicsRectItem *r2 = new CGraphicsRectItem(QRectF(0, 0, 50, 50));
    CGraphicsRectItem *r3 = new CGraphicsRectItem(QRectF(0, 0, 25, 25));
    group.add(r1);
    group.add(r2);
    group.add(r3);
    EXPECT_EQ(group.count(), 3);
    delete r1;
    delete r2;
    delete r3;
}

// =========================================================================
// CGraphicsItemGroup::type
// =========================================================================

TEST(CGraphicsItemGroupTypeTest, ReturnsMgrType)
{
    CGraphicsItemGroup group;
    EXPECT_EQ(group.type(), MgrType);
}

TEST(CGraphicsItemGroupTypeTest, TypeIsConsistentAcrossGroupTypes)
{
    CGraphicsItemGroup normalGroup(CGraphicsItemGroup::ENormalGroup);
    CGraphicsItemGroup selectGroup(CGraphicsItemGroup::ESelectGroup);
    CGraphicsItemGroup virRootGroup(CGraphicsItemGroup::EVirRootGroup);
    EXPECT_EQ(normalGroup.type(), MgrType);
    EXPECT_EQ(selectGroup.type(), MgrType);
    EXPECT_EQ(virRootGroup.type(), MgrType);
}
