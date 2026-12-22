# Stand (2026-12-13)

Spielbar über zwei PCs auf Fallout 4 1.11.240 mit echten Spielständen. Die Patchnummern unten beziehen sich auf die Commit-Historie, Commits tragen dieselbe Reihenfolge.

## Funktioniert (verifiziert)
| Was | Nachweis |
|---|---|
| Build aller Fallout-Ziele (Launcher, Client, Server, Runner, Bot) | xmake releasedbg, MSVC 14.44 |
| Server startet, lauscht (Standardport 10578) | Rauchtest |
| `FalloutBot`: kopfloser Client meldet sich an | `scripts/test-server-bots.ps1`: falsches Passwort abgewiesen, 2 und 3 Bots angenommen und sehen einander |
| Echte Address-Library-IDs, gleiches Verhalten auf 1.10.163 | alle 159 Verwendungen nachgerechnet: identische Adressen |
| Adress-Portierung 1.10.163 → 1.11.240 | 138 von 139 Code-IDs (Ghidra, siehe `data/ghidra-report-1-11-240-0.md`), `ctor` im Client nachgebaut, RTTI vollständig bis auf 2 entfernte Typen und 3.233 von 3.235 RTTI-IDs; zwei unabhängige Wege stimmen in allen 82 gemeinsamen überein |
| Präzision der Portierung | Kreuzvalidierung gegen 1.11.191 (Address Library + CommonLibF4): Funktionen 0 Fehler bei Lückengröße 4 |

## Meilenstein 2026-10-30: erster Spieltest bestanden (1.10.163)
`scripts/test-ingame.ps1`: Client startet im echten Spiel mit F4SE 0.6.23, verbindet sich per Auto-Connect, der
Server legt die Objekte der Zelle an, der Bot sieht den Spieler als Mitspieler. Das Skript beendet das Spiel danach.
Offen aus diesem Lauf: leerer Spielername, Log-Meldungen `activated object has no parent` und
`Form id not found for magic add target`, Spiel mit zwei echten Clients, längere Sitzung (`-Hold`).

## Meilenstein 2026-10-30: erster Spieltest auf 1.11.240 (ein Client)
Der Client startet, kommt in Red Rocket, verbindet sich mit dem Server und sendet Quests und Actors. Das Beenden lief sauber (Log „skipping engine teardown“), ohne Absturz und ohne Dump.
Im Log gab es keine auf 1.11.240 begrenzten Fehler außer sieben Warnungen „neither a local or remote component“ (Actor noch ohne Server-ID, wenige Millisekunden später kam sie an; bewertet als Zeitfenster, nicht geprüft).

## Meilenstein 2026-10-30: zwei Clients auf 1.11.240
Zwei Instanzen auf einem PC, beide verbunden. Laut Spieltest läuft es, im Log kommen entfernte Figuren und Quest-Updates an, kein Absturz. Jede Instanz lädt mit zwei Clients rund 80 Sekunden, das Fenster wirkt in der Zeit eingefroren.
Neu im Log: `MagicService::OnNotifyAddTarget: Failed to retrieve effect by id` (2-mal), nicht untersucht. Die Testkopie enthält Creation-Club-`.esl`, die Clients melden 19 statt 8 Mods.
Nicht geprüft: Kampf, Spielstand, zwei PCs über Netzwerk, längere Sitzung.

## Stand 2026-10-30 abends: Einzel-exe und echter Spielstand
`FalloutTogetherReborn.exe` lief mit eingebautem Server und einem echten Spielstand (Stufe 57): laden, verbinden, kein Absturz. Nur ein Client, auf der Testkopie.
**Offen:** Das Spiel beendete sich um 17:04:09 laut Spieler ohne dessen Zutun, 52 s nach dem Verbinden und 6 s nach einem Standortwechsel (`HC_ChangeLocationRainingHandler`). Exit-Code 0, kein Dump, keine Trennung, kein `Exitsave`, also ein Verlassen der Hauptschleife und kein Absturz. `Game is shutting down` erscheint bei jedem Ende und belegt kein gewolltes Beenden. Seit Patch 0020 steht im Log, ob das Fenster geschlossen wurde (`Window message`, `Window close command`). Fehlt die Zeile, kam das Ende aus dem Spiel selbst.
Offene Log-Meldungen aus diesem Lauf:
- `OnEquipmentChangeEvent: failed to find server id` (rund 130-mal) und `neither a local or remote component`, gehäuft beim Zellwechsel. Solche Ausrüstungs-Events gehen verloren, bis der Actor seine Server-ID hat. Ob die Ausrüstung danach stimmt, ist ungeprüft.
- `Object not found for form id 1` (11-mal) direkt nach dem Verbinden, Ursache offen.
- `Never found requested cookie` (8-mal): Actors wurden entfernt, bevor die Antwort kam, vermutlich harmlos.

## Meilenstein 2026-10-30: zwei PCs im LAN (Build ec824cad)
Host mit eingebautem Server, Mitspieler ab 19:00:56 im Log des Hosts sichtbar (`New entity remotely managed`, Ausrüstung wird angelegt). Bis 19:03 kein Absturz. Ausgewertet ist nur das Log des Hosts, der Lauf war beim Auswerten noch aktiv.
- `Form id not found for magic add target, form id: 0` (1365-mal, davon fast alle 19:01:51–19:02:08, rund 70 pro Sekunde): lokales Event ohne Ziel, wird unter Schlüssel 0 eingereiht und überschrieben, also Log-Flut ohne Speicherwachstum. Gehört gedrosselt oder bei Ziel 0 ohne Eintrag verworfen.
- `Failed to retrieve object to activate` (2-mal, 19:01:17): Aktivierung des anderen Spielers fand ihr Objekt nicht. Sichtbare Folge ungeprüft.
- `OnNotifyAddTarget: Failed to retrieve effect by id 4B24F` (1-mal).
- `Health change event form id component not found` (16-mal), neu gegenüber dem Lauf mit einem Client.

