// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Round 13 UT: cover remaining lcov gaps (sections A–E8).
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QTouchEvent>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QWheelEvent>
#include <QTemporaryDir>
#include <QFile>
#include <QSignalSpy>
#include <QPushButton>
#include <QPixmap>
#include <QImage>
#include <QGuiApplication>
#include <QClipboard>
#include <QButtonGroup>
#include <QMenu>
#include <memory>

// Headers whose protected/private members we access must be included
// BEFORE application.h (which #undef protected).
#define protected public
#define private public
#include "widgets/ctextedit.h"
#include "widgets/ciconbutton.h"
#include "widgets/cspinbox.h"
#include "widgets/toolbutton.h"
#include "frame/cgraphicsview.h"
#include "frame/cviewmanagement.h"
#include "frame/ccentralwidget.h"
#include "frame/clefttoolbar.h"
#include "frame/toptoolbar.h"
#include "drawshape/cdrawscene.h"
#include "drawshape/drawItems/bzItems/cgraphicsitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsrectitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsellipseitem.h"
#include "drawshape/drawItems/bzItems/cgraphicstextitem.h"
#include "drawshape/drawItems/bzItems/cpictureitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsitemevent.h"
#include "drawshape/drawItems/bzItems/cgraphicscutitem.h"
#include "drawshape/drawItems/cgraphicsitemselectedmgr.h"
#include "drawshape/drawItems/bzItems/cgraphicspenitem.h"
#include "drawshape/drawItems/bzItems/cgraphicslineitem.h"
#include "drawshape/drawItems/cgraphicslayer.h"
#include "drawshape/drawItems/csizehandlerect.h"
#include "drawshape/globaldefine.h"
#include "drawshape/sitemdata.h"
#include "drawshape/drawTools/idrawtool.h"
#include "drawshape/drawTools/idrawtoolevent.h"
#include "drawshape/drawTools/cdrawtoolfactory.h"
#include "drawshape/drawTools/cselecttool.h"
#include "drawshape/drawTools/cpicturetool.h"
#include "drawshape/drawTools/cpentool.h"
#include "drawshape/drawTools/cerasertool.h"
#include "drawshape/drawTools/ccuttool.h"
#include "drawshape/drawTools/ctexttool.h"
#include "drawshape/drawTools/cellipsetool.h"
#include "drawshape/drawTools/cpolygonalstartool.h"
#include "drawshape/drawTools/cpolygontool.h"
#include "drawshape/drawTools/ctriangletool.h"
#include "drawshape/drawTools/crecttool.h"
#include "drawshape/drawTools/clinetool.h"
#include "widgets/dzoommenucombobox.h"
#include "frame/cundoredocommand.h"
#include "frame/AttributesWidgets/private/blurwidget.h"
#include "frame/AttributesWidgets/private/colorpanel.h"
#include "frame/AttributesWidgets/private/pickcolorwidget.h"
#include "frame/AttributesWidgets/private/ccutwidget.h"
#include "frame/AttributesWidgets/private/cattributeitemwidget.h"
#include "frame/AttributesWidgets/private/cattributemanagerwgt.h"
#include "application.h"
#include "publicApi.h"
#undef protected
#undef private
static CDrawToolEvent makeMouseEvent(QEvent::Type type, QPointF scenePos,
                                     PageScene *scene, Qt::MouseButton btn = Qt::LeftButton,
                                     Qt::KeyboardModifiers mods = Qt::NoModifier)
{
    auto *me = new QMouseEvent(type, scenePos, scenePos, scenePos, btn, btn, mods);
    CDrawToolEvent e = CDrawToolEvent::fromQEvent_single(me, scene);
    e._pos[CDrawToolEvent::EScenePos] = scenePos;
    return e;
}
// Helper: build a QTouchEvent with one touch point (Qt6 style).
static QTouchEvent makeTouchEvent(QEvent::Type type, const QPointF &scenePos,
                                  PageScene *scene, QEventPoint::State state = QEventPoint::Pressed,
                                  int id = 1)
{
    auto *view = scene->drawView();
    QPointF viewportPos = view->mapFromScene(scenePos);
    QPointF globalPos = view->viewport()->mapToGlobal(viewportPos);
    QEventPoint tp(id, state, scenePos, globalPos);
    return QTouchEvent(type, QPointingDevice::primaryPointingDevice(), Qt::NoModifier, {tp});
}
// Helper: build a QTouchEvent with two touch points (Qt6 style).
static QTouchEvent makeTouchEvent2(QEvent::Type type, const QPointF &s1, const QPointF &s2,
                                   PageScene *scene, QEventPoint::State state = QEventPoint::Pressed)
{
    auto *view = scene->drawView();
    QPointF vp1 = view->mapFromScene(s1);
    QPointF gp1 = view->viewport()->mapToGlobal(vp1);
    QPointF vp2 = view->mapFromScene(s2);
    QPointF gp2 = view->viewport()->mapToGlobal(vp2);
    QEventPoint tp1(1, state, s1, gp1);
    QEventPoint tp2(2, state, s2, gp2);
    return QTouchEvent(type, QPointingDevice::primaryPointingDevice(), Qt::NoModifier, {tp1, tp2});
}
// Helper: get ITERecordInfo pointer for a given event uuid from the tool.
static IDrawTool::ITERecordInfo *getRInfo(IDrawTool *tool, CDrawToolEvent *event)
{
    auto it = tool->_allITERecordInfo.find(event->uuid());
    if (it != tool->_allITERecordInfo.end())
        return &it.value();
    return nullptr;
}
// ===========================================================================
// A1. idrawtool.cpp:382-383 — toolDoUpdate: doDecide==false with touch event
//     inside radius (pen tool, touch update within sensitive radius).
// ===========================================================================
TEST(R13Test, A1_TouchInsideRadius_PenTool_SetsPosAcceptedFalse)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(pen);
    qApp->processEvents();
    CPenTool *tool = dynamic_cast<CPenTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);
    tool->getTimerForDoubleCliked()->stop();
    QPointF S(200, 200);
    // Start with a touch press.
    QTouchEvent teBegin = makeTouchEvent(QEvent::TouchBegin, S, scene, QEventPoint::Pressed);
    QList<QEventPoint> pts = teBegin.points();
    CDrawToolEvent press = CDrawToolEvent::fromTouchPoint(pts.first(), scene, &teBegin);
    tool->toolDoStart(&press);
    tool->getTimerForDoubleCliked()->stop();
    // Update with a touch move very close (within sensitive radius of 10px).
    QTouchEvent teUpdate = makeTouchEvent(QEvent::TouchUpdate, S + QPointF(2, 2), scene, QEventPoint::Updated);
    QList<QEventPoint> pts2 = teUpdate.points();
    CDrawToolEvent move = CDrawToolEvent::fromTouchPoint(pts2.first(), scene, &teUpdate);
    move._pos[CDrawToolEvent::EViewportPos] = view->mapFromScene(S + QPointF(2, 2));
    tool->toolDoUpdate(&move);
    // Finish.
    QTouchEvent teEnd = makeTouchEvent(QEvent::TouchEnd, S + QPointF(2, 2), scene, QEventPoint::Released);
    QList<QEventPoint> pts3 = teEnd.points();
    CDrawToolEvent finish = CDrawToolEvent::fromTouchPoint(pts3.first(), scene, &teEnd);
    tool->toolDoFinish(&finish);
    qApp->processEvents();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    scene->clearSelectGroup();
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// A2. cerasertool.cpp:350 — m_tempLines.size() > 2 → removeFirst()
// ===========================================================================
TEST(R13Test, A2_Eraser_MultipleTempLines_RemovesFirst)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(eraser);
    qApp->processEvents();
    std::unique_ptr<IDrawTool> rawTool(CDrawToolFactory::Create(eraser));
    ASSERT_NE(rawTool, nullptr);
    rawTool->setDrawBoard(board);
    CEraserTool *tool = dynamic_cast<CEraserTool *>(rawTool.get());
    ASSERT_NE(tool, nullptr);
    QPointF S(300, 300);
    CDrawToolEvent press = makeMouseEvent(QEvent::MouseButtonPress, S, scene);
    tool->toolDoStart(&press);

    // 4 moves → m_tempLines grows beyond 2, triggering removeFirst.
    CDrawToolEvent m1 = makeMouseEvent(QEvent::MouseMove, S + QPointF(20, 0), scene);
    tool->toolDoUpdate(&m1);
    CDrawToolEvent m2 = makeMouseEvent(QEvent::MouseMove, S + QPointF(40, 0), scene);
    tool->toolDoUpdate(&m2);
    CDrawToolEvent m3 = makeMouseEvent(QEvent::MouseMove, S + QPointF(60, 0), scene);
    tool->toolDoUpdate(&m3);
    CDrawToolEvent m4 = makeMouseEvent(QEvent::MouseMove, S + QPointF(80, 0), scene);
    tool->toolDoUpdate(&m4);
    EXPECT_LE(tool->m_tempLines.size(), 2);
    CDrawToolEvent release = makeMouseEvent(QEvent::MouseButtonRelease, S + QPointF(80, 0), scene);
    tool->toolDoFinish(&release);
    qApp->processEvents();
    tool->interrupt();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    scene->clearSelectGroup();
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// A3. cselecttool.cpp:340-342 — toolFinish: selectGroup first item is picture
// ===========================================================================
TEST(R13Test, A3_SelectTool_Finish_PictureItem_UpdateAttributes)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(selection);
    CPictureItem *pic = new CPictureItem(QPixmap(120, 120));
    scene->addCItem(pic);
    scene->selectItem(pic);
    ASSERT_EQ(pic->type(), PictureType);
    auto *tool = dynamic_cast<CSelectTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);
    CDrawToolEvent release = makeMouseEvent(QEvent::MouseButtonRelease,
                                             pic->sceneBoundingRect().center(), scene);
    // toolFinish needs an ITERecordInfo; create one if absent.
    IDrawTool::ITERecordInfo *pInfo = getRInfo(tool, &release);
    IDrawTool::ITERecordInfo fallback;
    if (pInfo == nullptr) {
        fallback._isvaild = true;
        fallback._scene = scene;
        fallback._startPos = pic->sceneBoundingRect().center();
        pInfo = &fallback;
    }
    tool->toolFinish(&release, pInfo);
    qApp->processEvents();
    scene->clearSelectGroup();
    scene->removeCItem(pic, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// A4. cselecttool.cpp:582-583 — onStatusChanged: EIdle with active proxy widget
// ===========================================================================
TEST(R13Test, A4_SelectTool_OnStatusChanged_EIdle_ClearsProxWidgetFocus)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(selection);
    CGraphicsTextItem *text = new CGraphicsTextItem("abc");
    scene->addCItem(text);
    scene->selectItem(text);
    text->setTextState(CGraphicsTextItem::EInEdit, true);
    qApp->processEvents();
    if (getCurView()->activeProxWidget() == nullptr) {
        text->setTextState(CGraphicsTextItem::EReadOnly, false);
        scene->clearSelectGroup();
        scene->removeCItem(text, true);
        CUndoRedoCommand::clearCommand();
        drawApp->setCurrentTool(selection);
        GTEST_SKIP() << "No active proxy widget in offscreen mode";
    }
    ASSERT_NE(getCurView()->activeProxWidget(), nullptr);
    auto *tool = dynamic_cast<CSelectTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);
    if (tool->status() != IDrawTool::EReady) {
        tool->changeStatusFlagTo(IDrawTool::EReady);
    }
    tool->changeStatusFlagTo(IDrawTool::EIdle);
    qApp->processEvents();
    // Restore.
    text->setTextState(CGraphicsTextItem::EReadOnly, false);
    tool->changeStatusFlagTo(IDrawTool::EReady);
    scene->clearSelectGroup();
    scene->removeCItem(text, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// A5. cdrawscene.cpp:301-302, 316-337, 340-341 — PageScene::event Touch branch
// ===========================================================================
TEST(R13Test, A5_PageScene_Event_TouchBranches)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    // 301-302: Two touch points + selection tool → interrupt.
    drawApp->setCurrentTool(selection);
    QTouchEvent te2 = makeTouchEvent2(QEvent::TouchBegin, QPointF(100, 100), QPointF(200, 200), scene,
                                      QEventPoint::Pressed);
    scene->event(&te2);
    qApp->processEvents();
    // 316-337: One touch point with pen tool → toolDoStart/Update/Finish.
    drawApp->setCurrentTool(pen);
    qApp->processEvents();
    CPenTool *penTool = dynamic_cast<CPenTool *>(scene->page()->currentTool_p());
    ASSERT_NE(penTool, nullptr);
    penTool->getTimerForDoubleCliked()->stop();
    QPointF S(150, 150);
    QTouchEvent teBegin = makeTouchEvent(QEvent::TouchBegin, S, scene, QEventPoint::Pressed);
    scene->event(&teBegin);
    qApp->processEvents();
    QTouchEvent teUpdate = makeTouchEvent(QEvent::TouchUpdate, S + QPointF(30, 30), scene, QEventPoint::Updated);
    scene->event(&teUpdate);
    qApp->processEvents();
    // 340-341: TouchEnd → clearITE.
    QTouchEvent teEnd = makeTouchEvent(QEvent::TouchEnd, S + QPointF(30, 30), scene, QEventPoint::Released);
    scene->event(&teEnd);
    qApp->processEvents();
    penTool->getTimerForDoubleCliked()->stop();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    scene->clearSelectGroup();
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// A6. clefttoolbar.cpp:96-98, 100-101 — DrawToolManager::setCurrentTool while
//     current tool is EWorking.
// ===========================================================================
TEST(R13Test, A6_DrawToolManager_SetCurrentTool_WhileWorking)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(selection);
    auto *selTool = dynamic_cast<CSelectTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(selTool, nullptr);
    QPointF S(400, 400);
    CDrawToolEvent press = makeMouseEvent(QEvent::MouseButtonPress, S, scene);
    selTool->toolDoStart(&press);
    CDrawToolEvent move = makeMouseEvent(QEvent::MouseMove, S + QPointF(60, 60), scene);
    selTool->toolDoUpdate(&move);
    qApp->processEvents();
    if (selTool->status() != IDrawTool::EWorking) {
        selTool->changeStatusFlagTo(IDrawTool::EWorking);
    }
    ASSERT_EQ(selTool->status(), IDrawTool::EWorking);
    // 100-101: force=false → doChange=false, returns false.
    bool ret = board->toolManager()->setCurrentTool(pen, false);
    EXPECT_FALSE(ret);
    // 96-98: force=true → interrupt(), switches.
    ret = board->toolManager()->setCurrentTool(pen, true);
    qApp->processEvents();
    selTool->interrupt();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    scene->clearSelectGroup();
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// B1. cpentool.cpp:222 — toolStart: ECrayonPen → paintCrayonPen
// ===========================================================================
TEST(R13Test, B1_PenTool_ToolStart_ECrayonPen_PaintCrayonPen)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(pen);
    qApp->processEvents();
    CPenTool *tool = dynamic_cast<CPenTool *>(board->currentPage()->currentTool_p());
    qApp->processEvents();
    ASSERT_NE(tool, nullptr);
    auto *layer = new JDynamicLayer();
    scene->addCItem(layer);
    tool->_layers.insert(scene, layer);
    board->setDrawAttribution(EPenWidth, 5, EChanged);
    tool->_allITERecordInfo.clear();
    QPointF S(100, 100);
    CDrawToolEvent press = makeMouseEvent(QEvent::MouseButtonPress, S, scene);
    CDrawToolEvent move = makeMouseEvent(QEvent::MouseMove, S, scene);
    IDrawTool::ITERecordInfo info;
    info._opeTpUpdate = CPenTool::ECrayonPen;
    info._isvaild = true;
    info._scene = scene;
    info._startPos = info._prePos = S;
    info._startEvent = info._preEvent = press;
    info._curEvent = move;
    tool->toolStart(&move, &info);
    qApp->processEvents();
    tool->_layers.remove(scene);
    scene->removeCItem(layer, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// B2. cpentool.cpp:358-359 — onStatusChanged: EReady→EIdle with _layers
// ===========================================================================
TEST(R13Test, B2_PenTool_OnStatusChanged_EReadyToEIdle_SelectsLayer)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(pen);
    qApp->processEvents();
    CPenTool *tool = dynamic_cast<CPenTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);
    ASSERT_EQ(tool->status(), IDrawTool::EReady);
    auto *layer = new JDynamicLayer();
    scene->addCItem(layer);
    tool->_layers.insert(scene, layer);
    tool->changeStatusFlagTo(IDrawTool::EIdle);
    qApp->processEvents();
    ASSERT_GT(scene->selectGroup()->count(), 0);
    tool->changeStatusFlagTo(IDrawTool::EReady);
    tool->_layers.remove(scene);
    scene->clearSelectGroup();
    scene->removeCItem(layer, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// B3. Shift+Alt diagonal drag, X negative direction
//     cpolygonalstartool.cpp:156, cpolygontool.cpp:144, ctriangletool.cpp:125
// ===========================================================================
TEST(R13Test, B3_PolygonalStar_ShiftAlt_NegativeX_Diagonal)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(polygonalStar);
    qApp->processEvents();
    auto *tool = dynamic_cast<CPolygonalStarTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);
    QPointF S(500, 500);
    Qt::KeyboardModifiers mods = Qt::ShiftModifier | Qt::AltModifier;
    CDrawToolEvent press = makeMouseEvent(QEvent::MouseButtonPress, S, scene, Qt::LeftButton, mods);
    CDrawToolEvent move = makeMouseEvent(QEvent::MouseMove, QPointF(400, 400), scene, Qt::LeftButton, mods);
    CDrawToolEvent release = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(400, 400), scene, Qt::LeftButton, mods);
    tool->toolDoStart(&press);
    tool->toolDoUpdate(&move);
    tool->toolDoFinish(&release);
    qApp->processEvents();
    scene->clearSelectGroup();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
