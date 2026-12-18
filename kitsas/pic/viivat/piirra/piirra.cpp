/*
   Piirtää kansion SVG-kuvakkeet PNG-tiedostoiksi.

   Käyttö: piirra <svg-kansio> <png-kansio> [tuloskansio]

   Jokainen <nimi>.svg piirretään samankokoiseksi kuin png-kansion <nimi>.png,
   ja tulos kirjoitetaan tuloskansioon (oletuksena png-kansioon, jolloin vanha
   kuva korvautuu). Kuvasuhde säilyy ja kuva keskitetään.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#include <QGuiApplication>
#include <QDir>
#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QSvgRenderer>
#include <QTextStream>

int main(int argc, char **argv)
{
    QGuiApplication a(argc, argv);
    QTextStream out(stdout);
    if (a.arguments().size() < 3) {
        out << "Käyttö: piirra <svg-kansio> <png-kansio> [tuloskansio]\n";
        return 1;
    }
    const QDir svgt(a.arguments().value(1));
    const QDir pngt(a.arguments().value(2));
    const QDir tulos(a.arguments().value(3, pngt.path()));
    int piirretty = 0;
    for (const QString &tiedosto : svgt.entryList({"*.svg"}, QDir::Files)) {
        const QString nimi = tiedosto.chopped(4) + ".png";
        const QSize koko = QImageReader(pngt.filePath(nimi)).size();
        if (!koko.isValid()) {
            out << "Ohitetaan " << tiedosto << ": ei vastaavaa png-tiedostoa\n";
            continue;
        }
        QSvgRenderer piirtaja(svgt.filePath(tiedosto));
        if (!piirtaja.isValid()) {
            out << "Virheellinen svg: " << tiedosto << "\n";
            return 2;
        }
        QImage kuva(koko, QImage::Format_ARGB32_Premultiplied);
        kuva.fill(Qt::transparent);
        const QSizeF sovitettu = piirtaja.viewBoxF().size().scaled(koko, Qt::KeepAspectRatio);
        const QRectF alue((koko.width() - sovitettu.width()) / 2, (koko.height() - sovitettu.height()) / 2,
                          sovitettu.width(), sovitettu.height());
        QPainter p(&kuva);
        p.setRenderHint(QPainter::Antialiasing);
        piirtaja.render(&p, alue);
        p.end();
        if (!kuva.save(tulos.filePath(nimi))) {
            out << "Tallennus epäonnistui: " << nimi << "\n";
            return 3;
        }
        piirretty++;
    }
    out << "Piirretty " << piirretty << " kuvaketta\n";
    return 0;
}
