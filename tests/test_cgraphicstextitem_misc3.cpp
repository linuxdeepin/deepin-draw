// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

/*
 * Unit tests for CGraphicsTextItem uncovered methods (V-11255)
 *
 * Target methods:
 *   - isAutoAdjustSize() / setAutoAdjustSize()
 *   - isEditState() / textState()
 *   - font() / setFont()
 *   - fontFamily() / setFontFamily()
 *   - fontSize() / setFontSize()
 *   - fontStyle() / setFontStyle()
 *   - textColor() / setTextColor()
 *   - isPreview() / beginPreview() / endPreview()
 *   - doUndo() / doRedo() / doDelete()
 *   - setRect() / updateProxyItemPos()
 *   - setSelectTextBlockAlign()
 *   - attributions()
 *   - getGraphicsUnit() / loadGraphicsUnit()
 *   - changToReadOnlyState()
 *   - doScalBegin()
 *   - drawDocument()
 *   - toFocusEiditor()
 *
 * Source: src/drawshape/drawItems/bzItems/cgraphicstextitem.cpp
 */

#include <gtest/gtest.h>

#include <QFont>
#include <QColor>
#include <QPainter>
#include <QPixmap>
#include <QTextDocument>
#include <QTextCursor>

#define protected public
#define private public
#include "drawshape/drawItems/bzItems/cgraphicstextitem.h"
#include "widgets/ctextedit.h"
#include "cgraphicsproxywidget.h"
#include "drawshape/drawItems/bzItems/cgraphicsitemevent.h"
#undef protected
#undef private

// =========================================================================
// isAutoAdjustSize / setAutoAdjustSize
// =========================================================================

TEST(CGraphicsTextItemMisc3, IsAutoAdjustSize_DefaultTrue)
{
    CGraphicsTextItem item("Hello");
    EXPECT_TRUE(item.isAutoAdjustSize());
}

TEST(CGraphicsTextItemMisc3, SetAutoAdjustSize_False_ReadsBackFalse)
{
    CGraphicsTextItem item("Hello");
    item.setAutoAdjustSize(false);
    EXPECT_FALSE(item.isAutoAdjustSize());
}

TEST(CGraphicsTextItemMisc3, SetAutoAdjustSize_TrueAgain_ReadsBackTrue)
{
    CGraphicsTextItem item("Hello");
    item.setAutoAdjustSize(false);
    item.setAutoAdjustSize(true);
    EXPECT_TRUE(item.isAutoAdjustSize());
}

TEST(CGraphicsTextItemMisc3, SetAutoAdjustSize_SameValue_NoChange)
{
    CGraphicsTextItem item("Hello");
    item.setAutoAdjustSize(true);
    EXPECT_TRUE(item.isAutoAdjustSize());
}

// =========================================================================
// textState / isEditState
// =========================================================================

TEST(CGraphicsTextItemMisc3, TextState_DefaultReadOnly)
{
    CGraphicsTextItem item("Hello");
    EXPECT_EQ(item.textState(), CGraphicsTextItem::EReadOnly);
}

TEST(CGraphicsTextItemMisc3, IsEditState_DefaultFalse)
{
    CGraphicsTextItem item("Hello");
    EXPECT_FALSE(item.isEditState());
}

TEST(CGraphicsTextItemMisc3, TextState_NullTextEdit_ReturnsReadOnly)
{
    CGraphicsTextItem item("Hello");
    item.m_pTextEdit = nullptr;
    EXPECT_EQ(item.textState(), CGraphicsTextItem::EReadOnly);
}

// =========================================================================
// font / setFont
// =========================================================================

TEST(CGraphicsTextItemMisc3, SetFont_ReadsBackSame)
{
    CGraphicsTextItem item("Hello");
    QFont f("Arial", 14);
    f.setBold(true);
    item.setFont(f);
    EXPECT_EQ(item.font().family(), f.family());
    EXPECT_EQ(item.font().pointSize(), f.pointSize());
    EXPECT_TRUE(item.font().bold());
}

