/*
 * qBittorrent-WARP fork.
 * Routes all BitTorrent traffic through Cloudflare WARP.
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

#include "warpconfig.h"

#include <QTcpSocket>

#include "base/global.h"

namespace
{
    const QString INTERFACE_NAME = u"warp"_s;
    const QString DEFAULT_SOCKS_HOST = u"127.0.0.1"_s;
    const int DEFAULT_SOCKS_PORT = 40000;
}

namespace BitTorrent::Warp
{
    bool isEnforced()
    {
        return qEnvironmentVariable("QBT_WARP_DISABLE") != u"1"_s;
    }

    QString interfaceName()
    {
        return INTERFACE_NAME;
    }

    QString socksHost()
    {
        const QString host = qEnvironmentVariable("QBT_WARP_SOCKS_HOST").trimmed();
        return host.isEmpty() ? DEFAULT_SOCKS_HOST : host;
    }

    int socksPort()
    {
        bool ok = false;
        const int port = qEnvironmentVariable("QBT_WARP_SOCKS_PORT").toInt(&ok);
        return (ok && (port > 0) && (port <= 65535)) ? port : DEFAULT_SOCKS_PORT;
    }

    QNetworkProxy socksProxy()
    {
        QNetworkProxy proxy {QNetworkProxy::Socks5Proxy, socksHost(), static_cast<quint16>(socksPort())};
        proxy.setCapabilities(proxy.capabilities() | QNetworkProxy::HostNameLookupCapability);
        return proxy;
    }

    bool killSwitchEnabled()
    {
        return qEnvironmentVariable("QBT_WARP_KILLSWITCH") != u"0"_s;
    }

    bool isSocksReachable()
    {
        QTcpSocket socket;
        socket.connectToHost(socksHost(), static_cast<quint16>(socksPort()));
        const bool connected = socket.waitForConnected(300);
        socket.abort();
        return connected;
    }

    QString describe()
    {
        return u"socks=%1:%2(%3) killswitch=%4"_s
            .arg(socksHost()
                , QString::number(socksPort())
                , isSocksReachable() ? u"reachable"_s : u"unreachable"_s
                , killSwitchEnabled() ? u"on"_s : u"off"_s);
    }
}
