/*
 * Copyright (C) 2019-2025 Philippe Proulx <eepp.ca>
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLineEdit>
#include <QScrollArea>
#include <QScrollBar>
#include <QListWidget>
#include <QLabel>
#include <QGraphicsTextItem>
#include <QKeyEvent>
#include <QEasingCurve>
#include <functional>
#include "q-emoji-grid-widget.hpp"
#include "utils.hpp"

namespace jome {

QEmojiGridWidget::QEmojiGridWidget(QWidget * const parent, const EmojiDb& emojiDb, const bool darkBg,
                                   const bool noCatLabels,
                                   const std::optional<unsigned int> selectedEmojiFlashPeriod,
                                   const unsigned int selectedEmojiAnimDuration) :
    QGraphicsView {parent},
    _emojiDb {&emojiDb},
    _emojiImages {emojiDb},
    _darkBg {darkBg},
    _noCatLabels {noCatLabels}
{
    _allEmojisGraphicsSceneSelectedItem = this->_createSelectedGraphicsItem();
    _findEmojisGraphicsSceneSelectedItem = this->_createSelectedGraphicsItem();
    this->_setGraphicsSceneStyle(_allEmojisGraphicsScene);
    this->_setGraphicsSceneStyle(_findEmojisGraphicsScene);

    if (selectedEmojiFlashPeriod) {
        _selectedItemFlashTimer = new QTimer {this};
        QObject::connect(&*_selectedItemFlashTimer, &QTimer::timeout,
                         this, &QEmojiGridWidget::_selectedItemFlashTimerTimeout);
        _selectedItemFlashTimer->setInterval(*selectedEmojiFlashPeriod / 2);
        _selectedItemFlashTimer->start();
    }

    if (selectedEmojiAnimDuration > 0) {
        _selectedItemAnim.anim = new QVariantAnimation {this};
        _selectedItemAnim.anim->setStartValue(0.);
        _selectedItemAnim.anim->setEndValue(1.);
        _selectedItemAnim.anim->setDuration(static_cast<int>(selectedEmojiAnimDuration));
        _selectedItemAnim.anim->setEasingCurve(QEasingCurve::OutCubic);
        QObject::connect(_selectedItemAnim.anim, &QVariantAnimation::valueChanged,
                         this, &QEmojiGridWidget::_selectedItemAnimValueChanged);
    }

    this->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    this->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    this->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    this->setFocusPolicy(Qt::NoFocus);

    // margins, 6 emojis, and scrollbar
    this->setMinimumWidth(static_cast<int>(_gutter * 4 +
                                           (_emojiDb->emojiSizeInt() + _gutter) * 6 +
                                           _gutter + 1));
}

QEmojiGridWidget::~QEmojiGridWidget()
{
    /*
     * Those "selected" graphics scene items could be out of the
     * scene currently, therefore owned by this.
     */
    if (!_findEmojisGraphicsSceneSelectedItem->scene()) {
        delete _findEmojisGraphicsSceneSelectedItem;
    }

    if (!_allEmojisGraphicsSceneSelectedItem->scene()) {
        delete _allEmojisGraphicsSceneSelectedItem;
    }
}

void QEmojiGridWidget::_selectedItemFlashTimerTimeout()
{
    if (_allEmojisGraphicsSceneSelectedItem) {
        _allEmojisGraphicsSceneSelectedItem->setVisible(!_allEmojisGraphicsSceneSelectedItem->isVisible());
    }

    if (_findEmojisGraphicsSceneSelectedItem) {
        _findEmojisGraphicsSceneSelectedItem->setVisible(!_findEmojisGraphicsSceneSelectedItem->isVisible());
    }
}

void QEmojiGridWidget::_selectedItemAnimValueChanged(const QVariant& value)
{
    this->_setSelectedItemAnimProgress(value.toReal());
}

