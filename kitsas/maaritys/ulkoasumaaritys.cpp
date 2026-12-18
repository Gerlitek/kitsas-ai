/*
   Copyright (C) 2019 Arto Hyvättinen

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <http://www.gnu.org/licenses/>.
*/

#include "ulkoasumaaritys.h"
#include "db/kirjanpito.h"

#include "ui_ulkoasumaaritys.h"

#include <QSettings>
#include <QApplication>
#include <QGuiApplication>
#include <QStyle>
#include <QStyleFactory>
#include <QStyleHints>
#include <QProxyStyle>
#include <QFontDatabase>
#include <QStyleOption>
#include <QPainter>
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#include <QAccessibilityHints>
#endif
#include <QEvent>
#include <QTimer>
#include <QWidget>
#include <memory>
#include "kieli/kielet.h"
#include "saldodock/saldodock.h"
#include <QMessageBox>

namespace {

enum TeemaAsetus {
    JarjestelmanTeema = 0,
    VaaleaTeema = 1,
    TummaTeema = 2,
    GerlitekTeema = 3
};

// Linuxissa järjestelmän väriteemaa ei saada käyttöön luotettavasti.
bool kiinteatPaletit()
{
#ifdef Q_OS_LINUX
    return true;
#else
    return false;
#endif
}

// Teemavalinta vaatii korkean kontrastin tunnistuksen, joka tuli Qt 6.10:ssä.
// Vanhemmilla versioilla käytetään aina järjestelmän värejä.
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
QPalette fusionStandardPalette()
{
    std::unique_ptr<QStyle> fusionStyle(QStyleFactory::create("Fusion"));
    return fusionStyle ? fusionStyle->standardPalette() : QPalette();
}

void setDisabledGroup(QPalette &palette,
                      const QColor &text,
                      const QColor &window,
                      const QColor &base,
                      const QColor &button,
                      const QColor &highlight,
                      const QColor &highlightedText)
{
    palette.setColor(QPalette::Disabled, QPalette::WindowText, text);
    palette.setColor(QPalette::Disabled, QPalette::Text, text);
    palette.setColor(QPalette::Disabled, QPalette::ButtonText, text);
    palette.setColor(QPalette::Disabled, QPalette::ToolTipText, text);
    palette.setColor(QPalette::Disabled, QPalette::PlaceholderText, text);
    palette.setColor(QPalette::Disabled, QPalette::Window, window);
    palette.setColor(QPalette::Disabled, QPalette::Base, base);
    palette.setColor(QPalette::Disabled, QPalette::AlternateBase, base);
    palette.setColor(QPalette::Disabled, QPalette::Button, button);
    palette.setColor(QPalette::Disabled, QPalette::ToolTipBase, window);
    palette.setColor(QPalette::Disabled, QPalette::Highlight, highlight);
    palette.setColor(QPalette::Disabled, QPalette::HighlightedText, highlightedText);
    palette.setColor(QPalette::Disabled, QPalette::Light, button);
    palette.setColor(QPalette::Disabled, QPalette::Midlight, button);
    palette.setColor(QPalette::Disabled, QPalette::Mid, button);
    palette.setColor(QPalette::Disabled, QPalette::Dark, text);
    palette.setColor(QPalette::Disabled, QPalette::Shadow, text);
}

QPalette fusionDarkPalette()
{
    QPalette palette = fusionStandardPalette();
    const QColor window(53, 53, 53);
    const QColor base(35, 35, 35);
    const QColor alternate(45, 45, 45);
    const QColor button(53, 53, 53);
    const QColor text(Qt::white);
    const QColor highlight(42, 130, 218);
    const QColor disabledText(127, 127, 127);

    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, alternate);
    palette.setColor(QPalette::ToolTipBase, window);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, button);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, Qt::red);
    palette.setColor(QPalette::Link, highlight);
    palette.setColor(QPalette::LinkVisited, QColor(156, 100, 220));
    palette.setColor(QPalette::Highlight, highlight);
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Light, QColor(90, 90, 90));
    palette.setColor(QPalette::Midlight, QColor(70, 70, 70));
    palette.setColor(QPalette::Mid, QColor(60, 60, 60));
    palette.setColor(QPalette::Dark, QColor(25, 25, 25));
    palette.setColor(QPalette::Shadow, QColor(20, 20, 20));
    palette.setColor(QPalette::PlaceholderText, disabledText);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, highlight);
