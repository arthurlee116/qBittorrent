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

#include <QApplication>
#include <QLayout>
#include <QTemporaryDir>
#include <QTest>
#include <QWidget>

#include "base/path.h"
#include "base/profile.h"
#include "base/settingsstorage.h"
#include "gui/torrentcreatordialog.h"

class TestTorrentCreatorDialog final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestTorrentCreatorDialog)

public:
    TestTorrentCreatorDialog() = default;

private slots:
    void initTestCase()
    {
        QVERIFY(m_profileDir.isValid());
        Profile::initInstance(Path(m_profileDir.path()), {}, false);
        SettingsStorage::initInstance();
    }

    void cleanupTestCase()
    {
        SettingsStorage::freeInstance();
        Profile::freeInstance();
    }

    void testPieceSizeRowAlignment() const
    {
        TorrentCreatorDialog dialog;
        dialog.show();
        QApplication::processEvents();

        const auto *pieceSizeLayout = dialog.findChild<QLayout *>(QStringLiteral("pieceSizeLayout"));
        const auto *pieceSizeLabel = dialog.findChild<QWidget *>(QStringLiteral("txtPieceSize"));
        const auto *pieceSizeCombo = dialog.findChild<QWidget *>(QStringLiteral("comboPieceSize"));
        const auto *calculateButton = dialog.findChild<QWidget *>(QStringLiteral("buttonCalcTotalPieces"));
        const auto *resultLabel = dialog.findChild<QWidget *>(QStringLiteral("labelTotalPieces"));

        QVERIFY(pieceSizeLayout);
        QVERIFY(pieceSizeLabel);
        QVERIFY(pieceSizeCombo);
        QVERIFY(calculateButton);
        QVERIFY(resultLabel);

        for (const QWidget *widget : {pieceSizeLabel, pieceSizeCombo, calculateButton, resultLabel})
        {
            const int itemIndex = pieceSizeLayout->indexOf(widget);
            QVERIFY(itemIndex >= 0);
            QVERIFY(pieceSizeLayout->itemAt(itemIndex)->alignment().testFlag(Qt::AlignmentFlag::AlignVCenter));
            QCOMPARE(widget->height(), widget->sizeHint().height());
        }
    }

private:
    QTemporaryDir m_profileDir;
};

QTEST_MAIN(TestTorrentCreatorDialog)
#include "testtorrentcreatordialog.moc"