void QEmojiGridWidget::_setSelectedItemAnimProgress(const qreal progress)
{
    assert(_selectedItemAnim.item);

    if (progress >= 1.) {
        // exact end values
        if (_selectedItemAnim.movesItem) {
            _selectedItemAnim.item->setPos(_selectedItemAnim.endPos);
        }

        this->verticalScrollBar()->setValue(_selectedItemAnim.endScrollY);
        return;
    }

    if (_selectedItemAnim.movesItem) {
        _selectedItemAnim.item->setPos(_selectedItemAnim.startPos +
                                       (_selectedItemAnim.endPos - _selectedItemAnim.startPos) *
                                       progress);
    }

    const auto startScrollY = static_cast<qreal>(_selectedItemAnim.startScrollY);
    const auto endScrollY = static_cast<qreal>(_selectedItemAnim.endScrollY);

    this->verticalScrollBar()->setValue(static_cast<int>(std::lround(startScrollY +
                                                                     (endScrollY - startScrollY) *
                                                                     progress)));
}

void QEmojiGridWidget::_finishSelectedItemAnim()
{
    if (_selectedItemAnim.anim && _selectedItemAnim.anim->state() == QAbstractAnimation::Running) {
        _selectedItemAnim.anim->stop();
        this->_setSelectedItemAnimProgress(1.);
    }
}

void QEmojiGridWidget::_setGraphicsSceneStyle(QGraphicsScene& gs)
{
    gs.setBackgroundBrush(QColor {_darkBg ? "#404040" : "#d0d0d0"});
}

QGraphicsPixmapItem *QEmojiGridWidget::_createSelectedGraphicsItem()
{
    auto graphicsItem = new QGraphicsPixmapItem {
        QPixmap::fromImage(QImage {
            qFmtFormat("{}/sel{}-{}.png", JOME_DATA_DIR, _darkBg ? "-dark" : "",
                       _emojiDb->emojiSizeInt())
        })
    };

    graphicsItem->hide();
    graphicsItem->setEnabled(false);
    graphicsItem->setZValue(-5.);
    return graphicsItem;
}

void QEmojiGridWidget::_addRoundedRectToScene(QGraphicsScene& gs, const qreal y, const qreal height,
                                              const bool isRecent)
{
    QPainterPath path;

    path.addRoundedRect(QRectF(0., 0., gs.width() - _gutter * 2, height), _gutter, _gutter);

    const auto item = gs.addPath(path);

    item->setPos(_gutter, y);
    item->setPen(Qt::NoPen);

    if (isRecent) {
        item->setBrush(QColor {_darkBg ? "#2d1520" : "#ffe3ec"});
    } else {
        item->setBrush(QColor {_darkBg ? "#202020" : "#f8f8f8"});
    }

    item->setZValue(-2000.);
}

void QEmojiGridWidget::rebuild()
{
    if (_allEmojisGraphicsSceneSelectedItem->scene()) {
        _allEmojisGraphicsScene.removeItem(_allEmojisGraphicsSceneSelectedItem);
    }

    _allEmojisGraphicsScene.clear();
    _allEmojisGraphicsScene.addItem(_allEmojisGraphicsSceneSelectedItem);
    _allEmojiGraphicsItems.clear();
    _catVertPositions.clear();

    // scene width: width of this widget minus scrollbar width
    _allEmojisGraphicsScene.setSceneRect(0., 0., static_cast<qreal>(this->width()) - _gutter, 0.);

    const auto rowFirstEmojiX = this->_rowFirstEmojiX(_allEmojisGraphicsScene);
    auto y = _gutter;

    for (const auto& cat : _emojiDb->cats()) {
        _catVertPositions[cat.get()] = y;

        const auto rectBeginY = y;

        y += _gutter;

        if (!_noCatLabels) {
            {
                auto item = _allEmojisGraphicsScene.addText(cat->name(),
                                                            QFont {"Hack, DejaVu Sans Mono, monospace",
                                                                   10, QFont::Bold});

                item->setDefaultTextColor(QColor {
                    cat->isRecent() ? "#ff3366" : (_darkBg ? "#f8f8f8" : "#202020")
                });
                item->setPos(rowFirstEmojiX, y);
            }

            y += 32.;
        }

        this->_addEmojisToGraphicsScene(cat->emojis(), _allEmojiGraphicsItems,
                                        _allEmojisGraphicsScene, y);
        y += _gutter;
        this->_addRoundedRectToScene(_allEmojisGraphicsScene, rectBeginY, y - rectBeginY,
                                     cat->isRecent());
        y += _gutter;
    }

    _allEmojisGraphicsScene.setSceneRect(0., 0., static_cast<qreal>(this->width()) - _gutter, y);
}