#endif
    setDisabledGroup(palette, disabledText, window, base, button,
                     QColor(70, 70, 70), disabledText);
    return palette;
}

QPalette fusionLightPalette()
{
    QPalette palette = fusionStandardPalette();
    const QColor window(239, 239, 239);
    const QColor base(Qt::white);
    const QColor alternate(245, 245, 245);
    const QColor button(239, 239, 239);
    const QColor text(Qt::black);
    const QColor highlight(42, 130, 218);
    const QColor disabledText(127, 127, 127);

    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, alternate);
    palette.setColor(QPalette::ToolTipBase, base);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, button);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, Qt::red);
    palette.setColor(QPalette::Link, QColor(0, 122, 204));
    palette.setColor(QPalette::LinkVisited, QColor(102, 51, 153));
    palette.setColor(QPalette::Highlight, highlight);
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Light, QColor(255, 255, 255));
    palette.setColor(QPalette::Midlight, QColor(225, 225, 225));
    palette.setColor(QPalette::Mid, QColor(185, 185, 185));
    palette.setColor(QPalette::Dark, QColor(120, 120, 120));
    palette.setColor(QPalette::Shadow, QColor(80, 80, 80));
    palette.setColor(QPalette::PlaceholderText, disabledText);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, highlight);
#endif
    setDisabledGroup(palette, disabledText, window, alternate, button,
                     QColor(200, 200, 200), QColor(80, 80, 80));
    return palette;
}

// Tumma teema, jossa on sinertävän tummat pinnat ja orkideanpunainen korostus.
QPalette gerlitekPalette()
{
    QPalette palette = fusionStandardPalette();
    const QColor window(0x15, 0x19, 0x23);
    const QColor base(0x0F, 0x11, 0x15);
    const QColor alternate(0x1B, 0x20, 0x30);
    const QColor button(0x25, 0x2D, 0x3F);
    const QColor text(0xE7, 0xE8, 0xEA);
    const QColor korostus(0xE8, 0x5A, 0xA5);
    // Valinnan tausta on korostusväriä tummempi, jotta valkoinen teksti erottuu siitä.
    const QColor highlight(0xB2, 0x3F, 0x7C);
    const QColor disabledText(0x6B, 0x72, 0x80);

    palette.setColor(QPalette::Window, window);
    palette.setColor(QPalette::WindowText, text);
    palette.setColor(QPalette::Base, base);
    palette.setColor(QPalette::AlternateBase, alternate);
    palette.setColor(QPalette::ToolTipBase, alternate);
    palette.setColor(QPalette::ToolTipText, text);
    palette.setColor(QPalette::Text, text);
    palette.setColor(QPalette::Button, button);
    palette.setColor(QPalette::ButtonText, text);
    palette.setColor(QPalette::BrightText, QColor(0xFF, 0x6B, 0x6B));
    palette.setColor(QPalette::Link, korostus);
    palette.setColor(QPalette::LinkVisited, QColor(0xB9, 0x8A, 0xE0));
    palette.setColor(QPalette::Highlight, highlight);
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::Light, QColor(0x4A, 0x55, 0x70));
    palette.setColor(QPalette::Midlight, QColor(0x33, 0x3D, 0x54));
    palette.setColor(QPalette::Mid, QColor(0x25, 0x2D, 0x3F));
    palette.setColor(QPalette::Dark, QColor(0x0A, 0x0C, 0x10));
    palette.setColor(QPalette::Shadow, QColor(0x05, 0x06, 0x08));
    palette.setColor(QPalette::PlaceholderText, QColor(0x7F, 0x86, 0x94));
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, korostus);
#endif
    setDisabledGroup(palette, disabledText, window, base, alternate,
                     QColor(0x3A, 0x2A, 0x3A), disabledText);
    return palette;
}

