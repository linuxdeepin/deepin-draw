// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for untested methods of CEllipseTool, CTriangleTool, CRectTool,
 * CPolygonTool, and CPolygonalStarTool.
 *
 * Source files:
 *   src/drawshape/drawTools/cellipsetool.cpp
 *   src/drawshape/drawTools/ctriangletool.cpp
 *   src/drawshape/drawTools/crecttool.cpp
 *   src/drawshape/drawTools/cpolygontool.cpp
 *   src/drawshape/drawTools/cpolygonalstartool.cpp
 *
 * Target methods (not covered by existing testItems/ tests which only
 * exercise toolCreatItemUpdate):
 *   - attributions()
 *   - initToolButton()
 *   - cursor()
 *   - toolCreatItemFinish()
 *   - creatItem()
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QPointF>
#include <QCursor>
#include <QPixmap>
#include <QEvent>
#include <memory>

#define protected public
#define private public
#include "drawshape/drawTools/cellipsetool.h"
#include "drawshape/drawTools/ctriangletool.h"
#include "drawshape/drawTools/crecttool.h"
#include "drawshape/drawTools/cpolygontool.h"
#include "drawshape/drawTools/cpolygonalstartool.h"
#include "drawshape/drawTools/cdrawtoolfactory.h"
#include "drawshape/drawTools/idrawtool.h"
#include "drawshape/drawTools/idrawtoolevent.h"
#include "drawshape/drawItems/bzItems/cgraphicsellipseitem.h"
#include "drawshape/drawItems/bzItems/cgraphicstriangleitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsrectitem.h"
#include "drawshape/drawItems/bzItems/cgraphicspolygonitem.h"
#include "drawshape/drawItems/bzItems/cgraphicspolygonalstaritem.h"
#include "drawshape/drawItems/bzItems/cgraphicsitem.h"
#include "drawshape/globaldefine.h"
#include "drawshape/cdrawscene.h"
#include "publicApi.h"
#undef protected
#undef private

// =========================================================================
// Helpers
// =========================================================================

static PageScene *getTestScene()
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    auto *page = board->currentPage();
    return page ? page->scene() : nullptr;
}

static CDrawToolEvent makeMouseEvent(QEvent::Type type, QPointF scenePos,
                                     PageScene *scene, Qt::MouseButton btn = Qt::LeftButton,
                                     Qt::KeyboardModifiers mods = Qt::NoModifier)
{
    auto *me = new QMouseEvent(type, scenePos, scenePos, scenePos, btn, btn, mods);
    CDrawToolEvent e = CDrawToolEvent::fromQEvent_single(me, scene);
    e._pos[CDrawToolEvent::EScenePos] = scenePos;
    return e;
}

// =========================================================================
// CEllipseTool
// =========================================================================

TEST(CEllipseToolAttributionsTest, ReturnsThreeAttributeItems)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    CEllipseTool *tool = new CEllipseTool();
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);
    DrawAttribution::SAttrisList result = tool->attributions();
    EXPECT_EQ(result.size(), 3);
    delete tool;
}

TEST(CEllipseToolInitToolButtonTest, ReturnsNonNullCheckableButton)
{
    CEllipseTool *tool = new CEllipseTool();
    QAbstractButton *btn = tool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_TRUE(btn->isCheckable());
    EXPECT_FALSE(btn->toolTip().isEmpty());
    delete btn;
    delete tool;
}

TEST(CEllipseToolCursorTest, ReturnsValidCursor)
{
    CEllipseTool *tool = new CEllipseTool();
    QCursor cur = tool->cursor();
    SUCCEED(); // cursor() does not crash
    delete tool;
}

TEST(CEllipseToolCreatItemTest, LeftButtonCreatesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CEllipseTool *tool = new CEllipseTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_NE(item, nullptr);
    if (item) scene->removeCItem(item, true);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CEllipseToolCreatItemTest, RightButtonReturnsNullptr)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CEllipseTool *tool = new CEllipseTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CEllipseToolToolCreatItemFinishTest, NullPInfoNoCrash)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CEllipseTool *tool = new CEllipseTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    tool->toolCreatItemFinish(&event, nullptr);
    SUCCEED();
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CEllipseToolToolCreatItemFinishTest, NotMovedRemovesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CEllipseTool *tool = new CEllipseTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsEllipseItem(50, 50, 0, 0);
    scene->addCItem(item);
    ASSERT_EQ(scene->getBzItems().count(), 1);

    CDrawToolEvent event(QPointF(50, 50), QPointF(50, 50), QPointF(50, 50), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(50, 50);
    info.businessItem = item;
    info._scene = scene;
    info._moved = false;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CEllipseToolToolCreatItemFinishTest, MovedSelectsItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CEllipseTool *tool = new CEllipseTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsEllipseItem(0, 0, 100, 100);
    scene->addCItem(item);
    ASSERT_NE(item->scene(), nullptr);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(0, 0);
    info.businessItem = item;
    info._scene = scene;
    info._moved = true;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, item);
    EXPECT_TRUE(scene->selectedItems().contains(item));
    delete tool;
    scene->removeCItem(item, true);
    drawApp->setCurrentTool(selection);
}

