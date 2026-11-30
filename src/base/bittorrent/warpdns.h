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

#pragma once

#include <chrono>

#include <QObject>
#include <QString>
#include <QStringList>

class QNetworkAccessManager;

namespace BitTorrent::Warp
{
    // libtorrent resolves DHT bootstrap hostnames with the system resolver,
    // outside the proxy. This resolves them with DNS over HTTPS through the
    // WARP SOCKS5 endpoint instead, so libtorrent only ever gets IP addresses.
    class BootstrapResolver final : public QObject
    {
        Q_OBJECT
        Q_DISABLE_COPY_MOVE(BootstrapResolver)

    public:
        explicit BootstrapResolver(QObject *parent = nullptr);

        // nodes is libtorrent's "host:port, host:port" format. Retries, waiting
        // 1 to 8 minutes, until at least one node resolves.
        void resolve(const QString &nodes);

        // "ip:port,ip:port", or empty until a resolve succeeds.
        QString nodes() const;

    signals:
        void resolved();

    private:
        void finishIfDone(int generation);

        QNetworkAccessManager *m_net = nullptr;
        QString m_request;
        QStringList m_found;
        QString m_nodes;
        QString m_lastError;
        bool m_failureLogged = false;
        std::chrono::milliseconds m_retryDelay = std::chrono::minutes(1);
        int m_pending = 0;
        int m_generation = 0;
    };
}
