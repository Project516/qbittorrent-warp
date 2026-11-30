/*
 * qBittorrent-WARP fork.
 * Resolves DHT bootstrap nodes through the WARP tunnel.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
 */

#include "warpdns.h"

#include <algorithm>
#include <chrono>

#include <QByteArray>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTimer>
#include <QUrl>
#include <QUrlQuery>
#include <QVariant>

#include "base/global.h"
#include "base/logger.h"
#include "warpconfig.h"

using namespace std::chrono_literals;

namespace
{
    const QString DOH_URL = u"https://cloudflare-dns.com/dns-query"_s;
    const int DOH_TIMEOUT_MS = 20000;
    const auto MIN_RETRY_DELAY = 1min;
    const auto MAX_RETRY_DELAY = 8min;
    const int DNS_TYPE_A = 1;

    bool isAddressLiteral(QString host)
    {
        if (host.startsWith(u'[') && host.endsWith(u']'))
            host = host.mid(1, (host.size() - 2));
        return !QHostAddress(host).isNull();
    }
}

namespace BitTorrent::Warp
{
    BootstrapResolver::BootstrapResolver(QObject *parent)
        : QObject(parent)
        , m_net(new QNetworkAccessManager(this))
    {
        m_net->setProxy(socksProxy());
    }

    void BootstrapResolver::resolve(const QString &nodes)
    {
        const int generation = ++m_generation;
        m_request = nodes;
        m_found.clear();
        m_pending = 0;

        for (const QString &node : nodes.split(u',', Qt::SkipEmptyParts))
        {
            const QString entry = node.trimmed();
            const qsizetype colon = entry.lastIndexOf(u':');
            if (colon <= 0)
                continue;

            const QString host = entry.left(colon);
            const QString port = entry.mid(colon + 1);
            if (isAddressLiteral(host))
            {
                m_found.append(entry);
                continue;
            }

            QUrlQuery query;
            query.addQueryItem(u"name"_s, host);
            query.addQueryItem(u"type"_s, u"A"_s);
            QUrl url {DOH_URL};
            url.setQuery(query);

            QNetworkRequest request {url};
            request.setRawHeader("Accept", "application/dns-json");
            request.setTransferTimeout(DOH_TIMEOUT_MS);

            ++m_pending;
            QNetworkReply *reply = m_net->get(request);
            connect(reply, &QNetworkReply::finished, this, [this, reply, host, port, generation]()
            {
                reply->deleteLater();
                if (generation != m_generation)
                    return;

                const qsizetype foundBefore = m_found.size();
                const QByteArray body = reply->readAll();
                QJsonParseError parseError;
                const QJsonDocument doc = QJsonDocument::fromJson(body, &parseError);
                const QJsonArray answers = doc.object().value(u"Answer"_s).toArray();
                for (const QJsonValue &answer : answers)
                {
                    const QJsonObject record = answer.toObject();
                    if (record.value(u"type"_s).toInt() == DNS_TYPE_A)
                        m_found.append(record.value(u"data"_s).toString() + u':' + port);
                }
                const QVariant status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
                QString statusText = status.isValid() ? u" (HTTP %1)"_s.arg(status.toInt()) : QString();
                if (!body.isEmpty())
                    statusText += u": "_s + QString::fromUtf8(body.left(120)).simplified();
                if (reply->error() != QNetworkReply::NoError)
                    m_lastError = reply->errorString() + statusText;
                else if (parseError.error != QJsonParseError::NoError)
                    m_lastError = tr("invalid DNS response for %1: %2").arg(host, parseError.errorString()) + statusText;
                else if (m_found.size() == foundBefore)
                    m_lastError = tr("no address for %1").arg(host) + statusText;

                --m_pending;
                finishIfDone(generation);
            });
        }

        finishIfDone(generation);
    }

    QString BootstrapResolver::nodes() const
    {
        return m_nodes;
    }

    void BootstrapResolver::finishIfDone(const int generation)
    {
        if ((generation != m_generation) || (m_pending > 0))
            return;

        // Usually the tunnel is not up yet, so try again later. Log once per outage.
        if (m_found.isEmpty() && !m_request.trimmed().isEmpty())
        {
            if (!m_failureLogged)
            {
                LogMsg(tr("[WARP] Could not resolve the DHT bootstrap nodes through the tunnel (%1). Retrying.")
                    .arg(m_lastError), Log::WARNING);
                m_failureLogged = true;
            }
            QTimer::singleShot(m_retryDelay, this, [this, generation]()
            {
                if (generation == m_generation)
                    resolve(m_request);
            });
            m_retryDelay = std::min((m_retryDelay * 2), std::chrono::milliseconds(MAX_RETRY_DELAY));
            return;
        }

        m_failureLogged = false;
        m_retryDelay = MIN_RETRY_DELAY;
        m_nodes = m_found.join(u',');
        if (!m_nodes.isEmpty())
            LogMsg(tr("[WARP] Resolved the DHT bootstrap nodes through the tunnel: %1").arg(m_nodes), Log::INFO);
        emit resolved();
    }
}
