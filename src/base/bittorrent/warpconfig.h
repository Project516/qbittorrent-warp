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

#pragma once

#include <QNetworkProxy>
#include <QString>

// Every libtorrent socket and the client's own HTTP traffic go through the
// WARP SOCKS5 endpoint. libtorrent stays pointed at it while it is down, so a
// dropped tunnel makes connections fail instead of going out directly.
namespace BitTorrent::Warp
{
    // Only QBT_WARP_DISABLE=1 turns enforcement off, for development.
    bool isEnforced();

    // The listener is pinned to this interface. The engine never creates it, so
    // libtorrent does not listen on a real network card. WARP has no inbound.
    QString interfaceName();

    // Defaults 127.0.0.1:40000. Override with QBT_WARP_SOCKS_HOST and QBT_WARP_SOCKS_PORT.
    QString socksHost();
    int socksPort();

    // Resolves hostnames through the tunnel.
    QNetworkProxy socksProxy();

    // QBT_WARP_KILLSWITCH=0 turns it off.
    bool killSwitchEnabled();

    bool isSocksReachable();

    QString describe();
}
