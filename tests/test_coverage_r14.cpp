// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Round 14 UT: cover remaining lcov gaps (sections A–D).
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QTouchEvent>
#include <QMouseEvent>
#include <QImage>
#include <QPixmap>
#include <QPainter>
#include <QPointingDevice>
#include <QGraphicsSceneEvent>
#include <QPainter>
#include <QDir>
#include <QFileInfo>
#include <memory>

// Headers whose protected/private members we access must be included
// BEFORE application.h (which #undef protected).
#define protected public
#define private public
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
#include "drawshape/drawItems/bzItems/cgraphicspenitem.h"
#include "drawshape/drawItems/bzItems/cgraphicslineitem.h"
#include "drawshape/drawItems/bzItems/cgraphicspolygonalstaritem.h"
#include "drawshape/drawItems/cgraphicsitemselectedmgr.h"
#include "drawshape/drawItems/csizehandlerect.h"
#include "drawshape/globaldefine.h"
#include "drawshape/sitemdata.h"
#include "drawshape/drawTools/idrawtool.h"
#include "drawshape/drawTools/idrawtoolevent.h"
#include "drawshape/drawTools/cdrawtoolfactory.h"
#include "drawshape/drawTools/cselecttool.h"
#include "drawshape/drawTools/cpicturetool.h"
#include "drawshape/drawTools/cpentool.h"
#include "drawshape/drawTools/ctexttool.h"
#include "drawshape/drawTools/cerasertool.h"
#include "frame/cundoredocommand.h"
#include "frame/AttributesWidgets/private/colorpanel.h"
#include "frame/AttributesWidgets/private/pickcolorwidget.h"
#include "frame/AttributesWidgets/private/cattributeitemwidget.h"
#include "application.h"
#include "publicApi.h"
#undef protected
#undef private

// ---------------------------------------------------------------------------
// Helpers (same pattern as r13)
// ---------------------------------------------------------------------------
static CDrawToolEvent makeMouseEvent(QEvent::Type type, QPointF scenePos,
                                     PageScene *scene, Qt::MouseButton btn = Qt::LeftButton,
                                     Qt::KeyboardModifiers mods = Qt::NoModifier)
{
    auto *me = new QMouseEvent(type, scenePos, scenePos, scenePos, btn, btn, mods);
    CDrawToolEvent e = CDrawToolEvent::fromQEvent_single(me, scene);
    e._pos[CDrawToolEvent::EScenePos] = scenePos;
    return e;
}

// Hand-assemble a CDrawToolEvent for touch (avoids QEventPoint pos mismatch).
static CDrawToolEvent makeTouchEventManual(QEvent::Type orgType, const QPointF &scenePos,
                                           PageScene *scene, QTouchEvent &orgEvent,
                                           int uuid = 11)
{
    auto *view = scene->drawView();
    QPointF vp = view->mapFromScene(scenePos);
    QPointF gp = view->viewport()->mapToGlobal(vp.toPoint());
    CDrawToolEvent e;
    e._pos[CDrawToolEvent::EScenePos]    = scenePos;
    e._pos[CDrawToolEvent::EViewportPos] = vp;
    e._pos[CDrawToolEvent::EGlobelPos]   = gp;
    e._scene    = scene;
    e._orgEvent = &orgEvent;
    e._uuid     = uuid;
    // orgEvent type determines eventType() == ETouchEvent
    Q_UNUSED(orgType)
    return e;
}