// =========================================================================
// CTriangleTool
// =========================================================================

TEST(CTriangleToolAttributionsTest, ReturnsThreeAttributeItems)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    CTriangleTool *tool = new CTriangleTool();
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);
    DrawAttribution::SAttrisList result = tool->attributions();
    EXPECT_EQ(result.size(), 3);
    delete tool;
}

TEST(CTriangleToolInitToolButtonTest, ReturnsNonNullCheckableButton)
{
    CTriangleTool *tool = new CTriangleTool();
    QAbstractButton *btn = tool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_TRUE(btn->isCheckable());
    EXPECT_FALSE(btn->toolTip().isEmpty());
    delete btn;
    delete tool;
}

TEST(CTriangleToolCursorTest, ReturnsValidCursor)
{
    CTriangleTool *tool = new CTriangleTool();
    QCursor cur = tool->cursor();
    SUCCEED(); // cursor() does not crash
    delete tool;
}

TEST(CTriangleToolCreatItemTest, LeftButtonCreatesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CTriangleTool *tool = new CTriangleTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_NE(item, nullptr);
    if (item) scene->removeCItem(item, true);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CTriangleToolCreatItemTest, RightButtonReturnsNullptr)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CTriangleTool *tool = new CTriangleTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CTriangleToolToolCreatItemFinishTest, NullPInfoNoCrash)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CTriangleTool *tool = new CTriangleTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    tool->toolCreatItemFinish(&event, nullptr);
    SUCCEED();
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CTriangleToolToolCreatItemFinishTest, NotMovedRemovesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CTriangleTool *tool = new CTriangleTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsTriangleItem(50, 50, 1, 1);
    scene->addCItem(item);
    ASSERT_EQ(scene->getBzItems().count(), 1);

    CDrawToolEvent event(QPointF(50, 50), QPointF(50, 50), QPointF(50, 50), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(50, 50);
    info.businessItem = item;
    info._scene = scene;
    info._moved = false;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CTriangleToolToolCreatItemFinishTest, MovedSelectsItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CTriangleTool *tool = new CTriangleTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsTriangleItem(0, 0, 100, 100);
    scene->addCItem(item);
    ASSERT_NE(item->scene(), nullptr);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(0, 0);
    info.businessItem = item;
    info._scene = scene;
    info._moved = true;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, item);
    EXPECT_TRUE(scene->selectedItems().contains(item));
    delete tool;
    scene->removeCItem(item, true);
    drawApp->setCurrentTool(selection);
}

// =========================================================================
// CRectTool
// =========================================================================

TEST(CRectToolAttributionsTest, ReturnsFourAttributeItems)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    CRectTool *tool = new CRectTool();
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);
    DrawAttribution::SAttrisList result = tool->attributions();
    EXPECT_EQ(result.size(), 4);
    delete tool;
}

TEST(CRectToolInitToolButtonTest, ReturnsNonNullCheckableButton)
{
    CRectTool *tool = new CRectTool();
    QAbstractButton *btn = tool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_TRUE(btn->isCheckable());
    EXPECT_FALSE(btn->toolTip().isEmpty());
    delete btn;
    delete tool;
}

TEST(CRectToolCursorTest, ReturnsValidCursor)
{
    CRectTool *tool = new CRectTool();
    QCursor cur = tool->cursor();
    SUCCEED(); // cursor() does not crash
    delete tool;
}

TEST(CRectToolCreatItemTest, LeftButtonCreatesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CRectTool *tool = new CRectTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_NE(item, nullptr);
    if (item) scene->removeCItem(item, true);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CRectToolCreatItemTest, RightButtonReturnsNullptr)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CRectTool *tool = new CRectTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CRectToolToolCreatItemFinishTest, NullPInfoNoCrash)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CRectTool *tool = new CRectTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    tool->toolCreatItemFinish(&event, nullptr);
    SUCCEED();
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CRectToolToolCreatItemFinishTest, NotMovedRemovesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CRectTool *tool = new CRectTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsRectItem(50, 50, 0, 0);
    scene->addCItem(item);
    ASSERT_EQ(scene->getBzItems().count(), 1);

    CDrawToolEvent event(QPointF(50, 50), QPointF(50, 50), QPointF(50, 50), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(50, 50);
    info.businessItem = item;
    info._scene = scene;
    info._moved = false;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CRectToolToolCreatItemFinishTest, MovedSelectsItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CRectTool *tool = new CRectTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsRectItem(0, 0, 100, 100);
    scene->addCItem(item);
    ASSERT_NE(item->scene(), nullptr);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(0, 0);
    info.businessItem = item;
    info._scene = scene;
    info._moved = true;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, item);
    EXPECT_TRUE(scene->selectedItems().contains(item));
    delete tool;
    scene->removeCItem(item, true);
    drawApp->setCurrentTool(selection);
}

// =========================================================================
// CPolygonTool
// =========================================================================