// Fusion piirtää valintaruutujen ja -nappien reunat ikkunan väriä tummempina,
// jolloin ne eivät erotu hyvin tummalta taustalta. Tyyli piirtää niille
// näkyvän reunan.
class GerlitekTyyli : public QProxyStyle
{
public:
    GerlitekTyyli() : QProxyStyle(QStyleFactory::create("Fusion")) {}

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option,
                       QPainter *painter, const QWidget *widget) const override
    {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        if (element != PE_IndicatorRadioButton && element != PE_IndicatorCheckBox)
            return;

        const bool valittu = option->state & (State_On | State_NoChange);
        QColor reuna = option->palette.color(QPalette::Light);
        if (!(option->state & State_Enabled))
            reuna = option->palette.color(QPalette::Active, QPalette::Midlight);
        else if (valittu)
            reuna = option->palette.color(QPalette::Link);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing);
        painter->setPen(QPen(reuna, 1));
        painter->setBrush(Qt::NoBrush);
        if (element == PE_IndicatorRadioButton)
            painter->drawEllipse(QRectF(option->rect).adjusted(1.5, 1.5, -1.5, -1.5));
        else
            painter->drawRoundedRect(QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5), 2, 2);
        painter->restore();
    }
};

QString alkuperainenTyyli;
bool gerlitekTyyliKaytossa = false;
bool interLadattu = false;

// Gerlitek-teeman oletuskirjasin on sovelluksen mukana tuleva Inter.
QFont gerlitekFontti()
{
    if (!interLadattu) {
        interLadattu = true;
        QFontDatabase::addApplicationFont(":/aloitus/Inter-Regular.ttf");
        QFontDatabase::addApplicationFont(":/aloitus/Inter-Bold.ttf");
        QFontDatabase::addApplicationFont(":/aloitus/Inter-Italic.ttf");
    }
    QFont fontti = UlkoasuMaaritys::oletusfontti__;
    fontti.setFamilies({"Inter"});
    return fontti;
}

void asetaTyyli(QApplication &app, bool gerlitek)
{
    if (gerlitek == gerlitekTyyliKaytossa)
        return;
    if (gerlitek) {
        alkuperainenTyyli = app.style()->name();
        app.setStyle(new GerlitekTyyli);
    } else {
        app.setStyle(QStyleFactory::create(alkuperainenTyyli));
    }
    gerlitekTyyliKaytossa = gerlitek;
}

// Palauttaa teema-asetusta vastaavan kiinteän paletin.
QPalette teemanPaletti(int teema)
{
    if (teema == GerlitekTeema)
        return gerlitekPalette();
    const bool tumma = teema == TummaTeema
            || (teema == JarjestelmanTeema
                && QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark);
    return tumma ? fusionDarkPalette() : fusionLightPalette();
}

#if defined(Q_OS_MACOS) || defined(Q_OS_WIN)
int valittuTeema = JarjestelmanTeema;

bool korkeaKontrastiKaytossa()
{
    return QGuiApplication::styleHints()->accessibility()->contrastPreference()
            == Qt::ContrastPreference::HighContrast;
}
#endif

void asetaVarimaailma(int teema)
{
    QStyleHints *hints = QGuiApplication::styleHints();
    switch (teema) {
    case VaaleaTeema:
        hints->setColorScheme(Qt::ColorScheme::Light);
        break;
    case TummaTeema:
    case GerlitekTeema:
        hints->setColorScheme(Qt::ColorScheme::Dark);
        break;
    default:
        hints->unsetColorScheme();
        break;
    }
}

#if defined(Q_OS_MACOS)
// Macilla käytetään aina omia paletteja. Korkean kontrastin tilassa
// käytetään järjestelmän värejä, jotta kontrastimuutokset näkyvät.
bool kiinteaPalettiKaytossa = false;
bool palettiaAsetetaan = false;

