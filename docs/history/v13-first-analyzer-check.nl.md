# Eerste passieve V13-controle, 15 oktober 2026

Twee afzonderlijke opnames van 500 ms, 12 MHz, fysiek CH1/sigrok D0 op drain.
Er zijn geen seriële commando's gestuurd en geen effecten bewust gewijzigd.
De telefoonactiviteit en geselecteerde modus waren niet onafhankelijk gelogd;
dit zijn dus geen aantoonbaar onbelaste wifi-referenties.

Bronnen:
- `hello_fairy_lab/results/20261015_232624_v13_wifi_reference_524500/capture.sr`
- `hello_fairy_lab/results/20261015_232749_v13_wifi_reference_repeat_571600/capture.sr`

Beide ruwe opnames bevatten veel LOW-eilandjes van precies één sample,
83,333 ns. Die volgen op een HIGH-stukje van vier of vijf samples na een
stijgende flank. Hierdoor herkennen de onbewerkte decoders geen volledige
frames. Dit is een echte eigenschap van de gedigitaliseerde opname; er is
geen bewijs dat de MOSFET-gate zulke pulsen genereert of dat wifi ze veroorzaakt.
Ringing, threshold-kruisingen en meeteffecten zijn mogelijke verklaringen.
De betekenis voor de LED-ontvanger is niet vastgesteld.

Uitsluitend als diagnostiek zijn begrensde één-sample-LOW-eilandjes in een
aparte kopie op HIGH gezet. In de eerste opname zijn 58.468 samples aangepast,
in de tweede 58.306. De originele .bin/.sr-bestanden zijn ongewijzigd.

Daarna zijn in iedere opname vier volledige 400-pixelblokken en vijf
259-pixelblokken herkenbaar. Alle acht controleerbare prefixrelaties over
beide opnames komen overeen met het voorgaande volledige frame. Headers zijn
00 01. Er zijn geen onverwachte bloklengtes in de gefilterde kopieën.
Er zijn in beide ruwe opnames geen interne intervallen van 100 µs of langer.

Na reconstructie uit de gemeten payload en aanpassing voor het relatieve
klokverschil is de grootste afwijking van een flank ongeveer 0,113 µs.
Het relatieve klokverschil is circa 124–126 ppm; geen van beide klokken is
onafhankelijk gekalibreerd. Dit past bij het protocolmodel na filtering;
het bewijst niet dat de ruwe elektrische signalen foutloos zijn.

Nog uit te voeren: een gecoördineerde opname tijdens effectwissels en
schuifbediening op de telefoon. Indien nodig een scopevergelijking van drain
en gate om de korte dipjes te onderzoeken. Geen hardwarewijziging uitgevoerd.