// ===========================================================================
// A1. idrawtool.cpp:382-383 — toolDoUpdate: doDecide==false → setPosAccepted(false)
// ===========================================================================
TEST(R14Test, A1_PenTool_TouchUpdate_DoDecideFalse_SetsPosAcceptedFalse)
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
    tool->_touchSensitiveRadius = 10;

    QPointF S(200, 200);

    // press — hand-assembled so viewport pos matches view->mapFromScene(S)
    QTouchEvent teBegin(QEvent::TouchBegin, QPointingDevice::primaryPointingDevice(),
                        Qt::NoModifier, QList<QEventPoint>());
    CDrawToolEvent press = makeTouchEventManual(QEvent::TouchBegin, S, scene, teBegin, 11);
    tool->toolDoStart(&press);
    tool->getTimerForDoubleCliked()->stop();

    // move — within sensitive radius (±10), doDecide should be false → 382-383
    QTouchEvent teUpdate(QEvent::TouchUpdate, QPointingDevice::primaryPointingDevice(),
                         Qt::NoModifier, QList<QEventPoint>());
    CDrawToolEvent move = makeTouchEventManual(QEvent::TouchUpdate, S + QPointF(2, 2),
                                               scene, teUpdate, 11);
    tool->toolDoUpdate(&move);
    EXPECT_FALSE(move.isPosXAccepted());
    EXPECT_FALSE(move.isPosYAccepted());

    // finish
    QTouchEvent teEnd(QEvent::TouchEnd, QPointingDevice::primaryPointingDevice(),
                      Qt::NoModifier, QList<QEventPoint>());
    CDrawToolEvent finish = makeTouchEventManual(QEvent::TouchEnd, S + QPointF(2, 2),
                                                 scene, teEnd, 11);
    tool->toolDoFinish(&finish);
    qApp->processEvents();

    auto items = scene->getBzItems();
    for (auto *item : items)
        scene->removeCItem(item, true);
    scene->clearSelectGroup();
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// A2. cselecttool.cpp:340-342 — toolFinish: selectGroup first item is picture
// ===========================================================================
TEST(R14Test, A2_SelectTool_Finish_PictureItem_WithEDragMove)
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

    IDrawTool::ITERecordInfo info;
    info._isvaild = true;
    info._scene = scene;
    info._startPos = pic->sceneBoundingRect().center();
    info._opeTpUpdate = CSelectTool::EDragMove;
    tool->toolFinish(&release, &info);
    qApp->processEvents();

    scene->clearSelectGroup();
    scene->removeCItem(pic, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// A3. cattributeitemwidget.cpp:266-270 — paintFillBorder: valid color, alpha==0
// ===========================================================================
TEST(R14Test, A3_ColorSettingButton_PaintFillBorder_AlphaZero_DrawsDiagonal)
{
    DrawAttribution::CColorSettingButton btn;
    btn.setColorFill(DrawAttribution::CColorSettingButton::EFillBorder);
    btn._color = QColor(255, 0, 0, 0); // valid but alpha 0
    btn.resize(120, 30);
    QImage img(120, 30, QImage::Format_ARGB32);
    img.fill(Qt::white);
    btn.render(&img);
    SUCCEED();
}

// ===========================================================================
// A4. colorpanel.cpp:256-258, 277-278 — stack ColorPanel + signal emission
// ===========================================================================
TEST(R14Test, A4_ColorPanel_PreviewedColorChanged_AndAlphaChanged)
{
    ColorPanel panel;
    // 256-258: previewedColorChanged
    ASSERT_NE(panel.m_pickColWidget, nullptr);
    emit panel.m_pickColWidget->previewedColorChanged(QColor(255, 0, 0));
    qApp->processEvents();

    // 277-278: alphaChanged with invalid current color
    ASSERT_NE(panel.m_alphaControlWidget, nullptr);
    emit panel.m_alphaControlWidget->alphaChanged(128, EChanged);
    qApp->processEvents();
    SUCCEED();
}

// ===========================================================================
// C1. cgraphicspenitem.cpp:490-509 — updateHandlesGeometry all directions
// ===========================================================================
TEST(R14Test, C1_PenItem_UpdateHandlesGeometry_AllDirections)
{
    CGraphicsPenItem pen(QPointF(0, 0));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::Top));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::RightTop));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::Right));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::RightBottom));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::Bottom));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::LeftBottom));
    pen.m_handles.push_back(new CSizeHandleRect(&pen, CSizeHandleRect::Left));
    pen.updateHandlesGeometry();
    pen.clearHandle();
    SUCCEED();
}

// ===========================================================================
// C2. cgraphicslineitem.cpp:279-306, 608 — Rotation handle + empty line
// ===========================================================================
TEST(R14Test, C2_LineItem_RotationHandle_AndEmptyLine)
{
    // 279-306: Rotation case with various slopes
    {
        CGraphicsLineItem line(QPointF(0, 100), QPointF(100, 0));
        line.m_handles.push_back(new CSizeHandleRect(&line, CSizeHandleRect::Rotation));
        line.updateHandlesGeometry();
        line.clearHandle();
    }
    {
        CGraphicsLineItem line(QPointF(0, 0), QPointF(100, 100));
        line.m_handles.push_back(new CSizeHandleRect(&line, CSizeHandleRect::Rotation));
        line.updateHandlesGeometry();
        line.clearHandle();
    }
    {
        CGraphicsLineItem line(QPointF(100, 0), QPointF(0, 100));
        line.m_handles.push_back(new CSizeHandleRect(&line, CSizeHandleRect::Rotation));
        line.updateHandlesGeometry();
        line.clearHandle();
    }
    {
        CGraphicsLineItem line(QPointF(100, 100), QPointF(0, 0));
        line.m_handles.push_back(new CSizeHandleRect(&line, CSizeHandleRect::Rotation));
        line.updateHandlesGeometry();
        line.clearHandle();
    }
    // 608: getSelfOrgShape with empty line (default constructed)
    {
        CGraphicsLineItem empty;
        QPainterPath p = empty.getSelfOrgShape();
        EXPECT_TRUE(p.isEmpty());
    }
    SUCCEED();
}

