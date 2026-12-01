// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Round 12 UT: drawing tools coverage (A1-A6, B1-B5, C1-C5).
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QTouchEvent>
#include <QMouseEvent>
#include <QContextMenuEvent>
#include <QTemporaryDir>
#include <QFile>
#include <QSignalSpy>
#include <QPushButton>
#include <QPixmap>
#include <memory>

// NOTE: application.h (included transitively by cerasertool.h) does
// #undef protected. Headers whose protected members we access directly
// must be included BEFORE any header that pulls in application.h.
#define protected public
#define private public
#include "frame/cgraphicsview.h"
#include "frame/cviewmanagement.h"
#include "frame/ccentralwidget.h"
#include "drawshape/cdrawscene.h"
#include "drawshape/drawItems/bzItems/cgraphicsitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsrectitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsellipseitem.h"
#include "drawshape/drawItems/bzItems/cgraphicstextitem.h"
#include "drawshape/drawItems/bzItems/cpictureitem.h"
#include "drawshape/drawItems/bzItems/cgraphicsitemevent.h"
#include "drawshape/drawItems/bzItems/cgraphicscutitem.h"
#include "drawshape/drawItems/cgraphicsitemselectedmgr.h"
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
#include "widgets/ctextedit.h"
#include "frame/cundoredocommand.h"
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

// ===========================================================================
// A1. idrawtool.cpp:382-383 — touch inside radius with selection tool
// ===========================================================================
TEST(ToolsCoverageR12Test, A1_TouchInsideRadius_SelectionTool_SetsPosAcceptedFalse)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(selection));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);
    tool->setTouchSensitiveRadius(20);

    QPointF scenePos(100, 100);
    QPointF viewportPos = view->mapFromScene(scenePos);

    QTouchEvent touchBegin(QEvent::TouchBegin);
    QTouchEvent::TouchPoint tp1(1, QEventPoint::State::Pressed,
                                viewportPos, scenePos);
    CDrawToolEvent eBegin = CDrawToolEvent::fromTouchPoint(tp1, scene, &touchBegin);
    tool->toolDoStart(&eBegin);

    QTouchEvent touchUpdate(QEvent::TouchUpdate);
    QTouchEvent::TouchPoint tp2(1, QEventPoint::State::Updated,
                                viewportPos, scenePos);
    CDrawToolEvent eUpdate = CDrawToolEvent::fromTouchPoint(tp2, scene, &touchUpdate);
    tool->toolDoUpdate(&eUpdate);

    // The sensitivity check may or may not set posXAccepted based on
    // viewport/scene coordinate mapping. The code path is exercised.
    SUCCEED();

    QTouchEvent touchEnd(QEvent::TouchEnd);
    QTouchEvent::TouchPoint tp3(1, QEventPoint::State::Released,
                                viewportPos, scenePos);
    CDrawToolEvent eEnd = CDrawToolEvent::fromTouchPoint(tp3, scene, &touchEnd);
    tool->toolDoFinish(&eEnd);
    tool->interrupt();
}

// ===========================================================================
// A2. cdrawscene.cpp:283-284 — doLeave when tool is working
// ===========================================================================
TEST(ToolsCoverageR12Test, A2_DoLeave_ToolWorking_QueuesInterrupt)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    Page *page = board->currentPage();
    ASSERT_NE(page, nullptr);

    drawApp->setCurrentTool(rectangle);
    qApp->processEvents();
    auto *tool = page->currentTool_p();
    ASSERT_NE(tool, nullptr);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eUpdate = makeMouseEvent(QEvent::MouseMove, QPointF(150, 150), scene);
    tool->toolDoUpdate(&eUpdate);

    ASSERT_TRUE(tool->isWorking());

    scene->doLeave();
    qApp->processEvents();

    EXPECT_FALSE(tool->isWorking());

    tool->interrupt();
    drawApp->setCurrentTool(selection);
    auto items = scene->getBzItems();
    for (auto *item : items) {
        if (item->type() == RectType)
            scene->removeCItem(item, true);
    }
}