## Stand 2026-10-30: Spielstand vom Host und eigene Figur (ungetestet im Spiel)
- **Stufe 1:** Der Starter des Hosts gibt einen Spielstand über TCP 10578 frei (`SaveShare` in `Starter.cs`), der Starter des Mitspielers legt ihn unter dem Dateinamen des Hosts mit aktueller Zeit ab und löscht ihn beim Spielende. Der erste Test mit dem Namen `FTRHost_<zeit>.fos` endete mit getrennten Spawnpunkten und zwei Klicks auf „Weiter“, vermutlich weil das Spiel das Namensschema auswertet (Client-Log fehlt, Ursache unbelegt). Geladen wird über „Weiter“ im Hauptmenü, also ohne Spieladressen. Übertragung lokal getestet (identische Datei, falsches Passwort abgelehnt, keine Reste). Nicht getestet: zwei PCs, Firewall, ob „Weiter“ wirklich diese Datei nimmt, Steam Cloud (die Datei kann während des Spiels hochgeladen werden).
- **Stufe 2 (Teil):** `TP_FIGURE_MODE=save` schreibt beim Spielen mit eigenem Spielstand alle 60 s Inventar und SPECIAL nach `figure.bin`, `apply` legt sie 10 s nach dem Verbinden in der Host-Welt an (`UpdateFigure` in `DebugService.cpp`, Patch 0021). Kompiliert, nie ausgeführt. Die Datei enthält Server-Mod-IDs und passt daher nur bei gleicher Mod-Liste. `SetActorInventory` entfernt das Inventar der Host-Kopie. Fehlt noch: Aussehen (`TESNPC`), Stufe, Perks, Quest-Gegenstände der Kopie.
- **Automatisches Laden:** `BGSSaveLoadGame::LoadGame` ist OG `0xCDE9F0`, NG `0xBEE760` (gleiche Strings). Der NG-Weg läuft über `0xBF98D0` (Manager, Name, -1, 0, 1, 0). `BFD8E0` lädt aus Manager `+0x60`/`+0x68`, wenn Flag `0x4` in `+0x40` gesetzt ist. Der Setter ist noch nicht gefunden und in 1.10.163 ist der Aufbau anders, deshalb nicht verwendet.

## Stand 2026-10-30 abends: Autostart, Aussehen, Host-Ende (Patch 0022, im Spiel ungetestet)
- LAN-Test mit Host-Spielstand: beide am selben Ort (`New entity remotely managed` 19:59:02), kein Dump.
- **Autostart:** IAT-Hook auf `GetPrivateProfileStringA` (zwei Aufrufer in 1.11.240, `0x17F0905`, `0x17F097B`) liefert für `sStartingConsoleCommand` den Befehl `LoadGame "<name>"`, wenn `TP_AUTOLOAD` gesetzt ist. `LoadGame`/`load` steht im Befehlstabellen-Eintrag bei Datei-Offset `0x2EFA1C0`. Log: `Loading save on start`. Schlägt es fehl, bleibt das Spiel im Hauptmenü. Ob der Befehl zu diesem Zeitpunkt lädt, ist offen.
- **Aussehen und Name:** `figure.bin` enthält zusätzlich `TESNPC::Serialize` (mit `MarkChanged(0x2000800)`) und den Namen. `ApplyFigure` lädt das auf die Basisform des Spielers und ruft `QueueUpdate`. Danach `Close` und erneutes Verbinden, weil das Aussehen nur mit der Spawn-Anfrage übertragen wird. Alte Figuren ohne Aussehen bleiben lesbar, müssen aber neu geschrieben werden. Risiko: `Load` ändert die Basisform des laufenden Spielers.
- **Host-Ende:** Bei Verbindungsverlust in Starter-Sitzungen (`TP_AUTOCONNECT`) zeigt der Client eine Meldung und schließt das Fenster (`UpdateHostLost`). Der Verlust wird erst nach dem Timeout der Verbindung erkannt.

## Stand 2026-10-30 abends: Figur automatisch aus dem eigenen Spielstand (Patch 0023, im Spiel ungetestet)
Mit Host-Spielstand und „Eigene Figur mitnehmen“ startet der Starter das Spiel zweimal. Erster Start: `TP_FIGURE_MODE=capture`, `TP_AUTOLOAD` auf den eigenen Spielstand, der Client verbindet sich, schreibt `figure.bin` und schließt das Fenster. `figure.bin.source` merkt sich den Spielstand, ist die Figur neuer als er, entfällt dieser Start. Zweiter Start: Host-Spielstand mit `apply`. Zwei Starts statt zweimal Laden in einem Lauf, weil das Laden zur Laufzeit nur über ungetestete Engine-Adressen ginge. Figuren-IDs übernommener Host-Spielstände stehen in `hosts.txt`, `SaveShare.Newest` überspringt sie. Bleibt der erste Start im Menü hängen, weil das automatische Laden fehlschlägt, muss der Spieler dort selbst laden.

## Stand 2026-10-30 abends: Versionsabgleich und neuer Starter (Patch 0024)
LAN-Test bestätigt: Host-Spielstand, eigene Figur und Autostart laufen laut Spieler.
- **Versionsabgleich:** `BUILD_COMMIT` ändert sich bei unseren Builds nicht. Der Starter setzt deshalb `TP_BUILD` (Build-ID des Pakets) für Client und Server, `AuthenticationRequest.Version` und die Prüfung in `GameServer` nutzen ihn. Vor dem Spielstart fragt `SaveShare.CheckHost` über TCP Build und Spielversion ab (`FTR2 HELLO`). Abweichungen und nicht erreichbarer Host brechen ab. Lokal getestet: gleich, andere Build-ID, andere Spielversion, kein Host. Die Ablehnung durch den Server und `ShowRefusal` (Klartext für Version, Mods, Passwort, voll) sind nur kompiliert.
- **Starter:** Terminal-Oberfläche (`Pip`, `PipCheck`, `PipButton`, `StatusView`) mit Schrittliste, Spinner und Balken. Der Fortschritt im Spiel kommt aus `logs\tp_client.log` (`ReadLog`). Bewusst ohne Marken und Figuren von Bethesda.

## Bug 2026-10-30: Durch die Welt gefallen beim Respawn (Patch 0027, ungetestet)
`RespawnPlayer` teleportierte in die Zellenmitte per `GetCOCPlacementInfo`, ein Rest aus Skyrim. Jetzt steht der Spieler am Ort des Sturzes auf. Ganz ohne `MoveTo` blieb er schräg stehen und konnte nicht springen, weil Animationsgraph und Character Controller erst durch den Umzug zurückgesetzt werden. Deshalb `MoveTo` auf die eigene Position, 16 Einheiten höher (Patch 0028, Animation bestätigt). Danach fehlten noch Springen sowie AP- und Munitionsanzeige, weil nur das Bit des Lebenszustands gelöscht wurde. Patch 0029 rief dafür `Actor::Resurrect` (vtable-Slot 0xCC, zwei `bool`-Parameter, die Deklaration hatte nur einen), das ersetzt aber beim Spieler `currentProcess` und machte Waffe und Schießen kaputt. Richtig ist `PlayerCharacter::SetLifeState(0)` (Slot 0x105, OG `0xE9C0C0`, NG `0xD57980`, Patch 0030, im LAN-Test mit Build `6e3f0df8-7C197844` laut Nutzer bestätigt). Die 10 Sekunden Unverwundbarkeit aus `RunPostDeathUpdates` bleiben.