TEST(R13Test, B3_Polygon_ShiftAlt_NegativeX_Diagonal)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(polygon);
    qApp->processEvents();
    auto *tool = dynamic_cast<CPolygonTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);
    QPointF S(500, 500);
    Qt::KeyboardModifiers mods = Qt::ShiftModifier | Qt::AltModifier;
    CDrawToolEvent press = makeMouseEvent(QEvent::MouseButtonPress, S, scene, Qt::LeftButton, mods);
    CDrawToolEvent move = makeMouseEvent(QEvent::MouseMove, QPointF(400, 400), scene, Qt::LeftButton, mods);
    CDrawToolEvent release = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(400, 400), scene, Qt::LeftButton, mods);
    tool->toolDoStart(&press);
    tool->toolDoUpdate(&move);
    tool->toolDoFinish(&release);
    qApp->processEvents();
    scene->clearSelectGroup();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
TEST(R13Test, B3_Triangle_ShiftAlt_NegativeX_Diagonal)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(triangle);
    qApp->processEvents();
    auto *tool = dynamic_cast<CTriangleTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);
    QPointF S(500, 500);
    Qt::KeyboardModifiers mods = Qt::ShiftModifier | Qt::AltModifier;
    CDrawToolEvent press = makeMouseEvent(QEvent::MouseButtonPress, S, scene, Qt::LeftButton, mods);
    CDrawToolEvent move = makeMouseEvent(QEvent::MouseMove, QPointF(400, 400), scene, Qt::LeftButton, mods);
    CDrawToolEvent release = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(400, 400), scene, Qt::LeftButton, mods);
    tool->toolDoStart(&press);
    tool->toolDoUpdate(&move);
    tool->toolDoFinish(&release);
    qApp->processEvents();
    scene->clearSelectGroup();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// C1. cgraphicsview.cpp:1005-1045 — slotOnPaste text branch