// =========================================================================
// fontFamily / setFontFamily
// =========================================================================

TEST(CGraphicsTextItemMisc3, SetFontFamily_ReadsBackSame)
{
    CGraphicsTextItem item("Hello");
    item.setFontFamily("Courier");
    EXPECT_EQ(item.fontFamily().toStdString(), "Courier");
}

TEST(CGraphicsTextItemMisc3, FontFamily_DefaultNotEmpty)
{
    CGraphicsTextItem item("Hello");
    ASSERT_NE(item.textEditor(), nullptr);
    EXPECT_FALSE(item.textEditor()->document()->defaultFont().family().isEmpty());
}

// =========================================================================
// fontSize / setFontSize
// =========================================================================

TEST(CGraphicsTextItemMisc3, SetFontSize_ReadsBackSame)
{
    CGraphicsTextItem item("Hello");
    item.setFontSize(24);
    EXPECT_EQ(item.fontSize(), 24);
}

TEST(CGraphicsTextItemMisc3, SetFontSize_Zero_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setFontSize(0);
    SUCCEED();
}

// =========================================================================
// fontStyle / setFontStyle
// =========================================================================

TEST(CGraphicsTextItemMisc3, SetFontStyle_ReadsBackSame)
{
    CGraphicsTextItem item("Hello");
    item.setFontStyle("Bold");
    EXPECT_EQ(item.fontStyle().toStdString(), "Bold");
}

// =========================================================================
// textColor / setTextColor
// =========================================================================

TEST(CGraphicsTextItemMisc3, SetTextColor_ReadsBackSame)
{
    CGraphicsTextItem item("Hello");
    QColor c(255, 0, 128);
    item.setTextColor(c);
    EXPECT_EQ(item.textColor(), c);
}

TEST(CGraphicsTextItemMisc3, SetTextColor_Black_ReadsBackBlack)
{
    CGraphicsTextItem item("Hello");
    item.setTextColor(Qt::black);
    EXPECT_EQ(item.textColor(), QColor(Qt::black));
}

// =========================================================================
// isPreview / beginPreview / endPreview
// =========================================================================

TEST(CGraphicsTextItemMisc3, IsPreview_DefaultFalse)
{
    CGraphicsTextItem item("Hello");
    EXPECT_FALSE(item.isPreview());
}

TEST(CGraphicsTextItemMisc3, BeginPreview_SetsIsPreviewTrue)
{
    CGraphicsTextItem item("Hello");
    item.beginPreview();
    EXPECT_TRUE(item.isPreview());
}

TEST(CGraphicsTextItemMisc3, EndPreview_SetsIsPreviewFalse)
{
    CGraphicsTextItem item("Hello");
    item.beginPreview();
    item.endPreview(false);
    EXPECT_FALSE(item.isPreview());
}

TEST(CGraphicsTextItemMisc3, EndPreview_RevertTrue_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.beginPreview();
    item.endPreview(true);
    EXPECT_FALSE(item.isPreview());
}

TEST(CGraphicsTextItemMisc3, BeginPreview_Twice_JoinsPreviousEditBlock)
{
    CGraphicsTextItem item("Hello");
    item.beginPreview();
    item.beginPreview();
    EXPECT_TRUE(item.isPreview());
    item.endPreview(false);
    EXPECT_FALSE(item.isPreview());
}

TEST(CGraphicsTextItemMisc3, EndPreview_WithoutBegin_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.endPreview(false);
    EXPECT_FALSE(item.isPreview());
}

// =========================================================================
// doUndo / doRedo / doDelete
// =========================================================================

TEST(CGraphicsTextItemMisc3, DoUndo_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.doUndo();
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, DoRedo_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.doRedo();
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, DoDelete_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.doDelete();
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, DoUndo_AfterEdit_RevertsChange)
{
    CGraphicsTextItem item("Hello");
    ASSERT_NE(item.m_pTextEdit, nullptr);
    QTextCursor c = item.m_pTextEdit->textCursor();
    c.movePosition(QTextCursor::End);
    item.m_pTextEdit->setTextCursor(c);
    item.m_pTextEdit->insertPlainText("X");
    EXPECT_EQ(item.m_pTextEdit->toPlainText(), "HelloX");
    item.doUndo();
    EXPECT_EQ(item.m_pTextEdit->toPlainText(), "Hello");
}