## Bug 2026-10-30: Client stirbt und landet im Hauptmenü (Patch 0025 Wächter, Patch 0026 Ursache)
Spieltest mit Patch 0026 bestanden: zweimal `Player is down`, Respawn laut Nutzer in Ordnung.
**Ursache (Patch 0026, Spieltest steht aus):** Das Spiel berechnet Bit 18 von `Actor+0x43C` neu (OG `0xD71E60`, ID 1085880, NG `0xC5B2B0`). Vorrang hat ein an der Referenz gespeicherter Wert (`ExtraData`, Abruf `0x292940`), dann das Flag der Basisform (`+0x70`, Bit 1), dann Aliase (Extra `0x88`). Echte Spielstände tragen nach dem Prolog vermutlich „nicht essential“, das schlägt unser Flag. Frische Testcharaktere haben den Wert nicht, deshalb lief der Respawn dort. `HookUpdateEssential` setzt das Bit nach der Berechnung neu, solange `g_keepPlayerEssential` gilt. Dass der Spieler den Wert wirklich trägt, ist aus dem Code abgeleitet, nicht im Speicher gemessen. Die erste Prüfung von Patch 0025 fragte zusätzlich die Basisform ab und meldete deshalb dauerhaft „Respawn mode was lost“, das `essential: true` im Log war wertlos, weil es nach dem Setzen gelesen wurde.

Client-Log des LAN-Tests: Figur eingesetzt und neu verbunden, dann Neuladen um 20:34:26 ohne Trennung und ohne Respawn-Eintrag. Die Figur starb also vermutlich regulär, statt über `RunRespawnUpdates` auszubluten. Der Schutz (`SetPlayerRespawnMode`) wird nur mit den Servereinstellungen beim Verbinden gesetzt, Neuladen und `TESNPC::Load` können ihn zurücksetzen. `RunRespawnUpdates` prüft ihn jetzt jede Sekunde und setzt ihn neu. Logzeilen: `Respawn mode was lost`, `Player is down`, `Player died outside of the respawn system`. Warum das Spiel ins Hauptmenü statt zum letzten Spielstand ging, ist offen.

## Stand 2026-10-30 nachts: Bereinigung (Build `cd748d95-2DAD111D` läuft laut Nutzer)
Entfernt: Skyrim-Ziele und Skyrim-Client, `Code/skyrim_ui`, `Code/one_ui`, `Code/admin`, semantic-release, Docker, Upstream-Issue-Vorlagen und die Sentry-Upload-Aufgabe. Die Mauszeiger liegen jetzt in `Code/client/assets`.
Offen: `#if TP_SKYRIM` in rund 50 Dateien, Discord-Anbindung mit der Anwendungs-ID von Upstream, Konventionen und Namen im Code wie `TP_`, `Tilted`.

## Stand 2026-10-31: Steam-Netz getestet (`Tools/steamtest`)
Zwei PCs verbanden sich unter App-ID 377160 über `P2P SDR`, Relay `fra`. Aufbau rund 2 s, Median 30 bis 33 ms, solange beide liefen kein Paketverlust. Das waren 2 Pakete pro Sekunde, kein Spielverkehr. Direkte Verbindungen (ICE) sind aus, weil `steamwebrtc64.dll` im Test abstürzte. Offen: ob Valve diese Nutzung erlaubt.

Der Tunnel im Starter (`package/Tunnel.cs`) ist enthalten. Getestet über eine künstliche Leitung mit 30 ms und 3 % Verlust: Bots mit echtem Server, zwei Spieler, harter Abbruch mit sofortigem Neustart, falsches Passwort, Versionsabgleich, 20 MB Spielstand. Laut Nutzer lief die Verbindung danach auch über das echte Steam-Netz zwischen zwei PCs in einer Spielsitzung.

## Stand 2026-10-31: Bau-Sync Stufe 1
Bauen, Verschieben und Verschrotten laufen über `WorkshopService` und die Nachrichten `RequestWorkshopChange`/`NotifyWorkshopChange`. Änderungen warten beim Empfänger, bis die Werkbank geladen ist. Vom Nutzer auf zwei PCs bestätigt. Logzeilen: `Workshop event` beim Bauenden, `Workshop sync: placed` beim Empfänger.

## Stand 2026-10-31: Bau-Sync Stufe 2 (Empfängerseite im Spiel getestet)
Der Server merkt sich pro Objekt den letzten Stand und schickt ihn jedem Beitretenden mit `Replay`. Der Speicher lebt nur im Arbeitsspeicher und endet mit dem Server, Bauten überdauern über den Spielstand des Hosts. Beim Nachholen sucht der Client erst ein gleiches Objekt an aktueller und ursprünglicher Stelle (`FindClosestReferenceOfType`), damit nichts doppelt entsteht, wenn der Spielstand es schon enthält oder ein Client neu verbindet. Logzeile dafür: `Workshop sync: ... is already here as ...`. `scripts/test-server-bots.ps1` prüft Weiterleitung und Zusammenfassung.

`scripts/test-workshop-ingame.ps1` startet die Testkopie in Red Rocket und lässt einen Bot echte Bauteile schicken, mit `-Late` tritt der Spieler erst danach bei. Beide Läufe bestanden am 2026-10-31. Das Client-Log einer Sitzung auf zwei PCs bestätigt Nachholen, Live-Verschieben und das Erkennen beim Neuverbinden. Nicht geprüft: das Wiedererkennen von Bauten im Spielstand des Hosts mit zwei echten Spielern.

## Stand 2026-10-31: Bau-Sync Stufe 3, Kabel und Strom
Stromkabel werden übertragen und beim Empfänger gebaut, auch für Nachzügler. Erkannt werden sie über `QueueRebuildBendableSpline`, entfernt über `DisconnectSpline`. Vor dem Löschen einer Kopie werden ihre Kabel getrennt. `scripts/test-workshop-ingame.ps1` und `-Late` bestehen auf 1.11.240, das Kabel entsteht ohne Absturz.

Der Empfänger trägt das Kabel außerdem wie das Spiel ins Stromnetz der Werkbank ein und legt fehlende Stromdaten selbst an, siehe [FINDINGS.md](FINDINGS.md), Abschnitt 23. Im Test melden Generator und Mast `powered true`. Abbau von Kabel und Mast läuft durch.

Nicht geprüft: das Erkennen beim Bauenden mit echtem Spieler, Kabel in einer Siedlung aus einem echten Spielstand, ob sichtbare Verbraucher wie Lampen angehen. Nicht enthalten: Schalter auf gebauten Objekten, Siedler-Aufgaben. Geschütze sind Actors und werden nicht als Bauteil übertragen.

## Stand 2026-11-09: Bau-Sync Stufe 4, Schalter (unfertig, Commit „WIP: workshop sync changes …“)
Vor einer Windows-Neuinstallation gesichert. Seit 2026-12-04 gebaut und im Bot-Test grün, im Spiel ungetestet; der Fehler mit `m_remoteActivations` ist behoben (siehe unten).
- **Schalter:** `WorkshopChange::kActivated` überträgt das Betätigen gebauter Objekte (`WorkshopService::OnActivate`). Weitergeleitet werden nur Objekte, die geteilt sind (`m_localToKey`, `m_sharedObjects`). `m_remoteActivations` verhindert, dass eine fremde Betätigung zurückgeschickt wird. Der Server speichert `kActivated` nicht, weil Nachzügler mit einem Ereignis nichts anfangen können.
- **Kabel:** `WireEvent` trägt die Werkbank (`WorkshopId`). Kabel kommen jetzt auch über `QueueWorkshopEvent` an. `kBendableSplineFormType` ist von dezimal `35` auf `0x35` geändert.
- **ObjectService:** Zur Laufzeit gebaute Objekte (`IsTemporary`) laufen nicht mehr über die normale Aktivierung, sondern nur noch über den WorkshopService.
- **Diagnose:** Nach jedem Bauen schreibt `Animation.cpp` 60 s lang die Aktionen des Spielers ins Log („Player action …“), um zu finden, was die anderen nach dem Bauen verpassen.
- **Test:** Der Bot baut mit `TP_WORKSHOP_SELFTEST` zusätzlich einen Schalter (`0x14583D`) und betätigt ihn. `scripts/test-workshop-ingame.ps1` erwartet 5 Bauteile (4 mit `-Late`) und prüft `Workshop event wire:` und `Workshop sync: activated`.