TEST(CPolygonToolAttributionsTest, ReturnsFiveAttributeItems)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    CPolygonTool *tool = new CPolygonTool();
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);
    DrawAttribution::SAttrisList result = tool->attributions();
    EXPECT_EQ(result.size(), 5);
    delete tool;
}

TEST(CPolygonToolInitToolButtonTest, ReturnsNonNullCheckableButton)
{
    CPolygonTool *tool = new CPolygonTool();
    QAbstractButton *btn = tool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_TRUE(btn->isCheckable());
    EXPECT_FALSE(btn->toolTip().isEmpty());
    delete btn;
    delete tool;
}

TEST(CPolygonToolCursorTest, ReturnsValidCursor)
{
    CPolygonTool *tool = new CPolygonTool();
    QCursor cur = tool->cursor();
    SUCCEED(); // cursor() does not crash
    delete tool;
}

TEST(CPolygonToolCreatItemTest, LeftButtonCreatesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonTool *tool = new CPolygonTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_NE(item, nullptr);
    if (item) scene->removeCItem(item, true);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonToolCreatItemTest, RightButtonReturnsNullptr)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonTool *tool = new CPolygonTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonToolToolCreatItemFinishTest, NullPInfoNoCrash)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonTool *tool = new CPolygonTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    tool->toolCreatItemFinish(&event, nullptr);
    SUCCEED();
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonToolToolCreatItemFinishTest, NotMovedRemovesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonTool *tool = new CPolygonTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsPolygonItem(5, 50, 50, 0, 0);
    scene->addCItem(item);
    ASSERT_EQ(scene->getBzItems().count(), 1);

    CDrawToolEvent event(QPointF(50, 50), QPointF(50, 50), QPointF(50, 50), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(50, 50);
    info.businessItem = item;
    info._scene = scene;
    info._moved = false;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonToolToolCreatItemFinishTest, MovedSelectsItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonTool *tool = new CPolygonTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsPolygonItem(5, 0, 0, 100, 100);
    scene->addCItem(item);
    ASSERT_NE(item->scene(), nullptr);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(0, 0);
    info.businessItem = item;
    info._scene = scene;
    info._moved = true;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, item);
    EXPECT_TRUE(scene->selectedItems().contains(item));
    delete tool;
    scene->removeCItem(item, true);
    drawApp->setCurrentTool(selection);
}

// =========================================================================
// CPolygonalStarTool
// =========================================================================

TEST(CPolygonalStarToolAttributionsTest, ReturnsSixAttributeItems)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);
    DrawAttribution::SAttrisList result = tool->attributions();
    EXPECT_EQ(result.size(), 6);
    delete tool;
}

TEST(CPolygonalStarToolInitToolButtonTest, ReturnsNonNullCheckableButton)
{
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    QAbstractButton *btn = tool->initToolButton();
    ASSERT_NE(btn, nullptr);
    EXPECT_TRUE(btn->isCheckable());
    EXPECT_FALSE(btn->toolTip().isEmpty());
    delete btn;
    delete tool;
}

TEST(CPolygonalStarToolCursorTest, ReturnsValidCursor)
{
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    QCursor cur = tool->cursor();
    SUCCEED(); // cursor() does not crash
    delete tool;
}

TEST(CPolygonalStarToolCreatItemTest, LeftButtonCreatesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_NE(item, nullptr);
    if (item) scene->removeCItem(item, true);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonalStarToolCreatItemTest, RightButtonReturnsNullptr)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonalStarToolToolCreatItemFinishTest, NullPInfoNoCrash)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    tool->setDrawBoard(board);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    tool->toolCreatItemFinish(&event, nullptr);
    SUCCEED();
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonalStarToolToolCreatItemFinishTest, NotMovedRemovesItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsPolygonalStarItem();
    scene->addCItem(item);
    ASSERT_EQ(scene->getBzItems().count(), 1);

    CDrawToolEvent event(QPointF(50, 50), QPointF(50, 50), QPointF(50, 50), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(50, 50);
    info.businessItem = item;
    info._scene = scene;
    info._moved = false;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, nullptr);
    delete tool;
    drawApp->setCurrentTool(selection);
}

TEST(CPolygonalStarToolToolCreatItemFinishTest, MovedSelectsItem)
{
    PageScene *scene = getTestScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    CPolygonalStarTool *tool = new CPolygonalStarTool();
    tool->setDrawBoard(board);

    auto *item = new CGraphicsPolygonalStarItem();
    item->setRect(QRectF(0, 0, 100, 100));
    scene->addCItem(item);
    ASSERT_NE(item->scene(), nullptr);

    CDrawToolEvent event(QPointF(100, 100), QPointF(100, 100), QPointF(100, 100), scene);
    IDrawTool::ITERecordInfo info;
    info._startPos = QPointF(0, 0);
    info.businessItem = item;
    info._scene = scene;
    info._moved = true;

    tool->toolCreatItemFinish(&event, &info);
    EXPECT_EQ(info.businessItem, item);
    EXPECT_TRUE(scene->selectedItems().contains(item));
    delete tool;
    scene->removeCItem(item, true);
    drawApp->setCurrentTool(selection);
}