QPalette kiinteaPaletti()
{
    return teemanPaletti(valittuTeema);
}

void asetaPaletti(const QPalette &paletti)
{
    palettiaAsetetaan = true;
    QApplication::setPalette(paletti);
    palettiaAsetetaan = false;
}

void paivitaMacPaletti()
{
    if (korkeaKontrastiKaytossa()) {
        if (kiinteaPalettiKaytossa) {
            kiinteaPalettiKaytossa = false;
            asetaPaletti(QPalette());
        }
        return;
    }
    kiinteaPalettiKaytossa = true;
    asetaPaletti(kiinteaPaletti());
}

// Alusta voi korvata kiinteän paletin omallaan.
void palautaKiinteaPaletti()
{
    if (palettiaAsetetaan || !kiinteaPalettiKaytossa || korkeaKontrastiKaytossa())
        return;

    const QPalette haluttu = kiinteaPaletti();
    const QPalette nykyinen = QApplication::palette();
    for (QPalette::ColorRole rooli : {QPalette::Window, QPalette::Base,
                                      QPalette::Text, QPalette::Highlight}) {
        if (nykyinen.color(QPalette::Active, rooli) != haluttu.color(QPalette::Active, rooli)) {
            asetaPaletti(haluttu);
            return;
        }
    }
}
#elif defined(Q_OS_WIN)
bool kiinteaPalettiKaytossa = false;
bool vuorotteluaKorjataan = false;

QColor sekoitaVari(const QColor &pohja, const QColor &lisa, float osuus)
{
    return QColor::fromRgbF(pohja.redF() + (lisa.redF() - pohja.redF()) * osuus,
                            pohja.greenF() + (lisa.greenF() - pohja.greenF()) * osuus,
                            pohja.blueF() + (lisa.blueF() - pohja.blueF()) * osuus);
}

// Qt ei aseta Windowsin korkean kontrastin teemoissa AlternateBase-väriä,
// jolloin tummissa teemoissa joka toinen rivi jää vaaleaksi. Väri lasketaan
// teeman omista väreistä, ja sovellukselle asetetaan vain se, jotta muut
// värit seuraavat edelleen järjestelmän teemaa.
void korjaaVuorottelevaRivi()
{
    if (vuorotteluaKorjataan || !korkeaKontrastiKaytossa())
        return;

    QPalette paletti = QGuiApplication::palette();
    for (QPalette::ColorGroup ryhma : {QPalette::Active, QPalette::Inactive, QPalette::Disabled}) {
        paletti.setColor(ryhma, QPalette::AlternateBase,
                         sekoitaVari(paletti.color(ryhma, QPalette::Base),
                                     paletti.color(ryhma, QPalette::Text), 0.12f));
    }

    vuorotteluaKorjataan = true;
    QApplication::setPalette(paletti);
    vuorotteluaKorjataan = false;
}

// Windowsissa käytetään aina kiinteää palettia, paitsi korkean kontrastin
// tilassa, jolloin järjestelmän värit säilytetään.
void sovellaWindowsTeema()
{
    if (korkeaKontrastiKaytossa()) {
        if (kiinteaPalettiKaytossa) {
            kiinteaPalettiKaytossa = false;
            QApplication::setPalette(QPalette());
        }
        korjaaVuorottelevaRivi();
        return;
    }

    kiinteaPalettiKaytossa = true;
    QApplication::setPalette(teemanPaletti(valittuTeema));
}
#endif
#endif

bool tyylipaivitysOdottaa = false;

// Tyylimääritysten palette(...)-viittaukset lasketaan vain tyyliä
// asetettaessa. Päivitys ajastetaan, koska widgettien paletit päivittyvät
// vasta sovelluksen palettitapahtuman jälkeen.
void ajastaTyylipaivitys()
{
    if (tyylipaivitysOdottaa)
        return;
    tyylipaivitysOdottaa = true;
    QTimer::singleShot(0, qApp, [] {
        tyylipaivitysOdottaa = false;
        const QWidgetList widgets = QApplication::allWidgets();
        for (QWidget *widget : widgets) {
            const QString tyyli = widget->styleSheet();
            if (tyyli.contains("palette(", Qt::CaseInsensitive)) {
                widget->setStyleSheet(QString());
                widget->setStyleSheet(tyyli);
            }
        }
    });
}

