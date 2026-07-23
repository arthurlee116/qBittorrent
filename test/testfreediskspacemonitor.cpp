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

#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <thread>

#include <QList>
#include <QMutex>
#include <QMutexLocker>
#include <QObject>
#include <QScopeGuard>
#include <QSemaphore>
#include <QSignalSpy>
#include <QTest>

#include "base/path.h"
#include "gui/freediskspacemonitor.h"

using namespace std::chrono_literals;
using namespace Qt::Literals::StringLiterals;

namespace
{
    struct QueryState
    {
        QList<Path> paths() const
        {
            const QMutexLocker locker {&mutex};
            return queriedPaths;
        }

        mutable QMutex mutex;
        QList<Path> queriedPaths;
        QSemaphore queryAStarted;
        QSemaphore releaseQueryA;
        QSemaphore queryCStarted;
        QSemaphore releaseQueryC;
        std::atomic_int activeQueries {0};
        std::atomic_bool concurrentQueryDetected {false};
        std::atomic_int queryCCount {0};
    };
}

class TestFreeDiskSpaceMonitor final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestFreeDiskSpaceMonitor)

public:
    TestFreeDiskSpaceMonitor() = default;

private slots:
    void testSafeDestructionWhileQueryRuns() const
    {
        const Path path {u"/path"_s};
        const auto state = std::make_shared<QueryState>();
        std::jthread releaseQuery;

        {
            FreeDiskSpaceMonitor monitor {[state](const Path &) -> qint64
            {
                ++state->activeQueries;
                state->queryAStarted.release();
                state->releaseQueryA.acquire();
                --state->activeQueries;
                return 1;
            }, 20ms};

            monitor.setPath(path);
            QVERIFY(state->queryAStarted.tryAcquire(1, 2000));
            releaseQuery = std::jthread([state]
            {
                std::this_thread::sleep_for(50ms);
                state->releaseQueryA.release();
            });
        }

        QTRY_COMPARE_WITH_TIMEOUT(state->activeQueries.load(), 0, 2000);
    }

    void testPathChangeFromUpdateSignal() const
    {
        const Path pathA {u"/path/A"_s};
        const Path pathB {u"/path/B"_s};
        const auto state = std::make_shared<QueryState>();
        const auto query = [state, pathA, pathB](const Path &path) -> qint64
        {
            if (state->activeQueries.fetch_add(1) != 0)
                state->concurrentQueryDetected = true;

            {
                const QMutexLocker locker {&state->mutex};
                state->queriedPaths.append(path);
            }

            if (path == pathA)
            {
                state->queryAStarted.release();
                state->releaseQueryA.acquire();
            }
            else if (path == pathB)
            {
                state->queryCStarted.release();
                state->releaseQueryC.acquire();
            }

            --state->activeQueries;
            return (path == pathA) ? 1 : 2;
        };

        FreeDiskSpaceMonitor monitor {query, 1h};
        const auto unblockQueries = qScopeGuard([state]
        {
            state->releaseQueryA.release();
            state->releaseQueryC.release();
        });
        connect(&monitor, &FreeDiskSpaceMonitor::freeDiskSpaceUpdated, &monitor
                , [&monitor, pathA, pathB](const Path &path, const qint64)
        {
            if (path == pathA)
                monitor.setPath(pathB);
        });
        QSignalSpy spy {&monitor, &FreeDiskSpaceMonitor::freeDiskSpaceUpdated};

        monitor.setPath(pathA);
        QVERIFY(state->queryAStarted.tryAcquire(1, 2000));
        state->releaseQueryA.release();

        QTRY_VERIFY_WITH_TIMEOUT(state->queryCStarted.available() > 0, 2000);
        QVERIFY(state->queryCStarted.tryAcquire());
        QCOMPARE(state->paths(), (QList<Path> {pathA, pathB}));
        QVERIFY(!state->concurrentQueryDetected);

        state->releaseQueryC.release();
        QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 2, 2000);
        QCOMPARE(spy.at(1).at(0).value<Path>(), pathB);
        QCOMPARE(spy.at(1).at(1).toLongLong(), 2);
    }

    void testQueryFailureReturnsUnknown() const
    {
        const Path path {u"/path"_s};
        FreeDiskSpaceMonitor monitor {[](const Path &) -> qint64
        {
            throw std::runtime_error {"query failure"};
        }, 1h};
        QSignalSpy spy {&monitor, &FreeDiskSpaceMonitor::freeDiskSpaceUpdated};

        monitor.setPath(path);

        QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 1, 2000);
        QCOMPARE(spy.at(0).at(0).value<Path>(), path);
        QCOMPARE(spy.at(0).at(1).toLongLong(), -1);
    }

    void testEmptyQueryReturnsUnknown() const
    {
        const Path path {u"/path"_s};
        FreeDiskSpaceMonitor monitor {FreeDiskSpaceMonitor::Query {}, 1h};
        QSignalSpy spy {&monitor, &FreeDiskSpaceMonitor::freeDiskSpaceUpdated};

        monitor.setPath(path);

        QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 1, 2000);
        QCOMPARE(spy.at(0).at(0).value<Path>(), path);
        QCOMPARE(spy.at(0).at(1).toLongLong(), -1);
    }

    void testKeepsOnlyLatestPathWhileQueryRuns() const
    {
        const Path pathA {u"/path/A"_s};
        const Path pathB {u"/path/B"_s};
        const Path pathC {u"/path/C"_s};
        const auto state = std::make_shared<QueryState>();
        const auto query = [state, pathA, pathC](const Path &path) -> qint64
        {
            if (state->activeQueries.fetch_add(1) != 0)
                state->concurrentQueryDetected = true;

            {
                const QMutexLocker locker {&state->mutex};
                state->queriedPaths.append(path);
            }

            qint64 result = 2;
            if (path == pathA)
            {
                state->queryAStarted.release();
                state->releaseQueryA.acquire();
                result = 1;
            }
            else if (path == pathC)
            {
                state->queryCStarted.release();
                state->releaseQueryC.acquire();
                result = 10 + state->queryCCount.fetch_add(1);
            }

            --state->activeQueries;
            return result;
        };

        FreeDiskSpaceMonitor monitor {query, 20ms};
        const auto unblockQueries = qScopeGuard([state]
        {
            state->releaseQueryA.release();
            state->releaseQueryC.release(2);
        });
        QSignalSpy spy {&monitor, &FreeDiskSpaceMonitor::freeDiskSpaceUpdated};

        monitor.setPath(pathA);
        QVERIFY(state->queryAStarted.tryAcquire(1, 2000));

        monitor.setPath(pathB);
        monitor.setPath(pathC);
        QTest::qWait(50);
        QCOMPARE(state->paths(), QList<Path> {pathA});
        QVERIFY(!state->concurrentQueryDetected);

        state->releaseQueryA.release();
        QTRY_VERIFY_WITH_TIMEOUT(state->queryCStarted.available() > 0, 2000);
        QVERIFY(state->queryCStarted.tryAcquire());
        QCOMPARE(state->paths(), (QList<Path> {pathA, pathC}));
        QCOMPARE(spy.size(), 0);

        state->releaseQueryC.release();
        QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 1, 2000);
        QCOMPARE(spy.at(0).at(0).value<Path>(), pathC);
        QCOMPARE(spy.at(0).at(1).toLongLong(), 10);

        QTRY_VERIFY_WITH_TIMEOUT(state->queryCStarted.available() > 0, 2000);
        QVERIFY(state->queryCStarted.tryAcquire());
        QCOMPARE(state->paths(), (QList<Path> {pathA, pathC, pathC}));
        QVERIFY(!state->concurrentQueryDetected);

        state->releaseQueryC.release();
        QTRY_COMPARE_WITH_TIMEOUT(spy.size(), 2, 2000);
        QCOMPARE(spy.at(1).at(0).value<Path>(), pathC);
        QCOMPARE(spy.at(1).at(1).toLongLong(), 11);
    }
};

QTEST_GUILESS_MAIN(TestFreeDiskSpaceMonitor)
#include "testfreediskspacemonitor.moc"
