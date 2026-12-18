# Viivakuvakkeet

Tässä kansiossa ovat sovelluksen kuvakkeiden lähdetiedostot viivapiirroksina (SVG).
Sovellus käyttää edelleen kansion `../` PNG-tiedostoja, jotka piirretään näistä.

- Piirrosalue on 24 × 24, viivan päät ja kulmat ovat pyöristetyt, ei täyttöjä.
- Perusväri `#7D8AA3` erottuu sekä vaalealta että tummalta taustalta.
- Merkitysvärit: vihreä `#3DAA6D` (lisää, valmis), punainen `#E0566A` (poista, virhe),
  keltainen `#D99A2B` (varoitus, kansio), sininen `#4A8FE2` (tieto, linkki),
  pinkki `#E85AA5` (apuri, lisäosat).
- Logoja, lippuja, possukuvia ja aloituskuvia ei ole korvattu.

## PNG-tiedostojen piirtäminen uudelleen

```
cd piirra
qmake piirra.pro && make
QT_QPA_PLATFORM=offscreen ./piirra .. ../..
```

Jokainen kuvake piirretään samankokoiseksi kuin vastaava PNG on ennestään, joten
käyttöliittymän asettelu ei muutu.
