# Implementatie en grenzen

## Pulsuitzending

De RMT-callback, sample-naar-tickconversie, meetgegevens, encoder en
bufferwisselfunctie zijn bytegelijk aan V12. Twee interne RAM-buffers bevatten
elk een volledige transmissiecontext. De hoofdtaak schrijft uitsluitend de
vrije buffer; de ISR wisselt bij cursor 0, na een volledige context, met behoud
van de modulo-3-timingfase. De volledige 400-pixelpayload en de kortere prefix
van 259 pixels horen altijd bij hetzelfde beeld. Geen nieuwe header, padding
of pauze toegevoegd. GPIO18 blijft de inverse van het gemeten drainsignaal.

HTTP- en seriële verwerking lopen in dezelfde Arduino-hoofdtaak. Er zijn geen
concurrerende schrijvers van effectinstellingen of RGB-werkgeheugen.
Gegenereerde effecten wisselen via de vrije buffer binnen dezelfde oneindige
RMT-transactie. Bij een al wachtend beeld wordt dat beeld eerst afgemaakt;
snelle bediening wordt samengevoegd naar de laatst gekozen instellingen.
De webstatus noemt de geselecteerde mode; die kan ongeveer twee contexten
voorlopen op het elektrisch zichtbare beeld. Encoded-tellers bewijzen geen
fysieke voltooiing of afwezigheid van underruns.

Na een seriële stop, frame-only-diagnose of originele referentiemodus gebruikt
de webbediening de bestaande stop/startprocedure om contextmodus te herstellen.
Seriële diagnosecommando's zijn bewust ongewijzigd, inclusief hun onderbreking.

## Wifi

Eigen WPA2-toegangspunt op kanaal 6, twee clients maximaal. Geen stationmodus,
DNS, OTA, configuratieopslag, filesystem of externe webresources. HTTP-poort 80;
uitsluitend gegenereerde modes 5–23 via POST `/api/set`, met strikte numerieke
bereikcontrole. GET `/api/state` rapporteert toestand en vrij heapgeheugen.
De telefoon haalt status om de 2,5 seconden op; verzoeken hebben een timeout.
De ingebouwde Arduino WebServer verwerkt één client tegelijk. De UI blokkeert
dubbele gelijktijdige wijzigingen en handelt verbindingsverlies af.

Wifi wordt geïnitialiseerd terwijl de pulsuitzending nog niet loopt. Daarmee
vinden eerste radio-initialisatie en eventuele PHY/NVS-kalibratie vóór TX plaats.
De applicatie schrijft tijdens replay geen instellingen naar flash.

De geïnstalleerde SDK gebruikt Arduino-core 1 en wifi-taakcore 0. RMT wordt
vanuit setup op de Arduino-core aangemaakt, met interruptprioriteit 3 en
256 hardware-symbolen. Dit is risicobeperking, geen timinggarantie.
`CONFIG_RMT_TX_ISR_CACHE_SAFE` staat in de geïnstalleerde SDK uit. De eigen
callback staat in IRAM en de pulsbuffers in intern RAM, maar dat maakt niet de
gehele driver automatisch cacheveilig. Een gewone sketchmacro verandert de
voorgecompileerde SDK niet. Geen claim van volledig wifi-veilige uitzending.

Espressif documenteert dat interruptvertraging een RMT-underrun kan geven:
https://docs.espressif.com/projects/esp-idf/en/release-v5.4/esp32/api-reference/peripherals/rmt.html
Daarom blijft een analyzeropname met actieve telefoonbediening vereist.

## Grenzen

Geen stroommeting of garantie over maximaal ledvermogen; het bestaande maximum
31 blijft staan. Nieuwe effecten zijn visueel gesimuleerd, niet op hardware
beoordeeld. Handmatig op een browser verbinden, internetwaarschuwing behouden.
Geen persistente instellingen; reset start hart, standaardhelderheid en tempo.
Software-snelheid begrenst de gewenste beeldupdates; de volledige elektrische
context duurt afhankelijk van RGB-inhoud ongeveer 83–108 ms, waardoor het
snelste tempo niet bij elk beeld gegarandeerd haalbaar is. Er worden dan
animatiestappen overgeslagen, geen pulsframes afgekapt.
