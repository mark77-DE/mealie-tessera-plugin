## 0.5.64 - 2026-12-06
- Abgeschnittene zweite Zeile bei zweizeiligen Rezeptnamen behoben; Namen werden auf zwei Zeilen begrenzt und mit „…“ gekürzt.
- Touch-Bereiche von Kochmodus-Schalter und Portionstasten in der Rezeptdetail-Kopfzeile korrigiert (vertikaler Versatz fehlte).
- Schritte mit Timer sind mindestens so hoch wie der Timer-Button, damit er den Trennstrich nicht mehr berührt.

## 0.5.63 - 2026-12-06
- Übersichtstitel und ausgewählten Rezeptnamen im fünften `open_card`-Parameter übergeben; Entity-Parameter leer lassen, damit Tessera nicht mehr den Namen des Kochmodus-Tiles als Titel übernimmt.


## 0.5.62 - 2026-12-06
- Nativen Übersichtstitel auf „Mealie Rezepte“ und Detailtitel auf den Namen des ausgewählten Rezepts setzen.
- Doppelte Überschriften im Karteninhalt entfernen, damit jeder Seitentitel nur einmal in Tesseras Kopfzeile erscheint.

## 0.5.56 - 2026-12-05
- Alexa-Lautsprecher über eine durchsuchbare Namensauswahl statt Geräte-ID konfigurieren.
- Timer über die native Home-Assistant-Aktion der Bridge auslösen.

## 0.5.55 - 2026-12-05
- Alexa-Timer direkt an Zubereitungsschritten starten; strukturierte Mealie-Dauer verwenden und fehlende Zeitangaben aus dem Schritttext ableiten.
- Alexa-Geräte-ID in den Plugin-Optionen konfigurieren.

## 0.5.53 - 2026-12-04
- Touch-Trefferfläche des Kategorienfilters an den sichtbaren Versatz von 40 px anpassen.
- Versionszusatz aus dem nativen Kartentitel „Mealie-Rezepte“ entfernen.

## 0.5.52 - 2026-12-04
- Seitenanzeige und Rezeptanzahl gemeinsam vertikal mittig zwischen den Navigationsbuttons ausrichten.
- Kategorienfilter um 40 Design-Pixel und Rezeptübersicht um weitere 40 Pixel nach unten verschieben.

## 0.5.51 - 2026-12-04
- Rezeptübersicht um weitere 25 Design-Pixel nach unten verschieben, damit unterhalb des Kategorienfilters mehr Luft entsteht.

## 0.5.50 - 2026-12-04
- Portionen in der Rezeptübersicht durch Zubereitungszeit links und Gesamtzeit rechts ersetzen; auch mehrtägige Zeitangaben unterstützen.
- Metadatenzeile für die 105 px hohen Karten auf 62 Design-Pixel nach unten verschieben.

## 0.5.49 - 2026-12-04
- Höhe der Boxen angepasst

## 0.5.48 - 2026-12-04
- Rezeptübersicht auf vier Spalten umstellen; weiterhin 20 Rezepte pro Seite und unveränderte Kartenhöhe von 80 px.

## 0.5.47 - 2026-12-04
- Ausgeschlossene Kategorien auch aus der Kategorieauswahl entfernen (Bridge 0.2.11 oder neuer erforderlich).

## 0.5.46 - 2026-12-04
- Geänderte Kategorie-Ausschlüsse sofort übernehmen und Rezeptliste aktualisieren.
- Übersicht leeren, wenn aktive Filter keine Rezepte ergeben; bei Anfragefehlern die bisherige Liste beibehalten.

## 0.5.45 - 2026-12-04
- Mehrfachauswahl für auszuschließende Kategorien in den Tessera-Tile-Einstellungen ergänzen.
- Ausschlüsse an die Bridge übergeben und vor der Seiteneinteilung anwenden.

## 0.5.44 - 2026-12-04
- Beschriftung des Kochmodus-Schalters verbreitern, damit „Kochmodus“ vollständig sichtbar ist.

## 0.5.43 - 2026-12-04
- Echten Home-Assistant-Schalter **Kochmodus** in der Rezept-Detailansicht ergänzt.
- Zustand wird aus der ausgewählten HA-Switch-Entität übernommen; Änderungen durch Automationen werden zurückgespiegelt.
- Der Rezeptbrowser-Tile kann im Tessera-Editor mit der Switch-Entität der Bridge verknüpft werden.

## 0.5.42
- Kategorie-Filter auf vier Spalten umstellen.
- Kategorie-Buttons von 40 auf 60 Design-Pixel (+50 %) vergrößern; Darstellung und Touch-Erkennung verwenden dieselbe Geometrie.