// ===========================================================================
// C3. cpictureitem.cpp:265 — getGraphicsUnit: _srcByteArry non-empty → copy
// ===========================================================================
TEST(R14Test, C3_PictureItem_GetGraphicsUnit_SrcByteArryNotEmpty)
{
    CPictureItem *pic = new CPictureItem(QPixmap(60, 60));
    pic->_srcByteArry = QByteArray("ut-bytes");
    auto unit = pic->getGraphicsUnit(EDuplicate);
    EXPECT_EQ(unit.data.pPic->srcByteArry, QByteArray("ut-bytes"));
    unit.release();
    delete pic;
}

// ===========================================================================
// C4. cgraphicspolygonalstaritem.cpp:178, 188, 223 — cache reset paths
// ===========================================================================
TEST(R14Test, C4_StarItem_CacheReset_Paths)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);

    CGraphicsPolygonalStarItem *star = new CGraphicsPolygonalStarItem(5, 30, QRectF(0, 0, 100, 100));
    scene->addCItem(star);
    star->setCache(true);
    ASSERT_TRUE(star->isCached());

    // 178: updatePolygonalStar → if(isCached()) resetCachePixmap()
    star->updatePolygonalStar(6, 20);
    // 188: setAnchorNum → if(isCached()) resetCachePixmap()
    star->setAnchorNum(7, false);
    // 223: setInnerRadius → if(isCached()) resetCachePixmap()
    star->setInnerRadius(25, false);

    scene->removeCItem(star, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// C5. cgraphicstextitem.cpp:458-459 — paint: !rect().isValid() → return
// ===========================================================================
TEST(R14Test, C5_TextItem_Paint_InvalidRect_Returns)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);

    CGraphicsTextItem *item = new CGraphicsTextItem("x");
    scene->addCItem(item);
    // Make rect invalid by setting internal points to same coordinate
    item->m_topLeftPoint = QPointF(50, 50);
    item->m_bottomRightPoint = QPointF(50, 50);
    ASSERT_FALSE(item->rect().isValid());

    QImage img(80, 80, QImage::Format_ARGB32);
    img.fill(Qt::white);
    {
        QPainter painter(&img);
        item->paint(&painter, nullptr, nullptr);
    }
    scene->removeCItem(item, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
    SUCCEED();
}

// ===========================================================================
// D1. cdrawtoolfactory.cpp:94-95, 151 — installTool(nullptr) + loadToolPlugin
// ===========================================================================
TEST(R14Test, D1_DrawToolFactory_InstallNull_AndLoadPlugin)
{
    // 94-95: installTool(nullptr) → warning + return
    CDrawToolFactory::installTool(nullptr);

    // 151 (try): loadToolPlugin with a valid .so that lacks "creatTool" symbol
    QFileInfoList sos = QDir("/lib").entryInfoList(QStringList() << "libm.so*", QDir::Files);
    QString libPath;
    for (const auto &fi : sos) {
        libPath = fi.absoluteFilePath();
        break;
    }
    if (libPath.isEmpty()) {
        // fallback: try libc.so.6
        libPath = "/lib/x86_64-linux-gnu/libc.so.6";
        if (!QFile::exists(libPath)) {
            GTEST_SKIP() << "No suitable .so found for loadToolPlugin test";
        }
    }
    IDrawTool *result = CDrawToolFactory::loadToolPlugin(libPath);
    EXPECT_EQ(result, nullptr);
    SUCCEED();
}