void QEmojiGridWidget::showAllEmojis()
{
    _curEmojiGraphicsItems = _allEmojiGraphicsItems;
    this->setScene(&_allEmojisGraphicsScene);
    this->_selectEmojiGraphicsItem(0);
}

void QEmojiGridWidget::showFindResults(const std::vector<const Emoji *>& results)
{
    if (_findEmojisGraphicsSceneSelectedItem->scene()) {
        _findEmojisGraphicsScene.removeItem(_findEmojisGraphicsSceneSelectedItem);
    }

    _findEmojisGraphicsScene.clear();
    _findEmojisGraphicsScene.addItem(_findEmojisGraphicsSceneSelectedItem);
    _curEmojiGraphicsItems.clear();

    // scene width: width of this widget minus scrollbar width
    _findEmojisGraphicsScene.setSceneRect(0., 0., static_cast<qreal>(this->width()) - _gutter, 0.);

    qreal y = 0.;

    if (!results.empty()) {
        y = _gutter;

        const auto rectBeginY = y;

        y += _gutter;
        this->_addEmojisToGraphicsScene(results, _curEmojiGraphicsItems,
                                        _findEmojisGraphicsScene, y);
        y += _gutter;
        this->_addRoundedRectToScene(_findEmojisGraphicsScene, rectBeginY, y - rectBeginY);
        y += _gutter;
    }

    _findEmojisGraphicsScene.setSceneRect(0., 0., static_cast<qreal>(this->width()) - 8., y);
    this->setScene(&_findEmojisGraphicsScene);

    if (results.empty()) {
        this->_selectEmojiGraphicsItem(std::nullopt);
    } else {
        this->_selectEmojiGraphicsItem(0);
    }
}

QPointF QEmojiGridWidget::_selectedItemPosForEmojiItem(const QEmojiGraphicsItem& emojiItem)
{
    return emojiItem.pos() - QPointF {4., 4.};
}

void QEmojiGridWidget::_moveSelectedItemToEmojiItem(QGraphicsPixmapItem& selectedItem,
                                                    const QEmojiGraphicsItem& emojiItem)
{
    selectedItem.setPos(_selectedItemPosForEmojiItem(emojiItem));
}

void QEmojiGridWidget::_emojiGraphicsItemHoverEntered(const QEmojiGraphicsItem& item)
{
    // temporarily move the selection rect to the hovered emoji
    const auto selectedItem = this->showingAllEmojis() ? _allEmojisGraphicsSceneSelectedItem :
                                                         _findEmojisGraphicsSceneSelectedItem;

    if (selectedItem && selectedItem->scene()) {
        /*
         * The selection rect stays on the hovered emoji: if the
         * selection rect animation is running, keep only its
         * scrolling part.
         *
         * This happens without moving the mouse when the animation
         * scrolls an emoji under the cursor.
         */
        _selectedItemAnim.movesItem = false;
        _savedSelectedItemVisible = selectedItem->isVisible();
        this->_moveSelectedItemToEmojiItem(*selectedItem, item);
        selectedItem->show();
    }

    emit this->emojiHoverEntered(item.emoji());
}

