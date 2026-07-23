/*
 * Bittorrent Client using Qt and libtorrent.
 * Copyright (C) 2026  qBittorrent project
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software Foundation,
 * Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.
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

#include <QHeaderView>
#include <QLayout>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QTest>

namespace AdvancedSettingsPrivate
{
    QWidget *createValueCell(QWidget *widget, int scrollBarExtent);
}

class TestAdvancedSettings final : public QObject
{
    Q_OBJECT
    Q_DISABLE_COPY_MOVE(TestAdvancedSettings)

public:
    TestAdvancedSettings() = default;

private slots:
    void valueCellAvoidsOverlayScrollBar();
};

void TestAdvancedSettings::valueCellAvoidsOverlayScrollBar()
{
    QWidget window;
    QTableWidget table(20, 1, &window);
    QSpinBox valueWidget;
    const QSignalSpy valueChangedSpy(&valueWidget, &QSpinBox::valueChanged);
    const int scrollBarExtent = table.style()->pixelMetric(QStyle::PM_ScrollBarExtent);
    QWidget *const valueCell = AdvancedSettingsPrivate::createValueCell(&valueWidget, scrollBarExtent);

    window.resize(320, 160);
    table.setGeometry(window.rect());
    table.horizontalHeader()->setStretchLastSection(true);
    table.verticalHeader()->setVisible(false);
    table.setCellWidget(0, 0, valueCell);
    window.show();

    QScrollBar *const overlayScrollBar = table.verticalScrollBar();
    QTRY_VERIFY(overlayScrollBar->maximum() > 0);
    QTRY_VERIFY(valueWidget.isVisible());

    overlayScrollBar->show();
    QVERIFY(overlayScrollBar->isVisible());
    const QPoint overlayPosition = table.viewport()->mapTo(&table
            , QPoint(table.viewport()->width() - scrollBarExtent, 0));
    const QPoint scrollBarPosition = overlayScrollBar->parentWidget()->mapFrom(&table, overlayPosition);
    overlayScrollBar->setGeometry(QRect(scrollBarPosition
            , QSize(scrollBarExtent, table.viewport()->height())));
    overlayScrollBar->raise();

    const QRect valueRect {valueWidget.mapTo(&table, QPoint {}), valueWidget.size()};
    const QRect scrollBarRect {overlayScrollBar->mapTo(&table, QPoint {})
            , overlayScrollBar->size()};
    QVERIFY2(!valueRect.intersects(scrollBarRect)
            , "Value widget intersects overlay scroll bar");

    QCOMPARE(table.cellWidget(0, 0), valueCell);
    QCOMPARE(valueWidget.parentWidget(), valueCell);
    QVERIFY(valueCell->layout());
    QCOMPARE(valueCell->layout()->contentsMargins(), QMargins(scrollBarExtent, 0, scrollBarExtent, 0));
    QCOMPARE(valueCell->layout()->spacing(), 0);

    valueWidget.setValue(valueWidget.value() + 1);
    QCOMPARE(valueChangedSpy.size(), 1);
}

QTEST_MAIN(TestAdvancedSettings)
#include "testadvancedsettings.moc"