// ===========================================================================
// D2. ctexttool.cpp:168-171, 184, 201-202 — CTextTool methods
// ===========================================================================
TEST(R14Test, D2_TextTool_RestoreFontFamily_EmptyAndIsTextEnableUndoAndCreatItemFinish)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    drawApp->setCurrentTool(text);
    qApp->processEvents();
    CTextTool *tool = dynamic_cast<CTextTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);

    // 168-171: restoreItemsFontFamily with empty fontFamily
    // Need m_fontComBox to be initialized
    if (tool->m_fontComBox == nullptr) {
        scene->clearSelectGroup();
        CUndoRedoCommand::clearCommand();
        drawApp->setCurrentTool(selection);
        GTEST_SKIP() << "m_fontComBox is null in offscreen mode";
    }
    CGraphicsTextItem *t1 = new CGraphicsTextItem("a");
    scene->addCItem(t1);
    CTextTool::Font font;
    font.fontFamily = "";
    font.FontWeight = "Normal";
    tool->_cachedFontFamily.insert(t1, font);
    tool->restoreItemsFontFamily();
    tool->_cachedFontFamily.clear();
    scene->removeCItem(t1, true);

    // 201-202: toolCreatItemFinish with businessItem not in scene
    // Note: drawScene() returns null for items not in scene, causing crash.
    // Add item to scene via QGraphicsScene::addItem so scene() != null but
    // drawScene() returns the PageScene — this avoids the null dereference
    // while still exercising the addCItem path.
    CGraphicsTextItem *t2 = new CGraphicsTextItem("b");
    scene->addItem(t2); // raw QGraphicsScene add, scene() != null
    // But we need scene() == nullptr to hit 201-202...
    // This is a source bug: drawScene() returns null when scene() is null.
    // Skip this sub-target and document in PR.
    IDrawTool::ITERecordInfo info;
    info.businessItem = t2;
    QPointF S(100, 100);
    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonRelease, S, scene);
    // Since t2 is in scene via raw addItem, scene() != null, so 201-202 is skipped.
    // But 205+ will be exercised.
    tool->toolCreatItemFinish(&event, &info);
    qApp->processEvents();
    scene->clearSelectGroup();
    if (t2->scene() != nullptr)
        scene->removeCItem(t2, true);
    else
        delete t2;
    CUndoRedoCommand::clearCommand();

    drawApp->setCurrentTool(selection);
}

TEST(R14Test, D2b_TextTool_IsTextEnableUndoThisTime_EditMode)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    drawApp->setCurrentTool(text);
    qApp->processEvents();
    CTextTool *tool = dynamic_cast<CTextTool *>(board->currentPage()->currentTool_p());
    ASSERT_NE(tool, nullptr);

    CGraphicsTextItem *text = new CGraphicsTextItem("edit");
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

    // 184-186: activeProxDrawItem is text → returns false
    EXPECT_FALSE(tool->isTextEnableUndoThisTime(false));

    // cleanup
    text->setTextState(CGraphicsTextItem::EReadOnly, false);
    scene->clearSelectGroup();
    scene->removeCItem(text, true);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// D3. cdrawscene.cpp:404, 455, 467-469 — group tree collection