## 0.5.41
- Kategorie Box kleiner
  
## 0.5.40
- Rezeptkarten in Tag- und Nachtmodus neutral und themeabhängig gestalten; Akzentblau nur für aktive Kategorien und abgehakte Zutaten verwenden.
- Karten- und Buttonrahmen dezenter gestalten und Rezeptkartenflächen beim Themewechsel aktualisieren.
- Trennlinie zwischen Zutaten und Zubereitung bis auf 4 px an den unteren Rand verlängern.

## 0.5.39
- Breiterer Strich zwischen Zutaten und Zubereitung.

## 0.5.38 - 2026-12-03
- Kategorien-Beschriftung innerhalb der Box etwas nach unten verschieben.
- Seitenanzeige und Rezeptanzahl im unteren Bereich weiter nach unten setzen.

## 0.5.37 - 2026-12-03
- Versionsnummer in die native Tessera-Kartenüberschrift übernehmen; doppelte interne Überschrift entfernen.
- Kategorien-Filter nach oben links verschieben und Beschriftung vertikal zentrieren.


## 0.5.36 - 2026-12-03
- Installierte Plugin-Version direkt neben „Mealie-Rezepte“ anzeigen.
- Trefferanzahl unter die mittige Seitenanzeige verschieben und Einzahl/Mehrzahl korrekt anzeigen (z. B. „1 Rezept“, „84 Rezepte“).
- Kategorie-Filter als größere, umrandete Box mit dunkler Schrift darstellen; auch die Kategorieeinträge vergrößern.


## 0.5.34 - 2026-12-03
- Fehlende englische Übersetzungen für die Kategorieauswahl ergänzt.

## 0.5.33 - 2026-12-03
- Dynamische Mealie-Kategorien im eigenen Auswahlbildschirm anzeigen.
- „Alle Rezepte“ und aktive Kategorie auswählbar machen; Kategorie-ID bei allen Rezeptseiten-Anfragen mitsenden.
- Kategorieauswahl und Rezeptübersicht miteinander verknüpfen.

## 0.5.32 - 2026-12-03
- Rezeptübersicht: nicht verfügbare Navigationsrichtungen ausblenden; auf der ersten Seite nur Weiter, auf der letzten Seite nur Zurück. Bei nur einer Seite keine Pfeile.

## 0.5.31 - 2026-12-03
- Dezente vertikale Trennlinie zwischen Zutaten und Zubereitung ergänzen; Breite, Farbe und unteren Randabstand zentral in `mealie_style.h` konfigurierbar machen.
- Vorhandene Größen- und Abstandsparameter der Portions- und Spalten-Navigationsbuttons in der Style-Datei ausdrücklich dokumentieren.

## 0.5.30 - 2026-12-03
- Vor-/Zurück-Buttons in Zutaten- und Zubereitungsspalte um 50 % auf 72 Design-Pixel vergrößern.
- Pfeile proportional skalieren und mittig ausrichten; erkannte Pager-Taps mit Spalte, Richtung und Seitenstand protokollieren.


## 0.5.29 - 2026-12-02
- Portionsauswahl in der Rezeptdetailansicht mit Plus-/Minus-Tasten ergänzen.
- Zutatenmengen anhand der ursprünglichen Portionszahl über die Mealie Tessera Bridge neu berechnen lassen; nicht geparste Freitext-Zutaten bleiben unverändert.


## 0.5.28 - 2026-12-01
- Einleitung der Style-Datei präzisieren und Schriften, Theme-Farben sowie Design-Pixel verständlich erklären.

## 0.5.27 - 2026-12-01
- Kommentare in der Style-Datei erweitern: Formatierungsbereiche und Wirkung des Schalters CARD_USE_ACCENT_BG eindeutig dokumentieren.

## 0.5.22 - 2026-11-30
- Laufzeitdiagnosen für Rezept-Detailpakete, Fragmentgrößen, vollständig zusammengesetzte Zubereitungsschritte sowie Zutaten- und Schrittanzahl ergänzen.
- Fragment-Indizes innerhalb jedes ursprünglichen Mealie-Zubereitungsschritts beibehalten, damit Tessera den vollständigen Text korrekt zusammensetzen kann.

## 0.5.20 - 2026-11-30
- Beide Navigationspfeile um einen Pixel nach oben verschieben, damit sie optisch besser zentriert sind.