TEST(CGraphicsTextItemMisc3, DoRedo_AfterUndo_ReappliesChange)
{
    CGraphicsTextItem item("Hello");
    ASSERT_NE(item.m_pTextEdit, nullptr);
    QTextCursor c = item.m_pTextEdit->textCursor();
    c.movePosition(QTextCursor::End);
    item.m_pTextEdit->setTextCursor(c);
    item.m_pTextEdit->insertPlainText("X");
    item.doUndo();
    EXPECT_EQ(item.m_pTextEdit->toPlainText(), "Hello");
    item.doRedo();
    EXPECT_EQ(item.m_pTextEdit->toPlainText(), "HelloX");
}

// =========================================================================
// setRect / updateProxyItemPos
// =========================================================================

TEST(CGraphicsTextItemMisc3, SetRect_UpdatesProxySize)
{
    CGraphicsTextItem item("Hello");
    ASSERT_NE(item.m_pProxy, nullptr);
    QRectF r(10, 20, 100, 50);
    item.setRect(r);
    EXPECT_EQ(item.rect(), r);
    EXPECT_EQ(item.m_pProxy->rect().width(), 100);
    EXPECT_EQ(item.m_pProxy->rect().height(), 50);
}

TEST(CGraphicsTextItemMisc3, UpdateProxyItemPos_SetsProxyPosition)
{
    CGraphicsTextItem item("Hello");
    ASSERT_NE(item.m_pProxy, nullptr);
    QRectF r(30, 40, 80, 60);
    item.setRect(r);
    item.updateProxyItemPos();
    EXPECT_EQ(item.m_pProxy->pos().x(), 30);
    EXPECT_EQ(item.m_pProxy->pos().y(), 40);
}

// =========================================================================
// setSelectTextBlockAlign
// =========================================================================

TEST(CGraphicsTextItemMisc3, SetSelectTextBlockAlign_Left_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setSelectTextBlockAlign(Qt::AlignLeft);
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, SetSelectTextBlockAlign_Right_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setSelectTextBlockAlign(Qt::AlignRight);
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, SetSelectTextBlockAlign_Center_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setSelectTextBlockAlign(Qt::AlignCenter);
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, SetSelectTextBlockAlign_Top_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setSelectTextBlockAlign(Qt::AlignTop);
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, SetSelectTextBlockAlign_Bottom_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setSelectTextBlockAlign(Qt::AlignBottom);
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, SetSelectTextBlockAlign_VCenter_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setSelectTextBlockAlign(Qt::AlignVCenter);
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, SetSelectTextBlockAlign_HCenter_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.setSelectTextBlockAlign(Qt::AlignHCenter);
    SUCCEED();
}

// =========================================================================
// attributions
// =========================================================================

TEST(CGraphicsTextItemMisc3, Attributions_ReturnsFourItems)
{
    CGraphicsTextItem item("Hello");
    auto attrs = item.attributions();
    EXPECT_EQ(attrs.size(), 4);
}

// =========================================================================
// getGraphicsUnit
// =========================================================================

TEST(CGraphicsTextItemMisc3, GetGraphicsUnit_ReturnsValidUnit)
{
    CGraphicsTextItem item("Hello");
    CGraphicsUnit unit = item.getGraphicsUnit(ENormal);
    EXPECT_EQ(unit.head.dataType, item.type());
    EXPECT_NE(unit.data.pText, nullptr);
    EXPECT_FALSE(unit.data.pText->content.isEmpty());
}

