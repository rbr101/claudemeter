# Claudemeter

Laat je Claude-verbruik zien (5-uurssessie en week) op een Guition JC4827W543C
(ESP32-S3, 4 MB flash, 8 MB PSRAM, 480x272). Werkt zelfstandig via wifi, zonder app op een computer.

## In gebruik nemen

1. Maak een token in de terminal: `claude setup-token`
2. Verbind met het wifi-netwerk dat op het scherm staat en open http://192.168.4.1
3. Vul je wifi (2,4 GHz) en het token in en tik op **Opslaan en meten**

Het tandwiel op het scherm opent de instellingen opnieuw.

## Hoe het meet

De meter stuurt een bericht van één token naar de Claude API en leest de limieten uit de
antwoordheaders. Een bericht start een 5-uursvenster als er geen loopt. Daarom meet hij uit
zichzelf alleen binnen een lopend venster; anders wacht hij op **Meet nu**. Dat is te veranderen
in de instellingen.

De headers `anthropic-ratelimit-unified-*` staan niet in de API-documentatie en kunnen veranderen.

## Veiligheid

Wifi-wachtwoord en token staan onversleuteld in het flashgeheugen: wie het apparaat heeft, kan ze
uitlezen. Trek het token in als je het apparaat kwijtraakt. Het token gaat alleen naar
`api.anthropic.com`, met controle van het certificaat.

## Bouwen

```sh
pio run -t upload           # firmware
pio test -e native          # tests van de meetregels
pio run -e demo -t upload   # verzonnen cijfers, schermen 1..9
tools/screenshot.py POORT scherm.png [1..9]
```