class PalettiSuodatin : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::ApplicationPaletteChange && watched == qApp) {
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#if defined(Q_OS_MACOS)
            palautaKiinteaPaletti();
#elif defined(Q_OS_WIN)
            korjaaVuorottelevaRivi();
#endif
#endif
            ajastaTyylipaivitys();
        }
        return QObject::eventFilter(watched, event);
    }
};

} // namespace

UlkoasuMaaritys::UlkoasuMaaritys() :
    MaaritysWidget(),
    ui(new Ui::Ulkoasu)
{
    ui->setupUi(this);

    for(int i=8; i < 21; i++) {
        ui->kokoCombo->addItem(QString("%1 pt").arg(i), i);
    }

    ui->kokoCombo->setCurrentIndex(4);
    ui->fonttiCombo->setCurrentFont(QFont("FreeSans"));

    connect(ui->oletusfontti, &QRadioButton::clicked, this, &UlkoasuMaaritys::asetaFontti);
    connect(ui->omafontti, &QRadioButton::clicked, this, &UlkoasuMaaritys::asetaFontti);
    connect(ui->fonttiCombo, &QFontComboBox::currentFontChanged, this, &UlkoasuMaaritys::asetaFontti);
    connect(ui->kokoCombo, &QComboBox::currentTextChanged, this, &UlkoasuMaaritys::asetaFontti);
    connect(ui->saldotCheck, &QCheckBox::clicked, this, &UlkoasuMaaritys::naytaSaldot);
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    connect(ui->jarjestelmaTeema, &QRadioButton::clicked, this, &UlkoasuMaaritys::vaihdaTeema);
    connect(ui->vaaleaTeema, &QRadioButton::clicked, this, &UlkoasuMaaritys::vaihdaTeema);
    connect(ui->tummaTeema, &QRadioButton::clicked, this, &UlkoasuMaaritys::vaihdaTeema);
    connect(ui->gerlitekTeema, &QRadioButton::clicked, this, &UlkoasuMaaritys::vaihdaTeema);
#ifdef Q_OS_WIN
    connect(QGuiApplication::styleHints()->accessibility(), &QAccessibilityHints::contrastPreferenceChanged,
            this, &UlkoasuMaaritys::paivitaTeemaValinnat);
#endif
    if (kiinteatPaletit())
        ui->jarjestelmaTeema->hide();
#else
    ui->teemaGroup->hide();
#endif

    connect( ui->fiKieli, &QRadioButton::clicked, this, &UlkoasuMaaritys::vaihdaKieli);
    connect( ui->svKieli, &QRadioButton::clicked, this, &UlkoasuMaaritys::vaihdaKieli);
    connect( ui->enKieli, &QRadioButton::clicked, this, &UlkoasuMaaritys::vaihdaKieli);
    connect( ui->tilikarttaKieli, &KieliCombo::currentTextChanged, this, &UlkoasuMaaritys::vaihdaTilikarttaKieli);

    connect( ui->pikaPdfCheck, &QRadioButton::clicked, this, [] (bool checked) { kp()->settings()->setValue("PikaPdf", checked); });
}

UlkoasuMaaritys::~UlkoasuMaaritys()
{
    delete ui;
}