void QEmojiGridWidget::_emojiGraphicsItemHoverLeaved(const QEmojiGraphicsItem& item)
{
    /*
     * Move the selection rect back to the selected emoji.
     *
     * Don't restore the position the selection rect had when the
     * hovering started: the selection may have changed since
     * (keyboard navigation).
     */
    const auto selectedItem = this->showingAllEmojis() ? _allEmojisGraphicsSceneSelectedItem :
                                                         _findEmojisGraphicsSceneSelectedItem;

    if (selectedItem && selectedItem->scene() && _savedSelectedItemVisible) {
        const auto animMovesItem = _selectedItemAnim.anim &&
                                   _selectedItemAnim.anim->state() == QAbstractAnimation::Running &&
                                   _selectedItemAnim.movesItem;

        // if the animation moves the selection rect, let it do so
        if (_selectedEmojiGraphicsItemIndex && !animMovesItem) {
            this->_moveSelectedItemToEmojiItem(*selectedItem,
                                               *_curEmojiGraphicsItems[*_selectedEmojiGraphicsItemIndex]);
        }

        selectedItem->setVisible(*_savedSelectedItemVisible);
        _savedSelectedItemVisible = std::nullopt;
    }

    emit this->emojiHoverLeaved(item.emoji());
}

void QEmojiGridWidget::_emojiGraphicsItemClicked(const QEmojiGraphicsItem& item,
                                                 const bool withShift)
{
    emit this->emojiClicked(item.emoji(), withShift);
}

void QEmojiGridWidget::_selectEmojiGraphicsItem(const std::optional<unsigned int> index,
                                                const bool animate)
{
    const auto selectedItem = std::invoke([this] {
        if (this->showingAllEmojis()) {
            return _allEmojisGraphicsSceneSelectedItem;
        } else {
            return _findEmojisGraphicsSceneSelectedItem;
        }
    });

    assert(selectedItem);
    assert(selectedItem->scene());
    _selectedEmojiGraphicsItemIndex = index;

    /*
     * Stop any current animation, leaving the selection square
     * and the scroll position where they are: a new animation
     * starts from there.
     */
    if (_selectedItemAnim.anim) {
        _selectedItemAnim.anim->stop();
    }

    if (!index) {
        if (_selectedItemFlashTimer) {
            _selectedItemFlashTimer->stop();
        }

        selectedItem->hide();
        emit this->selectionChanged(nullptr);
        return;
    }

    assert(*index < _curEmojiGraphicsItems.size());

    const auto& emojiGraphicsItem = *_curEmojiGraphicsItems[*index];

    selectedItem->show();

    if (_selectedItemFlashTimer) {
        _selectedItemFlashTimer->start();
    }

    const auto startPos = selectedItem->pos();
    const auto endPos = _selectedItemPosForEmojiItem(emojiGraphicsItem);
    const auto endScrollY = std::invoke([this, index, &endPos] {
        if (*index == 0) {
            return 0;
        }

        const auto candY = endPos.y() + 16. - static_cast<qreal>(this->height()) / 2.;

        return static_cast<int>(std::max(0., candY));
    });

    /*
     * Don't animate a move of more than one viewport height (for
     * example, Home and End): the user can't follow it anyway.
     */
    if (animate && _selectedItemAnim.anim &&
            std::abs(endPos.y() - startPos.y()) <= this->viewport()->height()) {
        _selectedItemAnim.item = selectedItem;
        _selectedItemAnim.movesItem = true;
        _selectedItemAnim.startPos = startPos;
        _selectedItemAnim.endPos = endPos;
        _selectedItemAnim.startScrollY = this->verticalScrollBar()->value();
        _selectedItemAnim.endScrollY = endScrollY;
        _selectedItemAnim.anim->start();
    } else {
        selectedItem->setPos(endPos);
        this->verticalScrollBar()->setValue(endScrollY);
    }

    emit this->selectionChanged(&emojiGraphicsItem.emoji());
}

void QEmojiGridWidget::scrollToCat(const EmojiCat& cat)
{
    if (_catVertPositions.empty()) {
        return;
    }

    // the animation would override the new scroll position
    this->_finishSelectedItemAnim();
    this->verticalScrollBar()->setValue(static_cast<int>(std::max(0.,
                                                                  _catVertPositions[&cat] - 8)));
}

