/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  qBittorrent contributors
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
 *
 * In addition, as a special exception, the copyright holders give permission to
 * link this program with the OpenSSL project's "OpenSSL" library (or with
 * modified versions of it that use the same license as the "OpenSSL" library),
 * and distribute the linked executables. You must obey the GNU General Public
 * License in all respects for all of the code used other than "OpenSSL".  If you
 * modify file(s), you may extend this exception to your version of the file(s),
 * but you are not obligated to do so. If you do not wish to do so, delete this
 * exception statement from your version.
 */

#include "freediskspacemonitor.h"

#include <utility>

#include <QtConcurrentRun>

#include "base/utils/fs.h"

using namespace std::chrono_literals;

namespace
{
    qint64 queryFreeDiskSpace(const Path &path)
    {
        const Path root = path.rootItem();
        Path current = path;
        qint64 freeSpace = Utils::Fs::freeDiskSpaceOnPath(current);

        // Non-existent directories will be created on demand, so query their nearest existing ancestor.
        while ((freeSpace < 0) && (current != root))
        {
            current = current.parentPath();
            freeSpace = Utils::Fs::freeDiskSpaceOnPath(current);
        }
        return freeSpace;
    }
}

FreeDiskSpaceMonitor::FreeDiskSpaceMonitor(QObject *parent)
    : FreeDiskSpaceMonitor {queryFreeDiskSpace, 10s, parent}
{
}

FreeDiskSpaceMonitor::FreeDiskSpaceMonitor(Query query, const std::chrono::milliseconds refreshInterval, QObject *parent)
    : QObject {parent}
    , m_query {std::move(query)}
{
    if (!m_query)
        m_query = [](const Path &) -> qint64 { return -1; };

    m_refreshTimer.setInterval(refreshInterval);
    m_refreshTimer.setSingleShot(true);

    connect(&m_refreshTimer, &QTimer::timeout, this, &FreeDiskSpaceMonitor::startQuery);
    connect(&m_watcher, &QFutureWatcherBase::finished, this, [this]
    {
        const Path queryPath = m_queryPath;
        const qint64 freeDiskSpace = m_watcher.result();
        if (queryPath == m_path)
            emit freeDiskSpaceUpdated(queryPath, freeDiskSpace);

        m_queryInFlight = false;
        if (queryPath == m_path)
            m_refreshTimer.start();
        else
            startQuery();
    });
}

void FreeDiskSpaceMonitor::setPath(const Path &path)
{
    m_path = path;
    m_refreshTimer.stop();
    if (!m_queryInFlight)
        startQuery();
}

void FreeDiskSpaceMonitor::startQuery()
{
    Q_ASSERT(!m_queryInFlight);

    m_queryInFlight = true;
    m_queryPath = m_path;
    const Query query = m_query;
    const Path queryPath = m_queryPath;
    m_watcher.setFuture(QtConcurrent::run([query, queryPath]() -> qint64
    {
        try
        {
            return query(queryPath);
        }
        catch (...)
        {
            return -1;
        }
    }));
}
