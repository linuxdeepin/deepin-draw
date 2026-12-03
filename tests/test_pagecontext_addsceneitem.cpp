// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for PageContext::addSceneItem (cdrawparamsigleton.cpp).
 *
 * Target function (from issue V-5568):
 *   - PageContext::addSceneItem(const CGraphicsUnit &, bool, bool, bool)
 *
 * Requires a running application instance (drawApp) because it calls
 * CGraphicsItem::creatItemInstance internally.
 */

#include <gtest/gtest.h>
#include <gmock/gmock-matchers.h>

#include <QImage>
#include <QPointF>
#include <QRectF>

#define protected public
#define private public
#include "cdrawparamsigleton.h"
#include "cdrawscene.h"
#include "sitemdata.h"
#include "globaldefine.h"
#include "publicApi.h"
#undef protected
#undef private

static PageContext *getPageContext()
{
    PageView *view = getCurView();
    if (view == nullptr)
        return nullptr;
    return view->drawScene()->pageContext();
}

TEST(PageContextAddSceneItemTest, AddImageItemCreatesSceneItem)
{
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    PageContext *ctx = getPageContext();
    ASSERT_NE(ctx, nullptr);
    ASSERT_NE(ctx->scene(), nullptr);

    int beforeCount = ctx->scene()->items().size();

    QImage img(32, 32, QImage::Format_ARGB32);
    img.fill(Qt::blue);
    ctx->addImage(img, QPointF(0, 0), QRectF(0, 0, 32, 32), false, false);

    qApp->processEvents();

    int afterCount = ctx->scene()->items().size();
    EXPECT_GT(afterCount, beforeCount);
}

TEST(PageContextAddSceneItemTest, AddSceneItemWithInvalidTypeNoCrash)
{
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    PageContext *ctx = getPageContext();
    ASSERT_NE(ctx, nullptr);

    // Use a type value that doesn't match any known graphic type
    CGraphicsUnit unit;
    unit.head.dataType = 9999;

    int beforeCount = ctx->scene()->items().size();

    ctx->addSceneItem(unit, false, false, false);

    int afterCount = ctx->scene()->items().size();
    EXPECT_EQ(afterCount, beforeCount);
}

TEST(PageContextAddSceneItemTest, AddSceneItemWithRecordFlagAddsItem)
{
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);

    PageContext *ctx = getPageContext();
    ASSERT_NE(ctx, nullptr);
    ASSERT_NE(ctx->scene(), nullptr);

    int beforeCount = ctx->scene()->items().size();

    QImage img(16, 16, QImage::Format_ARGB32);
    img.fill(Qt::red);
    ctx->addImage(img, QPointF(10, 10), QRectF(0, 0, 16, 16), true, false);

    qApp->processEvents();

    EXPECT_GT(ctx->scene()->items().size(), beforeCount);
}

// =========================================================================
// addSceneItem – sub-thread queued invocation (lines 161-172)
// =========================================================================
#include <QThread>
#include <QCoreApplication>

TEST(PageContextAddSceneItem, AddSceneItem_FromSubThread_QueuedInvocation)
{
    createNewViewByShortcutKey();
    PageView *view = getCurView();
    ASSERT_NE(view, nullptr);
    PageScene *scene = view->drawScene();
    ASSERT_NE(scene, nullptr);

    // Probe: can we create a Rect item from a CGraphicsUnit?
    CGraphicsUnit probe;
    probe.head.dataType = RectType;
    auto *probeItem = CGraphicsItem::creatItemInstance(probe.head.dataType, probe);
    if (probeItem == nullptr) {
        GTEST_SKIP() << "creatItemInstance returned null for empty Rect unit";
    }
    delete probeItem;

    PageContext *ctx = view->page()->context();
    ASSERT_NE(ctx, nullptr);
    ASSERT_NE(ctx->scene(), nullptr);

    int beforeCount = scene->items().size();

    // Call addSceneItem from a non-main thread → queued invocation (lines 161-165).
    {
        CGraphicsUnit u2;
        u2.head.dataType = RectType;
        std::thread t([ctx, &u2]() {
            ctx->addSceneItem(u2, true, false, false);
        });
        t.join();
    }

    // Process queued lambda on main thread → addCItem (lines 167-168).
    QCoreApplication::processEvents();

    // Call with releaseUnit=true, select=true → lines 170-172.
    {
        CGraphicsUnit u3;
        u3.head.dataType = RectType;
        std::thread t([ctx, &u3]() {
            ctx->addSceneItem(u3, true, true, true);
        });
        t.join();
    }
    QCoreApplication::processEvents();

    // Cleanup: remove any newly added rect items.
    scene->clearSelectGroup();
    auto items = scene->items();
    for (auto *item : items) {
        auto *rectItem = dynamic_cast<CGraphicsRectItem *>(item);
        if (rectItem != nullptr) {
            scene->removeCItem(rectItem, true);
        }
    }
    drawApp->setCurrentTool(selection);
}