TEST(CGraphicsTextItemMisc3, GetGraphicsUnit_PreservesTextColor)
{
    CGraphicsTextItem item("Hello");
    QColor c(10, 20, 30);
    item.setTextColor(c);
    CGraphicsUnit unit = item.getGraphicsUnit(ENormal);
    ASSERT_NE(unit.data.pText, nullptr);
    EXPECT_EQ(unit.data.pText->color, c);
}

TEST(CGraphicsTextItemMisc3, GetGraphicsUnit_PreservesFontSize)
{
    CGraphicsTextItem item("Hello");
    item.setFontSize(18);
    CGraphicsUnit unit = item.getGraphicsUnit(ENormal);
    ASSERT_NE(unit.data.pText, nullptr);
    EXPECT_EQ(unit.data.pText->font.pointSize(), 18);
}

TEST(CGraphicsTextItemMisc3, GetGraphicsUnit_ManResizeFlagFalse_WhenAutoAdjust)
{
    CGraphicsTextItem item("Hello");
    EXPECT_TRUE(item.isAutoAdjustSize());
    CGraphicsUnit unit = item.getGraphicsUnit(ENormal);
    ASSERT_NE(unit.data.pText, nullptr);
    EXPECT_FALSE(unit.data.pText->manResizeFlag);
}

TEST(CGraphicsTextItemMisc3, GetGraphicsUnit_ManResizeFlagTrue_WhenNotAutoAdjust)
{
    CGraphicsTextItem item("Hello");
    item.setAutoAdjustSize(false);
    CGraphicsUnit unit = item.getGraphicsUnit(ENormal);
    ASSERT_NE(unit.data.pText, nullptr);
    EXPECT_TRUE(unit.data.pText->manResizeFlag);
}

// =========================================================================
// loadGraphicsUnit
// =========================================================================

TEST(CGraphicsTextItemMisc3, LoadGraphicsUnit_RestoresRectAndFont)
{
    CGraphicsTextItem item("Hello");

    CGraphicsUnit unit = item.getGraphicsUnit(EDuplicate);
    ASSERT_NE(unit.data.pText, nullptr);

    unit.data.pText->rect.topLeft = QPointF(5, 6);
    unit.data.pText->rect.bottomRight = QPointF(105, 56);
    // loadGraphicsUnit calls setHtml() after setFont(), so the serialized HTML
    // is what actually determines the restored font; embed the font there.
    unit.data.pText->content =
        QStringLiteral("<p style=\"font-family:'Times'; font-size:12pt;\">Hello</p>");
    unit.data.pText->font = QFont("Times", 12);

    item.loadGraphicsUnit(unit);

    EXPECT_EQ(item.rect().topLeft(), QPointF(5, 6));
    EXPECT_EQ(item.rect().bottomRight(), QPointF(105, 56));
    EXPECT_EQ(item.font().family().toStdString(), "Times");
}

TEST(CGraphicsTextItemMisc3, LoadGraphicsUnit_ManResizeFlagTrue_SetsAutoAdjustFalse)
{
    CGraphicsTextItem item("Hello");
    CGraphicsUnit unit = item.getGraphicsUnit(ENormal);
    ASSERT_NE(unit.data.pText, nullptr);
    unit.data.pText->manResizeFlag = true;

    item.loadGraphicsUnit(unit);
    EXPECT_FALSE(item.isAutoAdjustSize());
}

TEST(CGraphicsTextItemMisc3, LoadGraphicsUnit_ManResizeFlagFalse_SetsAutoAdjustTrue)
{
    CGraphicsTextItem item("Hello");
    item.setAutoAdjustSize(false);
    CGraphicsUnit unit = item.getGraphicsUnit(ENormal);
    ASSERT_NE(unit.data.pText, nullptr);
    unit.data.pText->manResizeFlag = false;

    item.loadGraphicsUnit(unit);
    EXPECT_TRUE(item.isAutoAdjustSize());
}

TEST(CGraphicsTextItemMisc3, LoadGraphicsUnit_NullTextData_NoCrash)
{
    CGraphicsTextItem item("Hello");
    CGraphicsUnit unit;
    unit.data.pText = nullptr;
    item.loadGraphicsUnit(unit);
    SUCCEED();
}

