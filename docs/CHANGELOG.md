# Änderungen

## v0.3.2 (2026-12-22)
Vorabversion, noch nicht im Spiel getestet, siehe [STATUS.md](STATUS.md).

### Behoben
- Verletzte Figuren bekamen bei den anderen einen zu hohen Höchstwert (seit v0.3.0), Modifikatoren zählten doppelt.
- Bau-Sync: Benutzt jemand einen gebauten Stuhl, Behälter oder ein Terminal, wirkt das nicht mehr auf die Figur des anderen.
- Starter: Passwörter mit Anführungszeichen oder Backslash am Ende, gesperrte Zwischenablage.
- Server: Trennt sich jemand vor dem Laden, verschwindet nicht mehr die Figur eines anderen.
- Server: Treffer änderten die Ausdauer statt der Gesundheit. Mehrere mögliche Abstürze, Rechteprüfung und Minuten bei `SetTime`.
- Nach einem Serverneustart: falsche Behälter und stehende Spielzeit behoben.
- Mehrere mögliche Abstürze im Spiel bei nicht mehr geladenen Figuren.
- Fraktionswechsel von Mitspielern und vom Server erzeugten Figuren kommen an.
- Server-Skripte: `Kick` und `addEventHandler` innerhalb eines Ereignisses lassen den Server nicht mehr abstürzen, `SetTime` geht ohne Zeitfaktor.
- Gegenstände, die nur im Inventar liegen, werden bei Mitspielern nicht mehr fälschlich angelegt.
- Nach einem Absturz werden keine fremden Dateien mit „crash“ im Pfad mehr gelöscht.
- Mehrere mögliche Abstürze bei Animationen, Schlössern, Ladebildschirm und Untertiteln.
- Server-Skripte: `glm.dot`, `glm.normalize`, `glm.inverse` und `glm.transpose` gehen mit allen angebundenen Typen.
- Steam-Tunnel: mögliches Stehenbleiben und Abbruch durch eine einzelne getrennte Verbindung.

## v0.3.1 (2026-12-19)
Vorabversion, noch nicht im Spiel getestet, siehe [STATUS.md](STATUS.md).

### Neu
- Fremde Spieler und NPCs berechnen ihre Bewegung nicht mehr selbst, sie folgen nur dem Besitzer (nur 1.11.240).

### Behoben
- Server: Fehlermeldungen von mimalloc und Sentry bei jedem Start.

## v0.3.0 (2026-12-19)
Vorabversion. Die meisten Neuerungen sind noch nicht im Spiel getestet, siehe [STATUS.md](STATUS.md).

### Neu
- Bau-Sync: Stromkabel werden übertragen und ins Stromnetz eingebunden, auch für Nachzügler. Schalter an gebauten Objekten wirken für alle.
- NPCs wechseln den Besitzer sauber: Der Server vergibt Besitz mit Versionsnummer, veraltete Daten früherer Besitzer werden verworfen.
- Fremde Spieler und NPCs bewegen sich flüssiger: adaptive Wiedergabe statt fester Verzögerung, Animationen werden nachgespielt.
- Server: `--generate-config` erzeugt eine `STServer.ini` mit Standardwerten.
- Fremde Spieler zielen sichtbar nach oben und unten.
- Gezogene Waffen fremder Spieler sind sichtbar (nur 1.11.240).
- Inventar-Änderungen von Figuren und Spielern werden gesendet: Handel, Plündern, Aufheben, Fallenlassen, Konsole und Belohnungen (Figuren nur 1.11.240).
- Angebaute Waffen- und Rüstungsmods werden synchronisiert (Anbauen nur 1.11.240). Neues Protokoll: Client und Server müssen zusammenpassen.
- Fallengelassene Gegenstände sehen alle Spieler, und nur einer kann sie aufheben (nur 1.11.240). Server-Einstellung `Gameplay:bEnableItemDrops` ist für Fallout 4 standardmäßig an.
- Fraktionsänderungen und Höchstwerte von Figuren werden richtig übertragen (Upstream-Fixes #794, #734).
- F4SE startet vor dem Spiel, Plugins finden ihre Abhängigkeiten. Server: `ModPolicy:bAllowF4SE`.
- Fremde Spieler schauen sichtbar dorthin, wo ihr Spieler hinschaut (nur 1.11.240).
- Server: `Gameplay:bAllowConsoleCommands` und `ToggleConsoleCommands` sperren getippte Konsolenbefehle außer `tfc`, `tm`, `coc` (Sperre nur 1.11.240).
- VATS läuft im Mehrspieler in normaler Geschwindigkeit, ohne Kill-Cams.

### Behoben
- Weibliche Figuren wurden bei den anderen männlich angezeigt.
- Speicherlecks und ungeprüfte Indizes bei Animationsdaten aus dem Netz.
- Absturz beim Erzeugen eines Actors, der noch lädt.
- NPCs ruckelten nach einem Kampf mehrere Sekunden.
- Bau-Sync: Ein Schalter konnte nach einer fremden Betätigung die nächste eigene Betätigung verschlucken.
- Mehrere Clients auf einem PC schreiben getrennte Logs.
- VATS: Die Zeit stand beim Zielen im Mehrspieler still, und nach dem Trennen kam die falsche Zeitlupe zurück.
- Detect Life zeigte die markierten Ziele auch den anderen Spielern.
- Erfolge, Tutorials, Survival-Bedürfnisse und Begleiter-Zuneigung wurden zwischen den Spielern synchronisiert.
- Mögliches Einfrieren des Spiels durch eine falsch gesperrte Extra-Daten-Liste.
- Mitspieler konnten in den Fluchtmodus fallen, und die Engine antwortete im Dialog für fremde Spieler (nur 1.11.240).

## v0.2.0 (2026-10-31)
Englische Dokumentation.

## v0.1.0 (2026-10-30)
Erster Release.