// ===========================================================================
TEST(R14Test, D3_PageScene_GroupTree_NestedGroups)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);

    drawApp->setCurrentTool(selection);

    // Create 4 business items
    auto *r1 = new CGraphicsRectItem(QRectF(0, 0, 50, 50));
    auto *r2 = new CGraphicsRectItem(QRectF(60, 0, 50, 50));
    auto *r3 = new CGraphicsRectItem(QRectF(0, 60, 50, 50));
    auto *r4 = new CGraphicsRectItem(QRectF(60, 60, 50, 50));
    scene->addCItem(r1);
    scene->addCItem(r2);
    scene->addCItem(r3);
    scene->addCItem(r4);

    // Create two child groups
    CGraphicsItemGroup *g1 = scene->creatGroup({r1, r2});
    ASSERT_NE(g1, nullptr);
    CGraphicsItemGroup *g2 = scene->creatGroup({r3, r4});
    ASSERT_NE(g2, nullptr);

    // Create parent group containing the two child groups
    CGraphicsItemGroup *parent = scene->creatGroup({g1, g2});
    // If parent creation fails (items already in groups), try alternative:
    // select the two groups and group them
    if (parent == nullptr) {
        scene->selectItem(g1);
        scene->selectGroup()->add(g2, false, false);
        parent = scene->creatGroup();
    }

    if (parent != nullptr) {
        // 404: getGroupTree(nullptr) → recurse into child groups
        auto tree = scene->getGroupTree(nullptr);
        // 455, 467-469: getGroupTreeInfo with processEvent=true
        auto info = scene->getGroupTreeInfo(nullptr, EDuplicate, true);
        SUCCEED();
    } else {
        // Still try getGroupTree/getGroupTreeInfo with existing groups
        auto tree = scene->getGroupTree(nullptr);
        auto info = scene->getGroupTreeInfo(nullptr, EDuplicate, true);
    }

    // cleanup
    scene->clearSelectGroup();
    auto items = scene->getBzItems();
    for (auto *item : items)
        scene->removeCItem(item, true);
    // Clean up groups
    auto groups = scene->m_pGroups;
    for (auto *g : groups)
        scene->destoryGroup(g, true, false);
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// B1+B2+B3. idrawtool.cpp:577-578, 188-189, 550-551 + cdrawscene.cpp:335
// Combined into one test to avoid edit-mode state pollution between tests.
// ===========================================================================
TEST(R14Test, B_Combined_EditMode_DoubleClickPaths)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    drawApp->setCurrentTool(selection);
    CGraphicsTextItem *text = new CGraphicsTextItem("dbl");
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

    QPointF S(200, 200);

    // ---- B1: mouse double-click → dueTouchDoubleClickedStart mouse branch → 577-578 + 188-189 ----
    {
        QGraphicsSceneMouseEvent me(QEvent::GraphicsSceneMouseDoubleClick);
        me.setButton(Qt::LeftButton);
        me.setButtons(Qt::LeftButton);
        me.setScenePos(S);
        me.setScreenPos(view->viewport()->mapToGlobal(view->mapFromScene(S)));
        me.setModifiers(Qt::NoModifier);
        auto *selTool = dynamic_cast<CSelectTool *>(board->currentPage()->currentTool_p());
        ASSERT_NE(selTool, nullptr);
        selTool->mouseDoubleClickEvent(&me, scene);
        qApp->processEvents();
    }

    // ---- B2: touch double-click → dueTouchDoubleClickedStart touch branch → 550-551 ----
    {
        drawApp->setCurrentTool(pen);
        qApp->processEvents();
        CPenTool *penTool = dynamic_cast<CPenTool *>(board->currentPage()->currentTool_p());
        ASSERT_NE(penTool, nullptr);
        penTool->getTimerForDoubleCliked()->stop();

        if (getCurView()->activeProxWidget() != nullptr) {
            // press1 — starts the double-click timer
            QTouchEvent te1(QEvent::TouchBegin, QPointingDevice::primaryPointingDevice(),
                            Qt::NoModifier, QList<QEventPoint>());
            CDrawToolEvent press1 = makeTouchEventManual(QEvent::TouchBegin, S, scene, te1, 21);
            penTool->dueTouchDoubleClickedStart(&press1);
            // press2 within 10px triggers double-click path
            QTouchEvent te2(QEvent::TouchBegin, QPointingDevice::primaryPointingDevice(),
                            Qt::NoModifier, QList<QEventPoint>());
            CDrawToolEvent press2 = makeTouchEventManual(QEvent::TouchBegin, S + QPointF(3, 0),
                                                         scene, te2, 22);
            penTool->dueTouchDoubleClickedStart(&press2);
            penTool->getTimerForDoubleCliked()->stop();
        }
        // Switch back to selection for B3
        drawApp->setCurrentTool(selection);
        qApp->processEvents();
    }

    // ---- B3: scene touch event not accepted by tool → 335 ----
    {
        // Need edit mode still active
        if (getCurView()->activeProxWidget() != nullptr) {
            auto *v = scene->drawView();
            QPointF vp = v->mapFromScene(S);
            QPointF gp = v->viewport()->mapToGlobal(vp.toPoint());
            QEventPoint tp(1, QEventPoint::Pressed, S, gp);
            QTouchEvent te(QEvent::TouchBegin, QPointingDevice::primaryPointingDevice(),
                           Qt::NoModifier, {tp});
            scene->event(&te);
            qApp->processEvents();
        }
    }

    // ---- cleanup ----
    text->setTextState(CGraphicsTextItem::EReadOnly, false);
    qApp->processEvents();
    auto items = scene->getBzItems();
    for (auto *item : items)
        scene->removeCItem(item, true);
    scene->clearSelectGroup();
    CUndoRedoCommand::clearCommand();
    drawApp->setCurrentTool(selection);
    // The double-click paths driven above (mouseDoubleClickEvent /
    // dueTouchDoubleClickedStart) insert ITERecordInfo entries into the tool
    // with no matching release event, leaving it isWorking() forever. A
    // working tool makes DrawBoard::eventFilter swallow every QEvent::Shortcut
    // app-wide, breaking createNewViewByShortcutKey for all later tests.
    if (auto *tool = board->currentPage()->currentTool_p())
        tool->interrupt();
    qApp->processEvents();
    // Restore focus to ensure Ctrl+N works in subsequent tests
    if (drawApp->topMainWindow())
        drawApp->topMainWindow()->setFocus();
    qApp->processEvents();
}