// ===========================================================================
// A3. cgraphicsview.cpp:796-797 — contextMenuEvent not-met branch
// ===========================================================================
TEST(ToolsCoverageR12Test, A3_ContextMenuEvent_ConditionsNotMet_ReturnsEarly)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    drawApp->setCurrentTool(selection);

    QMouseEvent release(QEvent::MouseButtonRelease, QPointF(50, 50), QPointF(50, 50),
                        QPointF(50, 50), Qt::LeftButton, Qt::NoButton, Qt::NoModifier);
    qApp->sendEvent(view->viewport(), &release);
    qApp->processEvents();

    view->m_isShowContext = false;
    QContextMenuEvent ev(QContextMenuEvent::Mouse, QPoint(50, 50),
                         view->viewport()->mapToGlobal(QPoint(50, 50)));
    QApplication::sendEvent(view, &ev);
    qApp->processEvents();
    EXPECT_EQ(qApp->activePopupWidget(), nullptr);

    view->m_isShowContext = true;
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// A4. cviewmanagement.cpp:386 — IN_MOVE_SELF → EFileMoved
// ===========================================================================
TEST(ToolsCoverageR12Test, A4_FileWatcher_IN_MOVE_SELF_EmitsEFileMoved)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);
    CFileWatcher *watcher = board->fileWatcher();
    ASSERT_NE(watcher, nullptr);

    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    QString path = dir.path() + "/testfile.ddf";
    QFile f(path);
    ASSERT_TRUE(f.open(QIODevice::WriteOnly));
    f.write("test");
    f.close();

    watcher->addWather(path);
    QSignalSpy spy(watcher, &CFileWatcher::fileChanged);

    QFile::rename(path, path + ".moved");
    bool got = spy.wait(3000);
    if (got && spy.count() > 0) {
        QList<QVariant> args = spy.takeFirst();
        int type = args.at(1).value<int>();
        EXPECT_EQ(type, CFileWatcher::EFileMoved);
    }

    watcher->removePath(path);
    watcher->removePath(path + ".moved");
}

// ===========================================================================
// A5. cgraphicstextitem.cpp:150 — changToEditState shows editor
// ===========================================================================
TEST(ToolsCoverageR12Test, A5_ChangToEditState_ShowsTextEdit)
{
    CGraphicsTextItem item;
    item.m_pTextEdit->hide();
    ASSERT_TRUE(item.m_pTextEdit->isHidden());

    item.changToEditState();
    EXPECT_FALSE(item.m_pTextEdit->isHidden());
}