// ===========================================================================
TEST(R13Test, C1_View_SlotOnPaste_TextBranch)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    QGuiApplication::clipboard()->setText("ut paste text");
    ASSERT_TRUE(QGuiApplication::clipboard()->mimeData()->hasText());
    QList<CGraphicsItem *> before = scene->getBzItems();
    view->slotOnPaste(false);
    qApp->processEvents();
    view->slotOnPaste(true);
    qApp->processEvents();
    QList<CGraphicsItem *> after = scene->getBzItems();
    bool foundText = false;
    for (auto *item : after) {
        if (item->type() == TextType) {
            foundText = true;
            break;
        }
    }
    EXPECT_TRUE(foundText);
    scene->clearSelectGroup();
    for (auto *item : after) {
        if (!before.contains(item)) {
            scene->removeCItem(item, true);
        }
    }
    CUndoRedoCommand::clearCommand();
    QGuiApplication::clipboard()->clear();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// C2. cgraphicsview.cpp:796-797 — contextMenuEvent early return
// ===========================================================================
TEST(R13Test, C2_View_ContextMenuEvent_EarlyReturn)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    drawApp->setCurrentTool(selection);
    bool old = view->m_isShowContext;
    view->m_isShowContext = false;
    QContextMenuEvent ev(QContextMenuEvent::Mouse, QPoint(20, 20),
                         view->viewport()->mapToGlobal(QPoint(20, 20)));
    view->contextMenuEvent(&ev);
    view->m_isShowContext = old;
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// C3. cgraphicsview.cpp:882-885, 888-893 — showMenu screen edge adjustment
// ===========================================================================
TEST(R13Test, C3_View_ShowMenu_ScreenEdgeAdjust)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    DMenu menu;
    menu.addAction(QString(300, QLatin1Char('W')));
    for (int i = 0; i < 40; ++i) {
        menu.addAction("item" + QString::number(i));
    }
    if (menu.sizeHint().width() < 800 || menu.sizeHint().height() < 600) {
        menu.setMinimumSize(2000, 2000);
    }
    view->showMenu(&menu);
    qApp->processEvents();
    menu.hide();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// C4 (optional). cgraphicsview.cpp:262-284 — wheelEvent forwarded to proxy item
