/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  The qBittorrent project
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
#include <QPushButton>
#include <QStatusBar>
#include <QTest>

#include "base/global.h"
#include "gui/statusbar.h"

class TestStatusBar final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestStatusBar)

public:
    TestStatusBar() = default;

private slots:
    void testSpeedButtonsKeepLargestWidth() const
    {
        QStatusBar statusBar;
        QPushButton alternativeSpeedsButton;
        QPushButton downloadSpeedButton;
        QPushButton uploadSpeedButton;

        downloadSpeedButton.setMinimumWidth(200);
        uploadSpeedButton.setMinimumWidth(200);
        statusBar.addPermanentWidget(&alternativeSpeedsButton);
        statusBar.addPermanentWidget(&downloadSpeedButton);
        statusBar.addPermanentWidget(&uploadSpeedButton);
        statusBar.resize(1600, statusBar.sizeHint().height());
        statusBar.show();

        const auto updateLayout = [&statusBar]
        {
            statusBar.layout()->activate();
            QApplication::processEvents();
        };
        const QString shortText = u"0 B/s (0 B)"_s;
        const QString wideText = u"999.99 TiB/s [999.99 TiB/s] (999.99 PiB)"_s;

        StatusBarUtils::setSpeedButtonText(&downloadSpeedButton, shortText);
        StatusBarUtils::setSpeedButtonText(&uploadSpeedButton, shortText);
        updateLayout();
        const int shortDownloadMinimumWidth = downloadSpeedButton.minimumWidth();
        const int shortUploadMinimumWidth = uploadSpeedButton.minimumWidth();
        const int shortAlternativeSpeedsButtonX = alternativeSpeedsButton.x();

        StatusBarUtils::setSpeedButtonText(&downloadSpeedButton, wideText);
        StatusBarUtils::setSpeedButtonText(&uploadSpeedButton, wideText);
        updateLayout();
        const int wideDownloadMinimumWidth = downloadSpeedButton.minimumWidth();
        const int wideUploadMinimumWidth = uploadSpeedButton.minimumWidth();
        const int wideAlternativeSpeedsButtonX = alternativeSpeedsButton.x();

        StatusBarUtils::setSpeedButtonText(&downloadSpeedButton, shortText);
        StatusBarUtils::setSpeedButtonText(&uploadSpeedButton, shortText);
        updateLayout();

        QVERIFY(shortDownloadMinimumWidth >= 200);
        QVERIFY(shortUploadMinimumWidth >= 200);
        QVERIFY(wideDownloadMinimumWidth > shortDownloadMinimumWidth);
        QVERIFY(wideUploadMinimumWidth > shortUploadMinimumWidth);
        QCOMPARE(downloadSpeedButton.minimumWidth(), wideDownloadMinimumWidth);
        QCOMPARE(uploadSpeedButton.minimumWidth(), wideUploadMinimumWidth);
        QVERIFY(wideAlternativeSpeedsButtonX != shortAlternativeSpeedsButtonX);
        QCOMPARE(alternativeSpeedsButton.x(), wideAlternativeSpeedsButtonX);
    }
};

QTEST_MAIN(TestStatusBar)
#include "teststatusbar.moc"