bool UlkoasuMaaritys::nollaa()
{

    QString fonttinimi = kp()->settings()->value("Fontti").toString();
    int koko = kp()->settings()->value("FonttiKoko").toInt();

    if( fonttinimi.isEmpty()) {
        ui->oletusfontti->setChecked(true);

    }
    else {
        ui->omafontti->setChecked(true);
        ui->fonttiCombo->setCurrentFont(QFont(fonttinimi));
        ui->kokoCombo->setCurrentText(QString("%1 pt").arg(koko));
    }

    ui->fonttiCombo->setEnabled( !fonttinimi.isEmpty() );
    ui->kokoCombo->setEnabled( !fonttinimi.isEmpty());

    ui->fiKieli->setChecked( Kielet::instanssi()->uiKieli() == "fi" );
    ui->svKieli->setChecked( Kielet::instanssi()->uiKieli() == "sv" );
    ui->enKieli->setChecked( Kielet::instanssi()->uiKieli() == "en" );

    ui->karttakieliGroup->setVisible( kp()->yhteysModel() );
    ui->tilikarttaKieli->valitse( Kielet::instanssi()->nykyinen() );

    ui->saldotCheck->setChecked( kp()->settings()->value("SaldoDock").toBool() );

    ui->pikaPdfCheck->setChecked( kp()->settings()->value("PikaPdf").toBool() );

    switch (teemaAsetus()) {
    case VaaleaTeema:
        ui->vaaleaTeema->setChecked(true);
        break;
    case TummaTeema:
        ui->tummaTeema->setChecked(true);
        break;
    case GerlitekTeema:
        ui->gerlitekTeema->setChecked(true);
        break;
    case JarjestelmanTeema:
    default:
        ui->jarjestelmaTeema->setChecked(true);
        break;
    }
    paivitaTeemaValinnat();

    return true;
}

void UlkoasuMaaritys::paivitaTeemaValinnat()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0) && defined(Q_OS_WIN)
    const bool korkeaKontrasti = korkeaKontrastiKaytossa();
    ui->jarjestelmaTeema->setEnabled(!korkeaKontrasti);
    ui->vaaleaTeema->setEnabled(!korkeaKontrasti);
    ui->tummaTeema->setEnabled(!korkeaKontrasti);
    ui->gerlitekTeema->setEnabled(!korkeaKontrasti);
    ui->korkeaKontrastiInfo->setVisible(korkeaKontrasti);
#endif
}

void UlkoasuMaaritys::asetaFontti()
{
    if( ui->oletusfontti->isChecked()) {
        kp()->settings()->remove("Fontti");
        qApp->setFont( teemanOletusfontti() );
    } else {
        QFont fontti = ui->fonttiCombo->currentFont();
        qApp->setFont( QFont( fontti.family(), ui->kokoCombo->currentData().toInt() ) );
        kp()->settings()->setValue("Fontti", fontti.family());
        kp()->settings()->setValue("FonttiKoko", ui->kokoCombo->currentData().toInt());
    }
}

void UlkoasuMaaritys::naytaSaldot(bool naytetaanko)
{
    kp()->settings()->setValue("SaldoDock", naytetaanko);
    SaldoDock::dock()->alusta();
}

void UlkoasuMaaritys::vaihdaTeema()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    int teema = JarjestelmanTeema;
    if (ui->vaaleaTeema->isChecked()) {
        teema = VaaleaTeema;
    } else if (ui->tummaTeema->isChecked()) {
        teema = TummaTeema;
    } else if (ui->gerlitekTeema->isChecked()) {
        teema = GerlitekTeema;
    }

    kp()->settings()->setValue("Teema", teema);
    if (QApplication *app = qobject_cast<QApplication *>(QCoreApplication::instance())) {
        asetaTeema(*app, teema);
    }
#endif
}

void UlkoasuMaaritys::vaihdaKieli()
{
    if( ui->svKieli->isChecked()) {
        Kielet::instanssi()->valitseUiKieli("sv");
        ui->tilikarttaKieli->valitse("sv");
    } else if( ui->enKieli->isChecked()) {
        Kielet::instanssi()->valitseUiKieli("en");
        ui->tilikarttaKieli->valitse("en");
    } else {
        Kielet::instanssi()->valitseUiKieli("fi");
        ui->tilikarttaKieli->valitse("fi");
    }

    QMessageBox::information(this, tr("Kieli vaihdettu"),
                             tr("Käynnistä kielen vaihtamisen jälkeen ohjelma uudelleen, "
                                "jotta valitsemasi kieli tulee käyttöön kaikissa näkymissä."));
}