## Stand 2026-12-04: Upstream-Übernahmen, Besitzwechsel, adaptive Wiedergabe (Build `d7c21df7`, im Spiel ungetestet)
Seit 2026-12-04 in `dev`, seit 2026-12-19 auch in `main` (v0.3.0). Alle Ziele gebaut, `TPTests` grün, Bot-Test bestanden.
- **Weibliche Figuren:** wurden bei den anderen männlich angezeigt (`MarkChanged(0x3000800)`).
- **Stabilität:** Animationsgraph-Manager ohne Speicherlecks (RAII), Indizes von Animationsvariablen aus dem Netz geprüft, Absturz beim Erzeugen eines noch ladenden Actors behoben, StringCache prüft Updates.
- **Besitz von NPCs:** Der Server vergibt Besitz mit Versionsnummer (`OwnershipEpoch`) statt optimistisch im Client. Veraltete Zustände alter Besitzer werden verworfen, keine doppelten Besitzer mehr nach dem Entfernen eines Actors.
- **Bewegung fremder Figuren:** adaptive Wiedergabe (`PlaybackClock`) statt fester 300 ms Verzögerung, Animationen werden zwischengespeichert und nachgespielt (weniger rutschende NPCs). Senden ohne Nagle über `patches/TiltedConnect-nonagle.patch`.
- **Bau-Sync, Schalter:** Einträge in `m_remoteActivations` laufen nach 1 s ab. Vorher konnte ein liegengebliebener Eintrag die nächste eigene Betätigung desselben Objekts verschlucken, weil `Activate()` den Hook umgeht.
- **Server:** `--generate-config` erzeugt `STServer.ini`; getrennte Client-Logs bei mehreren Instanzen.
- Im Spiel zu prüfen: weibliche Figur, Werkstatt und Schalter, NPC-Besitzwechsel, Ausrüstung, Animationen, Ruckeln fremder Figuren, lange Sitzung.

## Stand 2026-12-22: Fünfte Durchsicht, Spiel-Hooks und Start (im Spiel ungetestet)
Gelesen: `Code/client/Games` (Figuren, Inventar, Animation, Speichern, Menüs, Skripte), `Systems`, `ModCompat`, Start, Absturzbehandlung und Renderer, im Server die Anbindungen für World, ESLoader, GLM und die Dienste.
- **Inventar:** Ob ein Gegenstand angelegt ist, wurde falsch gelesen: Jedes Merkmal des Stapels zählte (z. B. „temporär“), dazu zwei undefinierte Bytes. Mitspieler konnten dadurch Gegenstände anlegen, die nur im Inventar lagen. Jetzt zählen nur die drei Slot-Bits (Aufbau nach CommonLibF4). Das Inventar wird unter der Lesesperre des Spiels gelesen.
- **Absturzbehandlung:** Vor einem neuen Absturzabbild wurden alle Dateien im Programmordner gelöscht, deren Pfad „crash“ enthielt, auch fremde. Hieß der Ordner selbst so, betraf das alle Dateien darin. Jetzt nur noch `crash_UTC_*.dmp`. Ein Fehlschlag beim Anlegen wird erkannt, Pfade mit Sonderzeichen gehen.
- **Abstürze:** Ich-Animationen fehlen oder sind kleiner als erwartet, Aktion ohne Figur, Schloss ohne Daten, Bewegen ohne Zielzelle (Ladebildschirm), Objekt ohne Grundform, Effekt ohne Ziel, Untertitel ohne Text.
- **Sprachausgabe:** Der Hook gab `bool` statt `float` zurück. Beim Hinzufügen von Gegenständen fehlte der Engine ein Parameter (Grund).
- **Verhaltens-Mods:** Signaturen mit mehr als zwei Variablen wurden falsch zerlegt und nie erkannt.
- **Server-Skripte:** `glm.dot` und `glm.normalize` gingen nur mit `vec4`, `glm.inverse` und `glm.transpose` gar nicht.
- **Offen:** Die Themen-ID eines Untertitels wird nie mitgesendet, das Spiel bekommt beim Mitspieler nur den Text. Ob das stört, zeigt erst ein Spieltest.
- Gebaut, `TPTests` und Bot-Test grün, die GLM-Funktionen liefen in einem Lua-Testskript auf einem echten Server. Client-Teile brauchen einen Spieltest.

## Stand 2026-12-22: Vierte Durchsicht, Figuren, Magie und Server-Skripte (im Spiel ungetestet)
Gelesen: im Client `CharacterService`, `MagicService`, Oberfläche, Eingabe und Discord, im Server `ScriptService` mit den Anbindungen für Spieler, Server und Komponenten. Nicht gelesen: die Anbindungen für World, ESLoader und GLM.
- **Client, Fraktionen:** Änderungen kamen nur bei Figuren an, die der Client selbst angemeldet hatte. Bei vom Server erzeugten Figuren, also auch bei Mitspielern, wurden sie verworfen. Für noch ladende Figuren werden sie jetzt vorgemerkt.
- **Client, nach der Trennung:** Animationen eigener Figuren sammelten sich ohne Verbindung unbegrenzt im Speicher. Reste gelöschter Mitspieler und wartende Magie-Effekte werden jetzt auch entfernt.
- **Client, Abstürze:** Figur ohne Zelle, KI-Paket für eine nicht geladene Figur, falsche NPC-Vorlage, Ort ohne Namen oder mit sehr langem Namen (Discord-Status), ein Zeichen zu viel beim Einlesen von Tastatureingaben.
- **Server, Skripte:** `Kick` aus einem Ereignis löschte den Spieler, während der Server noch mit ihm arbeitete. Er wird jetzt beim nächsten Durchlauf entfernt. `addEventHandler` innerhalb eines Ereignisses konnte abstürzen. Ein verschachteltes Ereignis hob ein `cancelEvent` auf.
- **Server, Skripte:** `SetTime` geht auch ohne Zeitfaktor. Lange Chatnachrichten aus Skripten können den Server nicht mehr abstürzen lassen.
- Gebaut, `TPTests` und Bot-Test grün. Die Skript-Wege liefen mit einem Lua-Testskript auf einem echten Server (Kick beim Beitritt, neue Handler im Ereignis, `SetTime`, 60000 Zeichen Chat), außer dem verschachtelten `cancelEvent`. Client-Teile brauchen einen Spieltest.