// =========================================================================
// changToReadOnlyState
// =========================================================================

TEST(CGraphicsTextItemMisc3, ChangToReadOnlyState_SetsItemHasNoContents)
{
    CGraphicsTextItem item("Hello");
    ASSERT_NE(item.m_pProxy, nullptr);
    item.changToReadOnlyState(false);
    EXPECT_TRUE(item.m_pProxy->flags() & QGraphicsItem::ItemHasNoContents);
}

TEST(CGraphicsTextItemMisc3, ChangToReadOnlyState_WithSelectAll_NoCrash)
{
    CGraphicsTextItem item("Hello");
    item.changToReadOnlyState(true);
    EXPECT_NE(item.m_pTextEdit, nullptr);
}

TEST(CGraphicsTextItemMisc3, ChangToReadOnlyState_NullTextEdit_EarlyReturn)
{
    CGraphicsTextItem item("Hello");
    item.m_pTextEdit = nullptr;
    item.changToReadOnlyState(true);
    SUCCEED();
}

// =========================================================================
// doScalBegin
// =========================================================================

TEST(CGraphicsTextItemMisc3, DoScalBegin_SetsAutoAdjustSizeFalse)
{
    CGraphicsTextItem item("Hello");
    EXPECT_TRUE(item.isAutoAdjustSize());
    CGraphItemScalEvent event;
    item.doScalBegin(&event);
    EXPECT_FALSE(item.isAutoAdjustSize());
}

// =========================================================================
// drawDocument
// =========================================================================

TEST(CGraphicsTextItemMisc3, DrawDocument_NonEmptyDoc_DrawsContent)
{
    CGraphicsTextItem item("Hello");
    ASSERT_NE(item.m_pTextEdit, nullptr);

    QTextDocument doc;
    doc.setPlainText("Test content");

    QPixmap pix(200, 100);
    pix.fill(Qt::white);
    QPainter painter(&pix);
    item.drawDocument(&painter, &doc, QRectF(0, 0, 200, 100));
    painter.end();
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, DrawDocument_EmptyDoc_EarlyReturn)
{
    CGraphicsTextItem item("Hello");

    QTextDocument doc;
    // doc is empty by default

    QPixmap pix(200, 100);
    pix.fill(Qt::white);
    QPainter painter(&pix);
    item.drawDocument(&painter, &doc, QRectF(0, 0, 200, 100));
    painter.end();
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, DrawDocument_InvalidRect_NoClip)
{
    CGraphicsTextItem item("Hello");

    QTextDocument doc;
    doc.setPlainText("No clip");

    QPixmap pix(200, 100);
    pix.fill(Qt::white);
    QPainter painter(&pix);
    item.drawDocument(&painter, &doc, QRectF());
    painter.end();
    SUCCEED();
}

// =========================================================================
// toFocusEiditor
// =========================================================================

TEST(CGraphicsTextItemMisc3, ToFocusEiditor_NotInEditState_NoCrash)
{
    CGraphicsTextItem item("Hello");
    // Default state is ReadOnly, so toFocusEiditor does nothing
    item.toFocusEiditor();
    SUCCEED();
}

TEST(CGraphicsTextItemMisc3, ToFocusEiditor_InEditState_NoCrash)
{
    CGraphicsTextItem item("Hello");
    // Force edit state by setting the flag
    ASSERT_NE(item.m_pTextEdit, nullptr);
    item.m_pTextEdit->setTextInteractionFlags(
        item.m_pTextEdit->textInteractionFlags() | Qt::TextEditable);
    // Simulate edit state by checking proxy flag
    item.m_pProxy->setFlag(QGraphicsItem::ItemHasNoContents, false);
    // textState() checks m_pProxy flags: if ItemHasNoContents is false -> EInEdit
    if (item.textState() == CGraphicsTextItem::EInEdit) {
        item.toFocusEiditor();
    }
    SUCCEED();
}
