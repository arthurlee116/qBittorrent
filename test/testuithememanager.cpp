/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  qBittorrent project contributors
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
 * but you are not obligated to do so. If you do not wish to do so,
 * delete this exception statement from your version.
 */

#include <QApplication>
#include <QFile>
#include <QObject>
#include <QPalette>
#include <QTemporaryDir>
#include <QTest>

#include "base/path.h"
#include "base/preferences.h"
#include "base/profile.h"
#include "base/settingsstorage.h"
#include "gui/uithemecommon.h"
#include "gui/uithememanager.h"

class TestUIThemeManager final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestUIThemeManager)

public:
    TestUIThemeManager() = default;

private slots:
    void cleanupTestCase() const
    {
        UIThemeManager::freeInstance();
        Preferences::freeInstance();
        SettingsStorage::freeInstance();
        Profile::freeInstance();
    }

    void testApplyPalette()
    {
        QVERIFY(m_tempDir.isValid());

        const Path themeDir {m_tempDir.path()};
        QFile configFile {(themeDir / Path(CONFIG_FILE_NAME)).data()};
        QVERIFY(configFile.open(QIODevice::WriteOnly));
        const QByteArray config = R"({
            "colors": {
                "Palette.Window": "#112233",
                "Palette.Text": "#223344",
                "Palette.TextDisabled": "#334455"
            }
        })";
        QCOMPARE(configFile.write(config), config.size());
        configFile.close();

        Profile::initInstance(themeDir, {}, false);
        SettingsStorage::initInstance();
        Preferences::initInstance();
        Preferences::instance()->setCustomUIThemePath(themeDir / Path(CONFIG_FILE_NAME));
        Preferences::instance()->setUseCustomUITheme(true);
        Preferences::instance()->setStyle(u"system"_s);

        QPalette palette = qApp->palette();
        palette.setColor(QPalette::Active, QPalette::Window, Qt::red);
        palette.setColor(QPalette::Inactive, QPalette::Window, Qt::green);
        palette.setColor(QPalette::Disabled, QPalette::Window, Qt::blue);
        palette.setColor(QPalette::Active, QPalette::Text, Qt::red);
        palette.setColor(QPalette::Inactive, QPalette::Text, Qt::green);
        palette.setColor(QPalette::Disabled, QPalette::Text, Qt::blue);
        qApp->setPalette(palette);

        QCOMPARE(qApp->palette().color(QPalette::Active, QPalette::Window), QColor {Qt::red});
        QCOMPARE(qApp->palette().color(QPalette::Inactive, QPalette::Window), QColor {Qt::green});
        QCOMPARE(qApp->palette().color(QPalette::Disabled, QPalette::Window), QColor {Qt::blue});

        UIThemeManager::initInstance();

        const QPalette themedPalette = qApp->palette();
        QCOMPARE(themedPalette.color(QPalette::Active, QPalette::Window), QColor {u"#112233"});
        QCOMPARE(themedPalette.color(QPalette::Inactive, QPalette::Window), QColor {u"#112233"});
        QCOMPARE(themedPalette.color(QPalette::Disabled, QPalette::Window), QColor {Qt::blue});
        QCOMPARE(themedPalette.color(QPalette::Active, QPalette::Text), QColor {u"#223344"});
        QCOMPARE(themedPalette.color(QPalette::Inactive, QPalette::Text), QColor {u"#223344"});
        QCOMPARE(themedPalette.color(QPalette::Disabled, QPalette::Text), QColor {u"#334455"});
    }

private:
    QTemporaryDir m_tempDir;
};

QTEST_MAIN(TestUIThemeManager)
#include "testuithememanager.moc"