## 0.5.19 - 2026-11-30
- Seiten-Navigationsbuttons um 15 px auf 60 px Höhe reduzieren; Breite unverändert lassen und vollständig innerhalb des Footers platzieren, damit die Unterkante nicht mehr abgeschnitten wird.

## 0.5.18 - 2026-11-30
- Textfarbe des Rezeptbrowser-Tiles beim Wechsel zwischen hellem und dunklem Theme aktualisieren.

## 0.5.17 - 2026-11-30
- Titel der Rezeptübersicht auf die größere Überschriften-Schrift umstellen, damit er auch im dunklen Modus gut lesbar bleibt.

## 0.5.16 - 2026-11-29
- Sichtbare Seiten-Navigationstasten 3x breiter und 25 % höher darstellen; Pfeile mittig ausrichten und Touchprüfung an die tatsächlichen Tastenflächen koppeln.
- Touch-Treffer und Fehltreffer in Zutaten- und Zubereitungslisten zur Diagnose protokollieren.

## 0.5.8 - 2026-11-29
- Vollständige Zutaten- und Schritttexte aus UTF-8-sicheren Fragmenten zusammensetzen, um Tesseras 48-Byte-Grenze je Textfeld einzuhalten.

## 0.5.7 - 2026-11-29
- Alle Zutaten und Zubereitungsschritte in kompakten, aufeinanderfolgenden Datenpaketen laden; vollständige Eintragstexte beibehalten.
- Die tatsächlichen Mealie-Antwortfelder `ingredients` und `instructions` auslesen.


## 0.5.5 - 2026-11-29
- Detaillierte Tile-relative Touchkoordinaten, Footer-Grenzen, Navigations-Trefferflächen und Rezeptkarten-Geometrie im Laufzeitprotokoll ausgeben.
- Eindeutige Ergebnisse PREVIOUS, NEXT, FOOTER_MISS und RECIPE_MISS protokollieren.

## 0.5.4 - 2026-11-28
- Richtung der Zurück-/Weiter-Pfeile korrigiert.
- Für die Trefferprüfung die von Tessera dokumentierten Tile-relativen Touchkoordinaten direkt verwenden, ohne Bildschirmkoordinaten-Offset.
- Debug-Protokollierung für erkannte und nicht zugeordnete Rezeptberührungen ergänzt.

## 0.5.3 - 2026-11-28
- Nicht unterstützte Pfeilzeichen durch klar erkennbare quadratische Navigationstasten mit gezeichneten Pfeilen ersetzen.
- Seitenwechsel nur noch innerhalb der sichtbaren quadratischen Touchflächen auslösen.
- Gesamtzahl der Rezepte beim Laden einer anderen Seite beibehalten; temporäre Ladezähler entfernen.

## 0.5.0 - 2026-11-28
- Direkten Mealie-HTTP-Zugriff durch native Home-Assistant-Response-Services ersetzt.
- Mealie-API-Token, Serveradresse und Tessera-Netzwerkberechtigung entfernt.
- Bestehende Mealie-Integration in Home Assistant über die Mealie Tessera Bridge verwenden.
- Native HA-Command-Fixtures für die 24-Rezepte-Vorschau ergänzt.

## 0.4.7 - 2026-11-27
- Vorbereitende direkte Fetch-Variante; wird in 0.5.0 durch den nativen Home-Assistant-Datenweg ersetzt.

## 0.4.6 - 2026-11-27
- Rezeptzusammenfassungen in Fünferpaketen laden und bis zu 24 Treffer kombinieren.
- Rezeptdetails per Slug laden und dreispaltiges Vollbildraster ergänzen.

## 0.4.5 - 2026-11-27
- Rezeptliste direkt aus der Mealie-Antwort lesen.

## 0.4.4 - 2026-11-26
- Kompakte Rezeptfelder zur Einhaltung der Tessera-Antwortgrenze verwenden.

## 0.4.3 - 2026-11-22
- Große Tessera-Touchdisplays freischalten und automatisierte Preview-Builds ergänzen.

## 0.4.2 - 2026-11-22
- Unterstütztes 10,1-Zoll-Guition JC8012P4A1 V3 korrigieren.
- Beispieldaten für Rezeptsuche und Rezeptdetails ergänzen.

## 0.4.1 - 2026-11-19
- Rezepte aus der Trefferliste öffnen und Zutaten sowie Zubereitung anzeigen.
- Gesamtzeit und Portionen in der Detailansicht anzeigen.

## 0.4.0 - 2026-11-18
- Erstes installierbares Plugin-Grundgerüst mit Rezeptsuche.
- Rezeptnamen, Gesamtzeit und Portionen anzeigen.