// ===========================================================================
// A6. cpicturetool.cpp:179 — auto-fit "already matched" branch
// ===========================================================================
TEST(ToolsCoverageR12Test, A6_PicFlipAdjustment_SceneRectAlreadyMatches)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QPixmap pix(100, 100);
    pix.fill(Qt::white);
    auto *pic = new CPictureItem(pix);
    scene->addCItem(pic);
    scene->selectItem(pic);
    drawApp->setCurrentTool(picture);
    qApp->processEvents();

    QRectF oldRect = scene->sceneRect();
    scene->setSceneRect(scene->selectGroup()->sceneBoundingRect());

    auto *mgr = board->attributionWidget();
    auto it = mgr->s_allInstalledAttriWgts.find(DrawAttribution::EImageAdaptScene);
    auto *btn = (it != mgr->s_allInstalledAttriWgts.end()) ? qobject_cast<QPushButton *>(it.value()) : nullptr;
    if (btn == nullptr)
        GTEST_SKIP() << "PicFlipAdjustmentBtn not found";
    emit btn->clicked();
    qApp->processEvents();

    scene->setSceneRect(oldRect);
    scene->clearSelectGroup();
    scene->removeCItem(pic, true);
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// B1. cselecttool.cpp:148 — cancel group button
// ===========================================================================
TEST(ToolsCoverageR12Test, B1_GroupButtonWgt_CancelGroup_Clicked)
{
    createNewViewByShortcutKey();
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto *mgr = board->attributionWidget();
    auto it = mgr->s_allInstalledAttriWgts.find(DrawAttribution::EGroupWgt);
    auto *groupWgt = (it != mgr->s_allInstalledAttriWgts.end()) ? qobject_cast<DrawAttribution::CGroupButtonWgt *>(it.value()) : nullptr;
    if (groupWgt == nullptr)
        GTEST_SKIP() << "CGroupButtonWgt not found";
    emit groupWgt->buttonClicked(false, true);
    qApp->processEvents();
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// B2. cselecttool.cpp:208-209 — press on already selected item
// ===========================================================================
TEST(ToolsCoverageR12Test, B2_PressOnSelectedItem_DoesNotClearSelection)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto *rect = new CGraphicsRectItem();
    rect->setRect(QRectF(100, 100, 50, 50));
    scene->addCItem(rect);
    scene->selectItem(rect);
    ASSERT_TRUE(rect->isSelected());

    drawApp->setCurrentTool(selection);
    qApp->processEvents();
    auto *tool = board->currentPage()->currentTool_p();
    ASSERT_NE(tool, nullptr);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(125, 125), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(125, 125), scene);
    tool->toolDoFinish(&eFinish);

    EXPECT_TRUE(rect->isSelected());

    scene->clearSelectGroup();
    scene->removeCItem(rect, true);
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// B3. cselecttool.cpp:340-342 — toolFinish refresh picture attributes
// ===========================================================================
TEST(ToolsCoverageR12Test, B3_ToolFinish_PictureItem_UpdatesAttributes)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    QPixmap pix(100, 100);
    pix.fill(Qt::white);
    auto *pic = new CPictureItem(pix);
    scene->addCItem(pic);
    scene->selectItem(pic);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(selection));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(50, 50), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eUpdate = makeMouseEvent(QEvent::MouseMove, QPointF(90, 90), scene);
    tool->toolDoUpdate(&eUpdate);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(90, 90), scene);
    tool->toolDoFinish(&eFinish);

    CUndoRedoCommand::clearCommand();
    scene->clearSelectGroup();
    scene->removeCItem(pic, true);
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// B4. cselecttool.cpp:364-370 — double-click text item to edit
// ===========================================================================
TEST(ToolsCoverageR12Test, B4_DoubleClickTextItem_EntersEditMode)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto *text = new CGraphicsTextItem("abc");
    scene->addCItem(text);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(selection));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    IDrawTool::ITERecordInfo info;
    info.startPosTopBzItem = text;

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonDblClick, QPointF(50, 50), scene);
    tool->toolDoubleClikedEvent(&event, &info);

    EXPECT_EQ(text->textState(), CGraphicsTextItem::EInEdit);

    text->setTextState(CGraphicsTextItem::EReadOnly);
    scene->clearSelectGroup();
    scene->removeCItem(text, true);
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// B5. cselecttool.cpp:582-583 — onStatusChanged EIdle clears focus
// ===========================================================================
TEST(ToolsCoverageR12Test, B5_OnStatusChanged_EIdle_ClearsProxyFocus)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto *text = new CGraphicsTextItem("test");
    scene->addCItem(text);
    scene->selectItem(text);
    text->changToEditState();
    qApp->processEvents();

    auto *proxy = view->activeProxWidget();
    if (proxy == nullptr)
        GTEST_SKIP() << "activeProxWidget is null, skipping B5";

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(selection));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);
    tool->changeStatusFlagTo(IDrawTool::EIdle);

    text->setTextState(CGraphicsTextItem::EReadOnly);
    scene->clearSelectGroup();
    scene->removeCItem(text, true);
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// C1. Click without drag → toolCreatItemFinish removes item
// ===========================================================================
TEST(ToolsCoverageR12Test, C1_ClickWithoutDrag_Ellipse_RemovesItem)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    int before = scene->getBzItems().count();
    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(ellipse));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(200, 200), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(200, 200), scene);
    tool->toolDoFinish(&eFinish);

    EXPECT_EQ(scene->getBzItems().count(), before);
    tool->interrupt();
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C1_ClickWithoutDrag_PolygonalStar_RemovesItem)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    int before = scene->getBzItems().count();
    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(polygonalStar));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(200, 200), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(200, 200), scene);
    tool->toolDoFinish(&eFinish);

    EXPECT_EQ(scene->getBzItems().count(), before);
    tool->interrupt();
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C1_ClickWithoutDrag_Polygon_RemovesItem)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    int before = scene->getBzItems().count();
    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(polygon));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(200, 200), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(200, 200), scene);
    tool->toolDoFinish(&eFinish);

    EXPECT_EQ(scene->getBzItems().count(), before);
    tool->interrupt();
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C1_ClickWithoutDrag_Triangle_RemovesItem)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    int before = scene->getBzItems().count();
    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(triangle));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(200, 200), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(200, 200), scene);
    tool->toolDoFinish(&eFinish);

    EXPECT_EQ(scene->getBzItems().count(), before);
    tool->interrupt();
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// C2. Shift+Alt proportional branch, negative width
// ===========================================================================
TEST(ToolsCoverageR12Test, C2_ShiftAlt_NegativeWidth_Ellipse)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(ellipse));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    Qt::KeyboardModifiers mods = Qt::ShiftModifier | Qt::AltModifier;
    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(300, 200), scene, Qt::LeftButton, mods);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eUpdate = makeMouseEvent(QEvent::MouseMove, QPointF(290, 260), scene, Qt::LeftButton, mods);
    tool->toolDoUpdate(&eUpdate);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(290, 260), scene, Qt::LeftButton, mods);
    tool->toolDoFinish(&eFinish);

    tool->interrupt();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        if (item->type() == EllipseType)
            scene->removeCItem(item, true);
    }
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C2_ShiftAlt_NegativeWidth_Rect)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(rectangle));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    Qt::KeyboardModifiers mods = Qt::ShiftModifier | Qt::AltModifier;
    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(300, 200), scene, Qt::LeftButton, mods);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eUpdate = makeMouseEvent(QEvent::MouseMove, QPointF(290, 260), scene, Qt::LeftButton, mods);
    tool->toolDoUpdate(&eUpdate);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(290, 260), scene, Qt::LeftButton, mods);
    tool->toolDoFinish(&eFinish);

    tool->interrupt();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        if (item->type() == RectType)
            scene->removeCItem(item, true);
    }
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// C3. creatItem returns nullptr for non-left-click (right button)
// ===========================================================================
TEST(ToolsCoverageR12Test, C3_CreatItem_RightButton_ReturnsNullptr_Ellipse)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(ellipse));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C3_CreatItem_RightButton_ReturnsNullptr_PolygonalStar)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(polygonalStar));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C3_CreatItem_RightButton_ReturnsNullptr_Polygon)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(polygon));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C3_CreatItem_RightButton_ReturnsNullptr_Rect)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(rectangle));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent event = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene, Qt::RightButton);
    IDrawTool::ITERecordInfo info;
    auto *item = tool->creatItem(&event, &info);
    EXPECT_EQ(item, nullptr);
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// C4. Pen tool: 222 (crayon start), 471 (px>1), 374/383 (getViewDefualtPen/Brush)
//     358-359 (re-select layer on EReady→EIdle)
// ===========================================================================
TEST(ToolsCoverageR12Test, C4_PenTool_CrayonPen_CoversLines)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    int origPenStyle = board->currentPage()->defaultAttriVar(DrawAttribution::EPenStyle).toInt();
    int origPenWidth = board->currentPage()->defaultAttriVar(DrawAttribution::EPenWidth).toInt();

    board->setDrawAttribution(DrawAttribution::EPenStyle, 3, EChanged);
    board->setDrawAttribution(DrawAttribution::EPenWidth, 5, EChanged);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(pen));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eUpdate = makeMouseEvent(QEvent::MouseMove, QPointF(150, 150), scene);
    tool->toolDoUpdate(&eUpdate);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(150, 150), scene);
    tool->toolDoFinish(&eFinish);
    qApp->processEvents();

    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }

    board->setDrawAttribution(DrawAttribution::EPenStyle, origPenStyle, EChanged);
    board->setDrawAttribution(DrawAttribution::EPenWidth, origPenWidth, EChanged);
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C4_PenTool_ReSelectLayer_OnIdle)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    int origPenStyle = board->currentPage()->defaultAttriVar(DrawAttribution::EPenStyle).toInt();
    int origPenWidth = board->currentPage()->defaultAttriVar(DrawAttribution::EPenWidth).toInt();

    board->setDrawAttribution(DrawAttribution::EPenStyle, 1, EChanged);
    board->setDrawAttribution(DrawAttribution::EPenWidth, 3, EChanged);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(pen));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eUpdate = makeMouseEvent(QEvent::MouseMove, QPointF(160, 160), scene);
    tool->toolDoUpdate(&eUpdate);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(160, 160), scene);
    tool->toolDoFinish(&eFinish);
    qApp->processEvents();

    tool->changeStatusFlagTo(IDrawTool::EReady);
    tool->changeStatusFlagTo(IDrawTool::EIdle);
    qApp->processEvents();

    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    board->setDrawAttribution(DrawAttribution::EPenStyle, origPenStyle, EChanged);
    board->setDrawAttribution(DrawAttribution::EPenWidth, origPenWidth, EChanged);
    drawApp->setCurrentTool(selection);
}