void QEmojiGridWidget::selectNext(const unsigned int count)
{
    if (!_selectedEmojiGraphicsItemIndex) {
        return;
    }

    const auto curIndex = *_selectedEmojiGraphicsItemIndex;
    const auto lastIndex = static_cast<unsigned int>(_curEmojiGraphicsItems.size() - 1);

    if (curIndex == lastIndex) {
        return;
    }

    this->_selectEmojiGraphicsItem(count >= lastIndex - curIndex ? lastIndex : curIndex + count,
                                   true);
}

void QEmojiGridWidget::selectPrevious(const unsigned int count)
{
    if (!_selectedEmojiGraphicsItemIndex) {
        return;
    }

    const auto curIndex = *_selectedEmojiGraphicsItemIndex;

    if (curIndex == 0) {
        return;
    }

    this->_selectEmojiGraphicsItem(count >= curIndex ? 0 : curIndex - count, true);
}

void QEmojiGridWidget::selectPreviousRow(const unsigned int count)
{
    if (!_selectedEmojiGraphicsItemIndex) {
        return;
    }

    const auto& selectedEmojiGraphicsItem = *_curEmojiGraphicsItems[*_selectedEmojiGraphicsItemIndex];
    const auto curX = selectedEmojiGraphicsItem.pos().x();
    auto index = *_selectedEmojiGraphicsItemIndex;

    for (auto i = 0U; i < count; ++i) {
        for (auto eI = static_cast<int>(index) - 1; eI >= 0; --eI) {
            const auto& emojiGraphicsItem = *_curEmojiGraphicsItems[eI];

            if (emojiGraphicsItem.pos().x() == curX) {
                index = static_cast<unsigned int>(eI);
                break;
            }
        }
    }

    this->_selectEmojiGraphicsItem(index, true);
}

void QEmojiGridWidget::selectNextRow(const unsigned int count)
{
    if (!_selectedEmojiGraphicsItemIndex) {
        return;
    }

    const auto& selectedEmojiGraphicsItem = *_curEmojiGraphicsItems[*_selectedEmojiGraphicsItemIndex];
    const auto curX = selectedEmojiGraphicsItem.pos().x();
    auto index = *_selectedEmojiGraphicsItemIndex;

    for (auto i = 0U; i < count; ++i) {
        for (auto eI = index + 1; eI < _curEmojiGraphicsItems.size(); ++eI) {
            const auto& emojiGraphicsItem = *_curEmojiGraphicsItems[eI];

            if (emojiGraphicsItem.pos().x() == curX) {
                index = eI;
                break;
            }
        }
    }

    this->_selectEmojiGraphicsItem(index, true);
}

void QEmojiGridWidget::selectFirst()
{
    if (_curEmojiGraphicsItems.empty()) {
        return;
    }

    this->_selectEmojiGraphicsItem(0, true);
}

void QEmojiGridWidget::selectLast()
{
    if (_curEmojiGraphicsItems.empty()) {
        return;
    }

    this->_selectEmojiGraphicsItem(_curEmojiGraphicsItems.size() - 1, true);
}

bool QEmojiGridWidget::showingAllEmojis()
{
    return this->scene() == &_allEmojisGraphicsScene;
}

void QEmojiGridWidget::resizeEvent(QResizeEvent * const event)
{
    QGraphicsView::resizeEvent(event);

    // save current index
    const auto selectedItemIndex = _selectedEmojiGraphicsItemIndex;

    // rebuild the "all emojis" view
    this->rebuild();

    if (this->showingAllEmojis()) {
        this->showAllEmojis();
    } else {
        std::vector<const Emoji *> results;

        results.reserve(_curEmojiGraphicsItems.size());

        for (const auto item : _curEmojiGraphicsItems) {
            results.push_back(&item->emoji());
        }

        this->showFindResults(results);
    }

    this->_selectEmojiGraphicsItem(selectedItemIndex);
}

} // namespace jome