## Stand 2026-12-22: Dritte Durchsicht, Server und Client-Dienste (im Spiel ungetestet)
Gelesen: `GameServer.cpp`, die Dienste des Servers außer `ScriptService` sowie im Client Inventar, Objekte, Quests, Spieler, Verbindung, Zellen, Kampf, Wetter, Gruppe, Kalender und Karte. Nicht gelesen: `CharacterService` und `MagicService` im Client, Oberfläche, Eingabe, Discord.
- **Server, Trennung vor dem Laden:** Hatte ein Spieler noch keine Figur, entfernte der Server das Objekt mit der Nummer 0, meist die Figur des ersten Spielers.
- **Server, Treffer:** Schaden wurde unter Wert 24 (in Fallout 4 Ausdauer) statt 27 (Gesundheit) verbucht, mit falschem Vorzeichen. Betroffen war, wer eine Figur später geladen bekam.
- **Server, Abstürze:** zweite Anmeldung über dieselbe Verbindung, Chat vor dem Laden der Figur, sehr lange Chatnachrichten, Ablehnung durch ein Skript. Verweise auf getrennte Spieler (Einladungen, abgelehnte Besitzer) werden entfernt.
- **Server, Rechte:** `SetTime` prüft den Absender statt der mitgeschickten Spieler-ID. Ein Gruppenleiter kann nur noch die eigene Gruppe verwalten. Einladungen laufen jetzt wirklich ab.
- **Server, Uhrzeit:** `SetTime` rechnete Minuten falsch um, 59 Minuten ergaben die nächste Stunde.
- **Client, Container und Türen:** Zuordnungen zum Server überlebten die Trennung und das Verlassen einer Zelle. Auf einem neu gestarteten Server konnte dadurch der falsche Behälter geändert werden.
- **Client, Uhr:** Nach dem Wechsel auf einen neu gestarteten Server stand die Spielzeit still, bis dessen Laufzeit die des alten erreicht hatte.
- **Client, Abstürze:** nicht mehr geladene Figuren beim Waffenstatus und bei Schüssen, fehlende Zelle, Ausrüsten von etwas, das kein Gegenstand ist.
- **Client, Sonstiges:** Reste entfernter Figuren werden beim Trennen gelöscht. Der eigene Schwierigkeitsgrad geht nicht mehr verloren, wenn der Server seine Einstellungen ändert.
- Gebaut, `TPTests` und Bot-Test grün. Die einzelnen Fehlerfälle haben keinen eigenen Test.

