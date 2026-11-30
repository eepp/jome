/*
 * Copyright (C) 2021 Philippe Proulx <eepp.ca>
 *
 * This software may be modified and distributed under the terms
 * of the MIT license. See the LICENSE file for details.
 */

#include <QDesktopServices>
#include <QString>
#include <QUrl>
#include <QUrlQuery>

#include "emojipedia.hpp"
#include "emoji-db.hpp"

namespace jome {

void gotoEmojipediaPage(const Emoji& emoji)
{
    QUrl url {"https://emojipedia.org/search"};

    {
        QUrlQuery query;

        query.addQueryItem("q", emoji.str());
        url.setQuery(query);
    }

    QDesktopServices::openUrl(url);
}

} // namespace jome