void UlkoasuMaaritys::vaihdaTilikarttaKieli()
{
    Kielet::instanssi()->valitseKieli( ui->tilikarttaKieli->kieli() );
    QString kieliAvain = kp()->asetukset()->uid() + "/kieli";
    if( ui->tilikarttaKieli->kieli() == Kielet::instanssi()->uiKieli())
        kp()->settings()->remove(kieliAvain);
    else
        kp()->settings()->setValue(kieliAvain, ui->tilikarttaKieli->kieli());
}

QFont UlkoasuMaaritys::teemanOletusfontti()
{
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
    if (teemaAsetus() == GerlitekTeema)
        return gerlitekFontti();
#endif
    return oletusfontti__;
}

int UlkoasuMaaritys::teemaAsetus()
{
    const int teema = kp() ? kp()->settings()->value("Teema", JarjestelmanTeema).toInt()
                           : JarjestelmanTeema;
    if (kiinteatPaletit() && teema == JarjestelmanTeema)
        return VaaleaTeema;
    return teema;
}

#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
void UlkoasuMaaritys::asetaTeema(QApplication &app, int teemaAsetus)
{
    // Tyyli vaihdetaan ennen palettia, koska tyylin vaihto voi nollata paletin.
    asetaTyyli(app, teemaAsetus == GerlitekTeema);
    // Käyttäjän itse valitsemaa kirjasinta ei korvata.
    if (kp() && kp()->settings()->value("Fontti").toString().isEmpty())
        app.setFont(teemaAsetus == GerlitekTeema ? gerlitekFontti() : oletusfontti__);
#if defined(Q_OS_MACOS)
    valittuTeema = teemaAsetus;
    asetaVarimaailma(teemaAsetus);
    paivitaMacPaletti();
#elif defined(Q_OS_WIN)
    valittuTeema = (teemaAsetus == VaaleaTeema || teemaAsetus == TummaTeema
                    || teemaAsetus == GerlitekTeema)
            ? teemaAsetus : JarjestelmanTeema;
    // Värimaailma asetetaan myös Windowsissa, koska se määrää otsikkopalkin värin.
    asetaVarimaailma(valittuTeema);
    sovellaWindowsTeema();
#else
    if (kiinteatPaletit()) {
        const int teema = (teemaAsetus == TummaTeema || teemaAsetus == GerlitekTeema)
                ? teemaAsetus : VaaleaTeema;
        asetaVarimaailma(teema);
        app.setPalette(teemanPaletti(teema));
        return;
    }

    asetaVarimaailma(teemaAsetus);
#endif
}
#endif

void UlkoasuMaaritys::alustaTeema(QApplication &app)
{
    oletusfontti__ = app.font();
    app.installEventFilter(new PalettiSuodatin(&app));
#if QT_VERSION >= QT_VERSION_CHECK(6, 10, 0)
#if defined(Q_OS_MACOS)
    QStyleHints *hints = QGuiApplication::styleHints();
    QObject::connect(hints, &QStyleHints::colorSchemeChanged,
                     &app, [](Qt::ColorScheme) { paivitaMacPaletti(); });
    QObject::connect(hints->accessibility(), &QAccessibilityHints::contrastPreferenceChanged,
                     &app, [](Qt::ContrastPreference) { paivitaMacPaletti(); });
#elif defined(Q_OS_WIN)
    QStyleHints *hints = QGuiApplication::styleHints();
    QObject::connect(hints, &QStyleHints::colorSchemeChanged, &app, &sovellaWindowsTeema);
    QObject::connect(hints->accessibility(), &QAccessibilityHints::contrastPreferenceChanged,
                     &app, &sovellaWindowsTeema);
#endif
    asetaTeema(app, teemaAsetus());
#endif
}

QFont UlkoasuMaaritys::oletusfontti__ = QFont();
