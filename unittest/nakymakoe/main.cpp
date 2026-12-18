/*
   Näkymäkoe: käynnistää Kitsaan ilman näyttöä, avaa testikirjanpidon, tallentaa
   yhden tositteen, käy päänäkymät läpi ja tallentaa jokaisesta kuvan.

   Käyttö:
       QT_QPA_PLATFORM=offscreen ./nakymakoe <tuloskansio> <teema>

   Teema on asetuksen "Teema" arvo (0 järjestelmä, 1 vaalea, 2 tumma, 3 Gerlitek).
   Asetukset ja kirjanpito kirjoitetaan tuloskansioon, joten käyttäjän omiin
   Kitsas-asetuksiin ei kosketa.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.
*/
#include <QApplication>
#include <QSettings>
#include <QStyleFactory>
#include <QTimer>
#include <QFile>
#include <QDir>
#include <QFontDatabase>
#include <QListWidget>
#include <QDebug>
#include <QClipboard>
#include <QRadioButton>
#include <QStyle>
#include "db/kirjanpito.h"
#include "sqlite/sqlitemodel.h"
#include "kitupiikkiikkuna.h"
#include "kieli/kielet.h"
#include "maaritys/ulkoasumaaritys.h"
#include "maaritys/maarityssivu.h"
#include "model/tosite.h"
#include "model/tositeviennit.h"
#include "model/tositevienti.h"
#include "db/tositetyyppimodel.h"
#include "db/verotyyppimodel.h"
#include "tools/kitsaslokimodel.h"
#include "pilvi/pilvimodel.h"
#include "versio.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    if (a.arguments().size() < 3) {
        qInfo() << "Käyttö: nakymakoe <tuloskansio> <teema>";
        return 1;
    }
    const QString juuri = a.arguments().value(1);
    QDir().mkpath(juuri + "/kuvat");
    const int teema = a.arguments().value(2).toInt();
    a.setOrganizationName("KitsasTeemaKoe");
    a.setApplicationName("Kitsas");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, juuri + "/asetukset");
    KitsasLokiModel::alusta();
    a.setStyle(QStyleFactory::create("Fusion"));
    Kielet::alustaKielet(":/tr/tulkki.json");
    PilviModel::asetaPilviLoginOsoite(KITSAS_API);
    Kirjanpito kirjanpito;
    Kirjanpito::asetaInstanssi(&kirjanpito);
    kp()->settings()->setValue("Teema", teema);
    UlkoasuMaaritys::alustaTeema(a);
    QFontDatabase::addApplicationFont(":/aloitus/FreeSans.ttf");

    // Offscreen-alustalla leikepöytä on tyhjänä null, mitä liitenäkymä ei kestä.
    QGuiApplication::clipboard()->setText("koe");
    KitupiikkiIkkuna ikkuna;
    ikkuna.resize(1400, 900);
    ikkuna.show();

    const QString kanta = juuri + "/koe.kitsas";
    QFile::remove(kanta);
    QFile::copy(":/testidata/oy.kitsas", kanta);
    QFile::setPermissions(kanta, QFileDevice::WriteUser | QFileDevice::ReadUser);
    kirjanpito.sqlite()->avaaTiedosto(kanta);

    struct Vaihe { int sivu; QString nimi; };
    const QList<Vaihe> vaiheet = {
        {KitupiikkiIkkuna::ALOITUSSIVU, "1-aloitus"},
        {KitupiikkiIkkuna::KIRJAUSSIVU, "2-kirjaus"},
        {KitupiikkiIkkuna::SELAUSSIVU, "3-selaus"},
        {KitupiikkiIkkuna::LASKUTUSSIVU, "4-laskutus"},
        {KitupiikkiIkkuna::TULOSTESIVU, "5-raportit"},
        {KitupiikkiIkkuna::ALVSIVU, "6-alv"},
        {KitupiikkiIkkuna::MAARITYSSIVU, "7-maaritykset"},
    };
    int i = 0;
    QTimer ajastin;
    bool kuvataan = false;
    QObject::connect(&ajastin, &QTimer::timeout, [&] {
        if (!kuvataan) {
            if (i == 0) {
                Tosite tosite;
                const QDate pvm = kp()->tilikaudet()->kirjanpitoLoppuu().addDays(-20);
                tosite.asetaPvm(pvm);
                tosite.asetaTyyppi(TositeTyyppi::TULO);
                tosite.asetaOtsikko("Koemyynti");
                TositeVienti vasta;
                vasta.setPvm(pvm);
                vasta.setTyyppi(TositeVienti::MYYNTI + TositeVienti::VASTAKIRJAUS);
                vasta.setDebet(124.00);
                vasta.setTili(1910);
                tosite.viennit()->lisaa(vasta);
                TositeVienti myynti;
                myynti.setPvm(pvm);
                myynti.setTyyppi(TositeVienti::MYYNTI + TositeVienti::KIRJAUS);
                myynti.setTili(3000);
                myynti.setKredit(124.00);
                tosite.viennit()->lisaa(myynti);
                tosite.tallenna();
            }
            if (i >= vaiheet.size() + 2) { a.quit(); return; }
            if (i >= vaiheet.size()) {
                const QString nappi = i == vaiheet.size() ? "vaaleaTeema" : "gerlitekTeema";
                if (QRadioButton *rb = ikkuna.findChild<QRadioButton*>(nappi)) rb->click();
                else qInfo() << "nappia ei ole" << nappi;
                qInfo() << "vaihto" << nappi << a.style()->name() << a.palette().color(QPalette::Window).name()
                        << kp()->settings()->value("Teema").toInt();
                kuvataan = true;
                return;
            }
            ikkuna.valitseSivu(vaiheet[i].sivu);
            if (vaiheet[i].sivu == KitupiikkiIkkuna::MAARITYSSIVU) {
                if (MaaritysSivu *ms = ikkuna.findChild<MaaritysSivu*>()) {
                    if (QListWidget *lista = ms->findChild<QListWidget*>()) {
                        for (int r = 0; r < lista->count(); r++)
                            if (lista->item(r)->text() == QString::fromUtf8("Käyttöliittymä")) {
                                lista->setCurrentRow(r);
                                ms->valitseSivu(lista->item(r));
                            }
                    }
                }
            }
            kuvataan = true;
        } else {
            const QString nimi = i < vaiheet.size() ? vaiheet[i].nimi : QString("vaihto%1").arg(i);
            const QString polku = QString("%1/kuvat/t%2-%3.png").arg(juuri).arg(teema).arg(nimi);
            qInfo() << "kuva" << polku << ikkuna.grab().save(polku);
            kuvataan = false;
            i++;
        }
    });
    ajastin.start(1500);
    return a.exec();
}