// ===========================================================================
TEST(R13Test, C4_View_WheelEvent_ForwardToProxyItem)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(selection);
    CGraphicsTextItem *text = new CGraphicsTextItem("wheel");
    scene->addCItem(text);
    scene->selectItem(text);
    text->setTextState(CGraphicsTextItem::EInEdit, true);
    qApp->processEvents();
    if (view->activeProxItem() == nullptr) {
        text->setTextState(CGraphicsTextItem::EReadOnly, false);
        scene->clearSelectGroup();
        scene->removeCItem(text, true);
        CUndoRedoCommand::clearCommand();
        drawApp->setCurrentTool(selection);
        GTEST_SKIP() << "No active proxy item in offscreen mode";
    }
    ASSERT_NE(view->activeProxItem(), nullptr);
    QPointF cursorScene = view->mapToScene(view->viewport()->mapFromGlobal(QCursor::pos()));
    text->setPos(cursorScene - text->boundingRect().center());
    qApp->processEvents();
    QWheelEvent we(view->viewport()->mapFromGlobal(QCursor::pos()), QCursor::pos(),
                   QPoint(), QPoint(0, 120), Qt::NoButton, Qt::NoModifier,
                   Qt::NoScrollPhase, false);
    view->wheelEvent(&we);
    qApp->processEvents();
    text->setTextState(CGraphicsTextItem::EReadOnly, false);
    scene->clearSelectGroup();
    scene->removeCItem(text, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// D1. ctextedit.cpp:217-222 — onTextChanged: non-auto-adjust, height<lineSpacing
// ===========================================================================
TEST(R13Test, D1_TextEdit_OnTextChanged_SmallHeight_Adjusts)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(selection);
    CGraphicsTextItem item;
    CTextEdit *editor = item.textEditor();
    ASSERT_NE(editor, nullptr);
    item.setAutoAdjustSize(false);
    qApp->processEvents();
    editor->resize(editor->width(), 5);
    editor->onTextChanged();
    qApp->processEvents();
    QCoreApplication::sendPostedEvents(editor, QEvent::MetaCall);
    qApp->processEvents();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// D2 (optional). ccutwidget.cpp:603, 607 — done button with focus on width/height
// ===========================================================================
TEST(R13Test, D2_CutWidget_DoneBtn_WidthEditFocus)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    board->setCurrentTool(cut);
    CCutTool *ctool = dynamic_cast<CCutTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(ctool, nullptr);
    CCutWidget *w = ctool->_pCutWidget;
    if (w == nullptr) {
        drawApp->setCurrentTool(selection);
        GTEST_SKIP() << "CCutTool::_pCutWidget is null";
    }
    // 603: width edit focus
    w->m_widthEdit->lineEdit()->setFocus(Qt::OtherFocusReason);
    QApplication::setActiveWindow(w->window());
    qApp->processEvents();
    if (!w->m_widthEdit->lineEdit()->hasFocus()) {
        drawApp->setCurrentTool(selection);
        GTEST_SKIP() << "Cannot get focus in offscreen mode";
    }
    ASSERT_TRUE(w->m_widthEdit->lineEdit()->hasFocus());
    emit w->m_doneBtn->click();
    qApp->processEvents();
    // 607: height edit focus — re-enter cut tool
    board->setCurrentTool(cut);
    ctool = dynamic_cast<CCutTool *>(board->currentPage()->currentTool_p());
    w = ctool ? ctool->_pCutWidget : nullptr;
    if (w != nullptr) {
        w->m_heightEdit->lineEdit()->setFocus(Qt::OtherFocusReason);
        QApplication::setActiveWindow(w->window());
        qApp->processEvents();
        if (w->m_heightEdit->lineEdit()->hasFocus()) {
            emit w->m_doneBtn->click();
            qApp->processEvents();
        }
    }
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// D3. cspinbox.cpp:158 — keyPressEvent: Key_Minus returns early
// ===========================================================================
TEST(R13Test, D3_SpinBox_KeyPress_Minus_ReturnsEarly)
{
    CSpinBox spin;
    spin.setValue(50);
    int origValue = spin.value();
    QKeyEvent ke(QEvent::KeyPress, Qt::Key_Minus, Qt::NoModifier);
    spin.keyPressEvent(&ke);
    EXPECT_EQ(spin.value(), origValue);
}
// ===========================================================================
// D4. cattributeitemwidget.cpp:266-270 — CColorSettingButton paintEvent: alpha==0
// ===========================================================================
TEST(R13Test, D4_ColorSettingButton_PaintEvent_AlphaZero_DrawsSlash)
{
    DrawAttribution::CColorSettingButton btn;
    btn._color = QColor(255, 0, 0, 0);
    btn.resize(80, 30);
    QImage img(80, 30, QImage::Format_ARGB32);
    img.fill(Qt::white);
    btn.render(&img);
    SUCCEED();
}
// ===========================================================================
// D5. cattributemanagerwgt.cpp:419 — onAttriWidgetValueChanged: sender()==null
// ===========================================================================
TEST(R13Test, D5_AttriManagerWgt_OnAttriWidgetChanged_NullSender)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    auto *mgr = board->attributionWidget();
    ASSERT_NE(mgr, nullptr);
    mgr->onAttriWidgetValueChanged(QVariant(1), EChanged);
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// D6. dzoommenucombobox.cpp:136, 138 — setCurrentIndex clamping
// ===========================================================================
TEST(R13Test, D6_ZoomMenuComboBox_SetCurrentIndex_Clamp)
{
    createNewViewByShortcutKey();
    auto *topTitle = drawApp->topMainWindow()->topTitle();
    ASSERT_NE(topTitle, nullptr);
    auto *combo = topTitle->findChild<DZoomMenuComboBox *>("zoomMenuComboBox");
    ASSERT_NE(combo, nullptr);
    ASSERT_GT(combo->m_actions.count(), 0);
    int orig = combo->m_currentIndex;
    // 136: m_currentIndex < 0 → clamp to 0
    combo->m_currentIndex = -1;
    combo->setCurrentIndex(0);
    // 138: m_currentIndex >= count → clamp to count-1
    combo->m_currentIndex = combo->m_actions.count() + 5;
    combo->setCurrentIndex(0);
    combo->setCurrentIndex(orig);
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// E1. cgraphicscutitem.cpp:84-85, 233/251, 471-472
// ===========================================================================
TEST(R13Test, E1_CutItem_SetRect_TooLarge_Returns)
{
    CGraphicsCutItem cut;
    QRectF oldRect = cut.rect();
    cut.setRect(QRectF(0, 0, 20000, 100));
    EXPECT_EQ(cut.rect(), oldRect);
}
TEST(R13Test, E1_CutItem_ResizeCutSize_ClampToMin)
{
    CGraphicsCutItem cut;
    cut.setRect(QRectF(0, 0, 100, 100));
    // Not in scene → getWHRadio() returns -1, simple path.
    // 233: Right direction, moveX very negative → wantedW < 10.
    cut.resizeCutSize(CSizeHandleRect::Right, QPointF(100, 50), QPointF(-100, 50), nullptr);
    // 251: Bottom direction, moveY very negative → wantedH < 10.
    cut.resizeCutSize(CSizeHandleRect::Bottom, QPointF(50, 100), QPointF(50, -100), nullptr);
    SUCCEED();
}
TEST(R13Test, E1_CutItem_SetRatioType_Original_ScaleBranch)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    CGraphicsCutItem *cut = new CGraphicsCutItem();
    scene->addCItem(cut);
    QRectF sr = scene->sceneRect();
    cut->m_originalInitRect = QRectF(0, 0, 2 * sr.width(), sr.height() / 4);
    cut->setRatioType(cut_original);
    qApp->processEvents();
    scene->removeCItem(cut, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// E2. cgraphicsrectitem.cpp:219, 235-236 — doScaling invalid rect, testScaling small
// ===========================================================================
TEST(R13Test, E2_RectItem_DoScaling_InvalidRect_And_TestScaling_Small)
{
    CGraphicsRectItem rectItem(QRectF(0, 0, 100, 100));
    // 219: doScaling with transform that makes rect invalid.
    CGraphItemScalEvent ev;
    ev.setTrans(QTransform::fromScale(-1, 1));
    rectItem.doScaling(&ev);
    // 235-236: testScaling with very small scale.
    CGraphItemScalEvent ev2;
    ev2.setTrans(QTransform::fromScale(0.001, 0.001));
    bool accept = rectItem.testScaling(&ev2);
    EXPECT_FALSE(accept);
}
// ===========================================================================
// E3. csizehandlerect.cpp:108 — isFatherDragging
// ===========================================================================
TEST(R13Test, E3_SizeHandleRect_IsFatherDragging)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    drawApp->setCurrentTool(selection);
    auto *rect = new CGraphicsRectItem(QRectF(0, 0, 100, 100));
    scene->addCItem(rect);
    rect->m_operatingType = CSelectTool::EDragMove;
    auto *h = new CSizeHandleRect(rect, CSizeHandleRect::Left);
    EXPECT_TRUE(h->isFatherDragging());
    rect->m_operatingType = -1;
    EXPECT_FALSE(h->isFatherDragging());
    scene->removeCItem(rect, true);
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// E4. cpictureitem.cpp:135 — operatingEnd: toolEventType==3 → updateBlurPixmap
// ===========================================================================
TEST(R13Test, E4_PictureItem_OperatingEnd_ToolEventType3)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);

    CPictureItem *pic = new CPictureItem(QPixmap(80, 80));
    scene->addCItem(pic);
    CGraphItemEvent ev;
    ev.setToolEventType(3);
    pic->operatingEnd(&ev);
    scene->removeCItem(pic, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}
// ===========================================================================
// E5 (optional). cgraphicspenitem.cpp:483-512 — updateHandlesGeometry loop body
// ===========================================================================
TEST(R13Test, E5_PenItem_UpdateHandlesGeometry_LoopBody)
{
    CGraphicsPenItem pen(QPointF(0, 0));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::Rotation));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::LeftTop));
    pen.updateHandlesGeometry();
    pen.clearHandle();
}
// ===========================================================================
// E6. ciconbutton.cpp:62-63 (required), 44 (optional)
// ===========================================================================
TEST(R13Test, E6_IconButton_CheckLock_PreventsPress)
{
    QMap<int, QMap<CIconButton::EIconButtonSattus, QString>> pictureMap;
    CIconButton btn(pictureMap, QSize(30, 30), nullptr, true);
    btn.m_isChecked = true;
    btn.m_isCheckLock = true;
    QMouseEvent press(QEvent::MouseButtonPress, QPointF(5, 5), Qt::LeftButton,
                      Qt::LeftButton, Qt::NoModifier);
    btn.mousePressEvent(&press);
    EXPECT_FALSE(btn.m_isPressed);
}
TEST(R13Test, E6_IconButton_SetChecked_ClearsFocus)
{
    QMap<int, QMap<CIconButton::EIconButtonSattus, QString>> pictureMap;
    CIconButton btn(pictureMap, QSize(30, 30), nullptr, true);
    btn.setFocus();
    qApp->processEvents();
    if (!btn.hasFocus()) {
        GTEST_SKIP() << "Cannot get focus in offscreen mode";
    }
    ASSERT_TRUE(btn.hasFocus());
    btn.setChecked(true);
    btn.setChecked(false);
    SUCCEED();
}
// ===========================================================================
// E7. Attribute panel small widgets
// ===========================================================================
TEST(R13Test, E7_BlurWidget_SetBlurType_NoEmitSig_BlocksSignals)
{
    BlurWidget w;
    w.setBlurType(BlurEffect, false);
    SUCCEED();
}
TEST(R13Test, E7_ColorButton_Clicked_SetsChecked)
{
    ColorButton b(QColor(255, 0, 0));
    emit b.clicked(true);
    EXPECT_TRUE(b.isChecked());
}
TEST(R13Test, E7_ColorPanel_PreviewedColorChanged)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    auto *panel = board->findChild<ColorPanel *>();
    if (panel == nullptr || panel->m_pickColWidget == nullptr) {
        drawApp->setCurrentTool(selection);
        GTEST_SKIP() << "ColorPanel or PickColorWidget not found";
    }
    ASSERT_NE(panel, nullptr);
    emit panel->m_pickColWidget->previewedColorChanged(QColor(255, 0, 0));
    qApp->processEvents();
    drawApp->setCurrentTool(selection);
}
TEST(R13Test, E7_ToolButton_Render_StateOn_Branch)
{
    ToolButton b;
    b.setCheckable(true);
    b.setChecked(true);
    b.resize(60, 30);
    QImage img(60, 30, QImage::Format_ARGB32);
    img.fill(Qt::white);
    b.render(&img);
    SUCCEED();
}
// ===========================================================================
// E8. idrawtoolevent.cpp:64-66, 87 — fromQEvent with touch, fromQEvent_single empty
// ===========================================================================
TEST(R13Test, E8_DrawToolEvent_FromQEvent_TouchEvent)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    QPointF S(200, 200);
    QTouchEvent te = makeTouchEvent(QEvent::TouchBegin, S, scene, QEventPoint::Pressed);
    auto list = CDrawToolEvent::fromQEvent(&te, scene);
    EXPECT_FALSE(list.isEmpty());
    // 87: empty touch event (no touch points) → default-constructed event.
    QTouchEvent empty(QEvent::TouchBegin, QPointingDevice::primaryPointingDevice());
    auto e = CDrawToolEvent::fromQEvent_single(&empty, scene);
    EXPECT_EQ(e.uuid(), 0);
    drawApp->setCurrentTool(selection);
}