## Stand 2026-12-22: Zweite Durchsicht (im Spiel ungetestet)
Geprüft: die durch die letzten Fixes erst aktiven Wege, der ganze `WorkshopService`, `package/Starter.cs` und `package/Tunnel.cs`. Die Durchsicht vom 2026-12-19 hatte den Bau-Sync nur zur Hälfte gelesen.
- **Höchstwerte (betrifft v0.3.0 und v0.3.1):** `ForceActorValue(PERMANENT)` rechnete gegen den aktuellen Wert, eine verletzte Figur bekam ihren Schaden als zusätzlichen Höchstwert. Aktiv erst, seit Höchstwerte überhaupt gesendet werden. Jetzt zählt der dauerhafte Wert, der aktuelle bleibt stehen.
- **Aktuelle Werte:** `SetActorValue` setzt in der Engine den Grundwert. Vorhandene Modifikatoren (auch Schaden) zählten dadurch doppelt, jetzt werden sie herausgerechnet. Unbekannte Wert-IDs aus dem Netz werden verworfen.
- **Bau-Sync:** Die Gegenseite wiederholt eine Betätigung mit der eigenen Figur. Stühle, Behälter und Terminals hätten sie hingesetzt oder ein Menü geöffnet, deshalb gehen nur noch Activator und Türen über das Netz. Entfernte Objekte verschwinden auch aus `m_sharedObjects` und `m_wires`, offline verlegte Kabel werden nicht mehr nachträglich gesendet.
- **Fraktionen:** Eine nicht geladene Figur bricht die Verarbeitung der übrigen nicht mehr ab. Leere Einträge werden beim Auslesen übersprungen.
- **Starter:** Passwörter mit `"` oder `\` am Ende zerlegten die Befehlszeile des Servers. Eine gesperrte Zwischenablage meldet keinen Fehler mehr. Der Spielstand-Empfang bricht ab, wenn mehr kommt als angekündigt.
- **Steam-Tunnel:** Die Ausgabe wird weiter geleert, sonst konnte der Tunnel bei vollem Puffer stehen bleiben. Eine schon getrennte Verbindung beendet nicht mehr den ganzen Tunnel.
- Gebaut, `TPTests` und Bot-Test grün. Client-Teile und Tunnel brauchen einen Spieltest.

## Stand 2026-12-19: Server-Meldungen beim Start behoben
- **`mi_free: pointer does not point to a valid heap space`** bei jedem Start: Runner-exe und `FTServer.dll` haben je eine eigene mimalloc-Instanz. `World::World` hängte den Admin-Sink an die Sink-Liste des Loggers aus der exe; beim Vergrößern gab die DLL den Speicher der exe frei. Gefunden mit einem vorübergehenden `mi_register_error`-Handler samt Stacktrace. Jetzt baut die DLL einen eigenen Standard-Logger aus denselben Sinks plus Admin-Sink. Meldungen der Runner-exe selbst erreichen den Admin-Sink nicht mehr. stderr bleibt leer, auch beim harten Beenden.
- **`Sentry init failed`:** Ohne DSN startet das Crashpad-Backend gar nicht, es wurde also nichts aufgezeichnet. Sentry läuft jetzt nur, wenn `SENTRY_DSN` gesetzt ist. Der Client schreibt seine Dumps weiter selbst (`client/CrashHandler.cpp`).
- Der Serverlisten-Ping existiert nicht mehr, der Eintrag unter „Bekannte Probleme“ war veraltet. `data/open-1-11-240-0.csv` enthält nur noch die wirklich offene ID.
- Bot-Test und `TPTests` grün.

## Stand 2026-12-19: Fremde Figuren ohne lokale Bewegung (nur Next-Gen, ungetestet)
- Nach upstream dev-ft 0a5e80bf: `Actor::UpdateMovementPrimary` wird für fremde Figuren übersprungen, sie folgen nur noch den Positionen des Besitzers. Der Schrittwert des Bewegungs-Controllers bleibt dabei gültig, damit `ForcePosition` den Controller weiter mitsetzen kann.
- Neu: `Havok/hkStepInfo.h`, `Havok/bhkCharacterController.h/.cpp` (`stepInfo` bei 0x150, laut CommonLibF4 und Upstream), `AIProcess::GetCharController`.
- **Nur Next-Gen:** Synthetische IDs `0xF0000013` GetCharController (NG 2232351, RVA `0xD347C0`), `0xF0000014` UpdateMovementPrimary (NG 2229759, RVA `0xC66910`), `0xF0000015` bhkWorld::fStepTimeS (NG 2704758, RVA `0x3D87E8C`). Auf Old-Gen bleibt alles wie bisher. Nächste freie ID: `0xF0000016`.
- Client baut, `TPTests` grün. Im Spiel nicht getestet. Die Testkopie `E:\ftr\Fallout4-B` braucht vor dem Spieltest neue Offsets (`scripts/make-testcopy-ng.ps1`).

## Stand 2026-12-19: Durchsicht dev gegen main
- Alle Code-Änderungen von `dev` gegenüber `main` durchgesehen; von Upstream übernommene Teile über den Vergleich mit `upstream/dev`.
- Drei alte Fehler aus der Upstream-Basis behoben (dort schon korrigiert): Fraktionsänderungen wurden vom Server nur für unveränderte Figuren verschickt (umgedrehte Bedingung, Upstream #794); geänderte Höchstwerte von Actor Values gingen als normale Werte raus (Upstream #734); der Replay-Cache der Animationen wird beim Respawn geleert.
- `scripts/test-server-bots.ps1` wartet auf „started on port“ statt fest 3 Sekunden; bei langsamem Serverstart schlug der Test sonst grundlos fehl.
- Ohne Befund: Besitzvergabe, adaptive Wiedergabe, Bau-Sync, VATS, Papyrus-Namen, Server-Einstellungsdatei, String-Cache.

## Stand 2026-12-19: F4SE-Loader, Server-Drops repariert (im Spiel ungetestet)
- F4SE wird jetzt vor dem Spielstart geladen (in `RunTiltedInit` nach den Hooks) statt erst in `BeginMain`, damit F4SE und seine Plugins wie mit `f4se_loader` starten. Die Kern-DLL wird gezielt nach Laufzeitversion gesucht (`f4se_1_10_163.dll`, `f4se_1_11_240.dll`), Abhängigkeiten neben den Plugins in `Data\F4SE\Plugins` werden gefunden (nach `dev-ft` 67fc5a36).
- Mindestversion und Prüfung des F4SE-Kerns (`F4SECore_Version`) gelten **nur auf Next-Gen** (ab 0.7.9). Für Old-Gen (0.6.23) konnten die Werte nicht geprüft werden, weil keine Testkopie mit F4SE vorlag; dort wird nur geprüft, wenn der Kern die Version exportiert.
- Server: neue Einstellung `ModPolicy:bAllowF4SE` (Standard an, `bAllowSKSE` muss ebenfalls an sein); Ablehnungen und `ShowMOPOStats` nennen F4SE. Die Ablehnungsmeldung listete MO2 bisher immer mit auf, das ist behoben. Kein Protokollwechsel.
- **Fehler aus Inventar-Schritt 3 behoben:** Der Server definiert `TP_FALLOUT`, nicht `TP_FALLOUT4`. Die Drop-Verwaltung des Servers (Merken, Senden beim Zellwechsel, Erster gewinnt, `bEnableItemDrops` standardmäßig an) war deshalb gar nicht übersetzt. Sie ist jetzt aktiv.
- Nicht übernommen: die Windows-DLL-Testfälle (`Code/tests/windows`) aus 67fc5a36.
- Im Spiel zu prüfen, auf Old-Gen und Next-Gen: Lädt F4SE, und zeigt sein Log die Plugins?

## Stand 2026-12-13: Durchsicht der ungetesteten Ports
- Zwei Fehler behoben: Beim Entfernen von Gegenständen über das Netz (`AddOrRemoveItem`) bekam die Engine eine negative Anzahl und entfernte nichts; das betraf fremde Inventar-Änderungen und das Zurückgeben bei abgelehntem Aufheben (wie in `dev-ft` behoben). Und beim Platzieren fremder Drops war `NEW_REFR_DATA::refrToPlace` nicht gesetzt, was die Engine abstürzen lassen konnte.
- Offen für den Spieltest: Ob Fallout das Blickziel in First Person, Menüs und auf Möbeln einfriert wie Skyrim (dort behebt 711ca1b8 das über die Kamera).

## Stand 2026-12-13: Fallout-Namen für Schwierigkeitsstufen
- `Gameplay:uDifficulty` und `SetDifficulty` beschreiben die Stufen mit Fallout-Namen (0 Sehr leicht bis 5 Überleben) statt Skyrim-Namen (aus `dev-ft` 782be6da). Der Rest des Commits passt nicht zu unserem Stand: Die Discord-ID für Fallout war schon da, Mod-Listen-Prüfung, Mod-Seiten-Dialog und Serverliste gibt es bei uns nicht.

## Stand 2026-12-13: Blickrichtung (im Spiel ungetestet)
- Der Kopf fremder Spieler folgt dorthin, wo ihr Spieler hinschaut. `Movement` trägt dazu `HasLookAt` und `LookOffset` (Abstand vom Spieler zum Blickziel). Für fremde Spieler ist die lokale Kopfsteuerung (`Actor::ProcessTracking`) aus; das Ziel setzt `AIProcess::SetLookAt` (nach `dev-ft` d0c21cb8, 711ca1b8 und dem Fallout-Teil von c99b3483).
- **Protokoll geändert.** Protokolltests (mit Blickziel) und Bot-Rauchtest bestanden.
- **Nur Next-Gen:** Beide Funktionen haben nur NG-IDs (2231871, 2230488), synthetisch `0xF0000011`/`0xF0000012` (RVA `0xD020F0`, `0xCAFE10`). Das Layout `MiddleProcess::lookAtLocation` (0x408) und `lookAt` (0x4AA) stammt aus CommonLibF4 und wird nur auf Next-Gen gelesen.
- Nicht übernommen aus c99b3483: Regeneration (bräuchte den Umbau auf einen `ModActorValue`-Hook) und Erkennung (schon über `RunDetection`). Der Skyrim-Kamerafix aus 711ca1b8 hat für Fallout kein Gegenstück in dev-ft.
- Im Spiel zu prüfen: Kopfdrehung in Third Person, nach Wechsel in First Person, in Menüs und auf Möbeln.

## Stand 2026-12-13: Konsolenbefehle sperren (im Spiel ungetestet)
- Neue Server-Einstellung `Gameplay:bAllowConsoleCommands` (Standard an) und Server-Befehl `ToggleConsoleCommands`. Ist sie aus, lehnt der Client getippte Konsolenbefehle ab und schreibt einen Hinweis in die Konsole; `tfc`, `tm`, `coc` bleiben erlaubt, Befehle aus Code laufen weiter (nach `dev-ft` 0698f159, 8b93da1b).
- `ServerSettings` hat ein Feld mehr. **Protokoll geändert.** Protokolltests und Bot-Rauchtest bestanden.
- Die Sperre wirkt **nur auf Next-Gen**: `Console::Call`, `ConsoleLog::PrintLine` und das ConsoleLog-Singleton haben keine geprüfte Old-Gen-Zuordnung und laufen über die synthetischen IDs `0xF000000E` bis `0xF0000010` (RVA `0x1036170`, `0x103C0C0`, `0x30F83B8`).
- Im Spiel zu prüfen: Befehl bei aus/an, `tfc` und `coc` bei aus, Umschalten zur Laufzeit.

## Stand 2026-12-13: fallengelassene Gegenstände, Inventar-Schritt 3 (im Spiel ungetestet)
- Was ein Spieler fallen lässt, liegt jetzt bei allen an derselben Stelle. Jeder Drop bekommt eine ID (`DropId` mit der Server-ID des Droppers); wer ihn aufhebt, meldet das, und die anderen löschen ihre Kopie. Der Server merkt sich bis zu 512 Drops und schickt sie Spielern, die die Zelle betreten. Heben zwei gleichzeitig auf, gilt der Erste, der Zweite gibt den Gegenstand zurück. Nach einem Server-Neustart werden Aufhebungen unbekannter Drops angenommen (nach `dev-ft` 4e1b723b, e68be612, 6189fc2a).
- Neue Nachrichten `RequestDroppedItemPickup`, `NotifyDroppedItemPickup`, `NotifyDroppedItem`; `RequestInventoryChanges` hat `DropId` und `DropPosition`. **Protokoll geändert.** `Gameplay:bEnableItemDrops` ist für Fallout 4 jetzt standardmäßig an. Protokolltests und Bot-Rauchtest bestanden.
- Fremde Drops werden über unsere vorhandene Funktion zum Platzieren (500304, Old-Gen-ID) angelegt und nicht gespeichert. Die Stückzahl setzt `ExtraDataList::SetCount`, das nur eine NG-ID hat (2190125, RVA `0x27B530`, synthetisch `0xF000000D`). Weil das Senden von Drops am NG-only-Hook `RemoveItem` hängt, gibt es die ganze Funktion **nur auf Next-Gen**.
- Nicht übernommen: Auto-Reconnect des Dev-Autoconnect aus 6189fc2a.
- Im Spiel zu prüfen: Fallenlassen und Aufheben mit zwei Spielern, gleichzeitiges Aufheben, Zelle später betreten, Stapel (Kronkorken, Munition), Server-Neustart.

## Stand 2026-12-13: Waffen- und Rüstungsmods, Inventar-Schritt 2 (im Spiel ungetestet)
- Angebaute Mods (OMODs) werden mitgeschickt: beim Ausrüsten (`RequestEquipmentChanges`/`NotifyEquipmentChanges`) und in jedem Inventar-Eintrag (`Inventory::Entry::Mods`). Der Empfänger baut dieselben Mods an, bevor er ausrüstet, und beim Anlegen eines Gegenstands (nach `dev-ft` b50da583).
- **Protokoll geändert:** Client und Server müssen aus demselben Stand gebaut sein. Protokolltests und Bot-Rauchtest bestanden.
- Mods lesen geht auf beiden Versionen, das Layout (`BGSObjectInstanceExtra::values` bei 0x18, `BSTDataBuffer` mit Block-Tabelle hinter den Daten, Extra-Typ 0x35) ist aus CommonLibF4. Anbauen nutzt die Papyrus-Hilfsfunktion von `AttachModToInventoryItem`, die nur eine NG-ID hat (2254249, RVA `0x1180DE0`, synthetisch `0xF000000C`), also **nur auf Next-Gen**. Wie Papyrus baut sie nur an einzelne Gegenstände an.
- Im Spiel zu prüfen: modifizierte Waffe und Rüstung ziehen und anlegen, Inventar fremder Spieler nach dem Beitreten.

## Stand 2026-12-13: Inventar-Änderungen senden, Schritt 1 (im Spiel ungetestet)
- Bisher kam nur die Empfangsseite an. Jetzt melden Hooks, wenn eine Figur Gegenstände bekommt, abgibt, fallen lässt oder aufhebt, und wenn der Spieler per Konsole, Skript, Belohnung oder Herstellen etwas bekommt (nach `dev-ft` 06da006e, f36289ae, 365c369c). Wem die Figur gehört, löst der `InventoryService` im Hauptthread auf; Plündern oder Taschendiebstahl bei einer fremden Figur geht an deren Besitzer (`IsPlayerTransfer`).
- `RemoveItem` begrenzt die Anzahl auf den Bestand, weil die Engine INT_MAX für „alle“ übergibt. Aufheben nicht temporärer Objekte wird nur dem Server gemeldet, die Objekte selbst verschwinden bei den anderen über die Aktivierungs-Sync.
- **Nur auf Next-Gen** (1.11.240): `Actor::AddObjectToContainer`, `Actor::RemoveItem`, `Actor::PickUpObject`, `PlayerCharacter::PickUpObject` haben keine 1.10.163-ID (NG-IDs 2229960, 2230239, 2229956, 2233019; synthetisch `0xF0000008`–`0xF000000B`). Der Spieler-Fall nutzt den vorhandenen Hook `AddInventoryItem` (78185) und geht auch auf 1.10.163.
- Im Spiel zu prüfen: Handel, Plündern, Taschendiebstahl, Aufheben, `player.additem`, Begleiter-Tausch, Fallenlassen.

## Stand 2026-12-13: gezogene Waffen fremder Spieler (im Spiel ungetestet)
- Fremde Spieler halten ihre gezogene Waffe jetzt sichtbar in der Hand, und nach dem Wegstecken verschwindet sie wieder (nach `dev-ft` 407c7424). Die Engine blendet die Waffe nur ein oder aus, solange die Figur noch mitten im Ziehen ist; Remote-Figuren bekommen den Zustand vom Besitzer und sind meist schon weiter.
- **Nur auf Next-Gen** (1.11.240): Die Handler für Ziehen und Wegstecken haben keine 1.10.163-ID (NG-IDs 2229545/2229546, RVA `0xC56B50`/`0xC56D60`, synthetisch `0xF0000006`/`0xF0000007`). `AIProcess::SetWeaponBonesCulled` hat die echte ID 397172 (1.10.163 `0xE7A7D0`, 1.11.240 `0xD3D0B0`, aus CommonLibF4).
- Die Zeilennummern in `data/ids-1.10.163.csv` sind wieder aktuell.
- Im Spiel zu prüfen: Waffe ziehen und wegstecken mit zwei Spielern.

## Stand 2026-12-13: Sperre der Extra-Daten über die Engine (im Spiel ungetestet)
- `ExtraDataList` sperrte die `BSReadWriteLock` der Engine mit eigenem Spin-Lock-Code. Spiel-Leser kamen trotzdem hinein, ihre Freigabe konnte verloren gehen, und der nächste Schreibzugriff der Engine hing dann für immer (Spiel friert ein). Jetzt wird über die Engine-Funktionen gesperrt (nach `dev-ft` 25a0049a, dort nur für Skyrim behoben).
- Neue IDs: 1573164 `LockForRead` (1.10.163 `0x1B10930`, 1.11.240 `0x1659400`) und 336186 `LockForWrite` (`0x1B109B0`, `0x1659480`), aus CommonLibF4 und der All-in-one-Address-Library. Die Freigaben sind wie in CommonLibF4 nachgebaut.
- Im Spiel zu prüfen: lange Sitzung ohne Einfrieren, Fraktionen, Werkstatt.

## Stand 2026-12-13: Detect Life und Systemquests aus Upstream `dev-ft` (im Spiel ungetestet)
- **Detect Life:** Nur der Zaubernde sieht die markierten Ziele. Der Effekt wird nicht mehr synchronisiert, und die Kopie eines fremden Zaubernden wirkt nicht mehr lokal (nach `dev-ft` 5e7dbce8). `EffectSetting::eArchetype` liegt bei uns und upstream bei 0xD0.
- **Systemquests pro Spieler:** Erfolge, Tutorials, Survival-Bedürfnisse, Perk-Manager und Begleiter-Zuneigung werden nicht mehr synchronisiert (Liste aus `dev-ft` 8647091c).
- Schon vorhanden: Aktivierungen temporärer Objekte werden nicht weitergeleitet (`IsTemporary()` in `ObjectService::OnActivate`).
- Nicht übernommen: „fehlgeschlagener Quest-Start beendet die Quest für alle“ (`dev-ft` d713b85c). Unser `TESQuestStartStopEvent` kennt nur die Form-ID; die Felder `started`/`failed` wären ein ungeprüftes Engine-Layout.
- Remote-Figuren (`dev-ft` d71b5248, e31859ee): Bewegen/Drehen durch die Engine und neu gewürfelte Beute waren bei uns schon gesperrt (dieselben Adressen). Neu und **nur auf Next-Gen** (1.11.240): Mitspieler fliehen nicht (`Actor::IsFleeing`, RVA `0xC823E0`), und die Engine antwortet nicht im Dialog für fremde Spieler (`AIProcess::ProcessResponse`, RVA `0xD18A40`). Beide Adressen stammen aus der All-in-one-Address-Library (NG-IDs 2230011, 2232103); eine 1.10.163-ID gibt es nicht, deshalb die synthetischen IDs `0xF0000004`/`0xF0000005`. Auf 1.10.163 bleiben die Hooks aus.
- Zurückgestellt: Remote-Figuren laufen lokal (`dev-ft` 0a5e80bf), braucht ein ungeprüftes `bhkCharacterController`-Layout.
- Im Spiel zu prüfen: Detect Life mit zwei Spielern, Survival-Modus, Tutorials und Begleiter.

## Stand 2026-12-12: Zielwinkel und VATS aus Upstream `dev-ft` (im Spiel ungetestet)
Von Hand portiert, weil sich die Commits von `dev-ft` nicht direkt übernehmen lassen. Launcher gebaut.
- **Zielwinkel:** Fremde Spieler zielen jetzt sichtbar nach oben und unten. `MiddleProcess::pitch` (0xB8) wird aus der übertragenen Drehung gesetzt, der Körper bleibt aufrecht (nach `dev-ft` 5bb22994).
- **VATS:** Beim Verbinden läuft die Zeit beim Zielen normal (`fVATSTimeMultTargetSelect` = 1), Kill-Cams sind aus (`fKillCamBaseOdds` = 0). Die ursprünglichen Werte werden gemerkt und beim Trennen zurückgesetzt (nach `dev-ft` efdcbba3). Vorher setzte der Code 0 (Zeit stand still) und stellte 0,04 statt 0,08 wieder her.
- Im Binary geprüft: 302826 ist der Wert von `fVATSTimeMultTargetSelect` (1.11.240 RVA `0x2F226C0`, Startwert 0,08), 175207 der Wert von `fKillCamBaseOdds` (1.10.163 `0x3729CD8`, 1.11.240 `0x2F1C920`, Startwert 0,1). 175207 ist neu in `data/final-1-11-240-0.csv`.
- Im Spiel zu prüfen: Zielen fremder Spieler, VATS mit zwei Spielern, Werte nach dem Trennen.

## Nicht getestet
- Regressionstest 1.10.163 mit den Next-Gen-Änderungen und dem Shutdown-Hook.

## Offene Aufgaben (nach Priorität)
1. **Adressen für 1.11.240:** Offen ist nur noch `ctor` 994875 (`data/open-1-11-240-0.csv`), den Next-Gen nicht braucht (eigener Weg in `SaveLoad.cpp`). Außerdem 2 RTTI-Namen ohne Treffer (`data/rtti-1-11-240-0.missing.csv`). Für neue Versionen gelten die Ideen weiter:
   Ideen: Ähnlichkeitsvergleich (Aufrufer/Aufgerufene/Strings/Konstanten), Querverweise aus bekannten Funktionen,
   F4SE-NG-Quellen (benannte Adressen), manuell im Disassembler. Siehe docs/PORTING.md.
2. **Struktur-Offsets und VTable-Indizes** im Client für Next-Gen prüfen (Klassengrößen/Felder haben sich teils
   geändert; Referenz: CommonLibF4-NG). Erst im Spieltest sichtbar.
3. **Echter Zwei-Spieler-Test auf 1.10.163** (`-Clients 2` oder zwei PCs), längere Sitzung mit `-Hold`.
4. **F4SE für 1.11.240** (0.7.9+) im Spielordner; der Client lädt F4SE selbst vor dem Spielstart, wenn vorhanden.
5. Upstream-Hinweis: Off-by-one-Fehler (docs/FINDINGS.md) betrifft nur Fallout; Skyrim nutzt den anderen Loader.

## Bekannte Probleme / Bugs
- Begleiter werden nicht synchronisiert: In jedem Client muss der Begleiter einzeln angesprochen werden (Dogmeat getestet). Niedrige Priorität, Vorrang hat der Port auf die neueste Version.
- Spiel friert beim Beenden ein (einmal bei Red Rocket beobachtet, Exit-Code `0xCFFFFFFF`, Windows-Ereignis 1002). Im Spiel selbst nicht aufgetreten, Ursache offen. Ein früherer Lauf endete sauber mit Exit-Code 0.
- Launcher auf 1.11.240 ohne vollständige Offsets: bricht absichtlich mit Meldung ab und schreibt
  `logs\missing-offsets-<version>.txt`. Mit `TP_ALLOW_MISSING_OFFSETS=1` geht es weiter (Absturz erwartet).
- Launcher findet die Spielinstallation sonst über die Bethesda-Registry → für Testkopien immer `--exePath` angeben.
- Fehlt die Address Library, zeigt `Code/client/main.cpp` einen Fehlerdialog. Ein Knopf darin öffnet die Nexus-Seite (Upstream-Verhalten).

## Versionen
| | |
|---|---|
| Upstream-Basis | TiltedEvolution `d6ce567b` (2024-11-03) |
| Spiel Ziel | Fallout 4 1.11.240 (Steam Build 24564252), SHA-256 `fdcef37a…72f8` |
| Spiel Old-Gen | 1.10.163, Depot 377162 Manifest `5847529232406005096` |
| Zwischenversion für Validierung | 1.11.191, Depot 377162 Manifest `5433405173062582852` |
