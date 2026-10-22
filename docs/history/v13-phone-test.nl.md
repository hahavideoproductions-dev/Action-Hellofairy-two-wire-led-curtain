# V13 — gecoördineerde telefoonproef

Gebruiker meldde klaar; vervolgens gevraagd tijdens de opname effecten,
helderheid en tempo te veranderen. Geen seriële opdrachten verstuurd.
HTTP-verzoeken zijn niet afzonderlijk gelogd; geen exacte koppeling tussen
een specifieke handeling en een specifieke flank mogelijk.

Bron: `hello_fairy_lab/results/20261015_232915_v13_wifi_phone_operation_261800/capture.sr`.
5,000 seconden, 12 MHz, D0/drain. Ruwe SHA256:
`60294c2d2526bd2982b7d1af39b9548e47fd42f805e82f1befe3afef02a95ca6`.

De ruwe opname bevat opnieuw één-sample-LOW-dipjes; daarmee zijn de frames
zonder filtering niet betrouwbaar te decoderen. Geen interne constante
HIGH- of LOW-intervallen van 100 µs of langer gevonden.

Alleen in de expliciet gemarkeerde diagnostische kopie zijn 429.892
begrensde één-sample-LOW-eilandjes opgevuld (83,333 ns per sample).
Daarin worden 53 volledige 400-pixelframes en 54 korte blokken van 259 pixels
herkend, zonder onverwachte bloklengtes. Alle 53 controleerbare prefixen zijn
gelijk aan de eerste 259 pixels van het bijbehorende volledige frame.
Headers en begrensde RGB-kanalen voldoen aan het V13-model.

Het gereconstrueerde timingmodel gebruikt de daadwerkelijk gedecodeerde
payload: inhoudsafhankelijke frameduren zijn dus niet als timingfout geteld.
Na relatieve klokcorrectie bedraagt de grootste flankafwijking 0,126 µs;
de twee eerdere referenties gaven maximaal 0,113 µs. Dit kleine verschil is
geen bewijs van een betekenisvolle verslechtering. Het relatieve klokverschil
blijft rond 125 ppm, vergelijkbaar met de referenties.

Conclusie: binnen dit korte venster geen aanwijzing voor verloren frames,
gemengde volledige/korte beelden of extra lange pauzes tijdens de geplande
bedieningsproef, onder de expliciete één-sample-filteraanname. Dit is geen
bewijs van een schoon analoog signaal of gegarandeerde stabiliteit onder alle
wifi-belastingen. De oorzaak en betekenis van de korte dipjes blijft onbekend.