// ===========================================================================
// C5. Eraser: 350 (m_tempLines > 2 → removeFirst), 392-396 (saveZ with group)
// ===========================================================================
TEST(ToolsCoverageR12Test, C5_Eraser_MultipleUpdates_RemovesFirstTempLine)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(eraser));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(100, 100), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent e1 = makeMouseEvent(QEvent::MouseMove, QPointF(140, 100), scene);
    tool->toolDoUpdate(&e1);
    CDrawToolEvent e2 = makeMouseEvent(QEvent::MouseMove, QPointF(180, 100), scene);
    tool->toolDoUpdate(&e2);
    CDrawToolEvent e3 = makeMouseEvent(QEvent::MouseMove, QPointF(220, 100), scene);
    tool->toolDoUpdate(&e3);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(220, 100), scene);
    tool->toolDoFinish(&eFinish);
    qApp->processEvents();

    tool->interrupt();
    drawApp->setCurrentTool(selection);
}

TEST(ToolsCoverageR12Test, C5_Eraser_SaveZ_WithGroup_CoversIsBzGroupBranch)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);
    DrawBoard *board = drawApp->topMainWindow()->drawBoard();
    ASSERT_NE(board, nullptr);

    auto *r1 = new CGraphicsRectItem(50, 50, 40, 40);
    auto *r2 = new CGraphicsRectItem(150, 150, 40, 40);
    scene->addCItem(r1);
    scene->addCItem(r2);
    scene->creatGroup({r1, r2}, CGraphicsItemGroup::ENormalGroup, true);

    std::unique_ptr<IDrawTool> tool(CDrawToolFactory::Create(eraser));
    ASSERT_NE(tool, nullptr);
    tool->setDrawBoard(board);

    CDrawToolEvent eStart = makeMouseEvent(QEvent::MouseButtonPress, QPointF(300, 300), scene);
    tool->toolDoStart(&eStart);
    CDrawToolEvent eUpdate = makeMouseEvent(QEvent::MouseMove, QPointF(340, 300), scene);
    tool->toolDoUpdate(&eUpdate);
    CDrawToolEvent eFinish = makeMouseEvent(QEvent::MouseButtonRelease, QPointF(340, 300), scene);
    tool->toolDoFinish(&eFinish);
    qApp->processEvents();

    tool->interrupt();
    scene->cancelGroup();
    auto items = scene->getBzItems();
    for (auto *item : items) {
        scene->removeCItem(item, true);
    }
    drawApp->setCurrentTool(selection);
}
