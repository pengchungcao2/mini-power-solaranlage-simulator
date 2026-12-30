# Haushaltslast und Eigenverbrauch in Version 1.011

## Welchen Unterschied machen die Zeitabstände?

Ein Wasserkocher zieht für wenige Minuten viel Strom. Glättet man den Verbrauch auf eine ganze Stunde, kann das Modell mehr davon mit Solarstrom decken, als während des Kochens verfügbar war. Bei einem Vergleich von 27 Lastprofilen betrug dieser Unterschied im Mittel 34,56 kWh im Jahr.

Für den Test wurden dieselben Rechnungen mit den vollständigen Viertelstundenwerten und mit den jeweiligen Stundenmitteln wiederholt. Beide Varianten haben dieselbe Jahressumme. Die Testanlage steht in der Simulation auf einem Berliner Ziegeldach und besteht aus zwei Modulen mit je 500 Wp und einem Wechselrichter ohne Speicher. Ihr Jahresertrag im Modell beträgt 941,14 kWh. Die Testpreise betragen 37,97 ct/kWh für Netzstrom, 8 ct/kWh für die Einspeisung und 120 € Grundpreis pro Jahr.

| Mehrersparnis bei Glättung auf Stundenwerte | Ergebnis im Test |
| --- | ---: |
| Kleinster Unterschied | 1,48 €/Jahr |
| Mittelwert | 10,36 €/Jahr |
| Größter Unterschied | 19,32 €/Jahr |
| Haushalte mit höherer berechneter Ersparnis | 27 von 27 |

Die Werte gelten nur für diesen Vergleich. Ein pauschaler Abzug im Rechner wäre unzulässig.

## Messdaten und Nachrechnung

Die Daten stammen aus [Schlemminger et al., Scientific Data 9, 56 (2022)](https://www.nature.com/articles/s41597-022-01156-1) und dem zugehörigen [Datensatz auf Zenodo](https://doi.org/10.5281/zenodo.5642902), CC BY 4.0. Verwendet wurden 2019, Zeitzone Europe/Berlin, Gruppe NO_PV, Haushaltslast HOUSEHOLD/table/P_TOT in Watt. Die gesonderte Wärmepumpenmessung wurde nicht addiert. Die Autoren interpolierten kurze Datenlücken. Sechs von 33 Reihen enthielten zusätzliche Lücken und wurden ausgeschlossen.

Die verbleibenden 946.080 Viertelstunden umfassen zusammen 80.624,703473 kWh. Die native Berechnung und die unabhängige Summierung stimmten pro Haushalt auf weniger als 0,000001 kWh überein. Für die Kontrollrechnung gilt je Viertelstunde

- Last in kWh gleich mittlere Leistung in Watt geteilt durch 4.000.
- Direktverbrauch gleich dem kleineren Wert aus Last und Solarertrag im Intervall.
- Einspeisung gleich Solarertrag abzüglich Direktverbrauch.
- Ersparnis gleich Direktverbrauch mal Bezugspreis plus Einspeisung mal Vergütung.

Für diese Gegenprobe wurde auf beiden Seiten derselbe simulierte Solarertrag je Stunde verwendet. Die Rechnung prüft Import, Zeitzone und Kostenrechnung. Sie belegt keine allgemeine Genauigkeit für Wetter, Speicher oder die nächste Stromrechnung.

## Wie viel Unsicherheit bleibt bei der Direktnutzung?

Eine weitere Kontrolle nutzt drei Haushalte aus [Open Power System Data, Household Data, 2020-04-15](https://data.open-power-system-data.org/household_data/2020-04-15/). Für 2017 wurden deutsche Ortszeit und Viertelstunden in zeitlicher Reihenfolge ausgewertet. Für jeden Haushalt wurden nur vollständige Stunden mit vier auswertbaren Viertelstunden verwendet. Fehlende, ausdrücklich interpolierte oder rückläufige Zählerwerte sowie rechnerisch negative Last oder Einspeisung über der Erzeugung wurden ausgeschlossen. Die Zeiträume unterscheiden sich.

Die Kontrollrechnung ermittelt den Verbrauch hinter dem Zähler aus PV-Erzeugung plus Netzbezug minus Einspeisung. Der Vergleichswert ist die gemessene PV-Erzeugung abzüglich Einspeisung. Die letzten zwei Spalten schätzen die Direktnutzung aus den jeweiligen Mittelwerten derselben aufgezeichneten Last und Erzeugung. Alle Energieangaben sind kWh über den ausgewerteten Zeitraum.

| Haushalts-ID | Viertelstunden | PV minus Einspeisung | Schätzung je 15 min | Schätzung je Stunde |
| --- | ---: | ---: | ---: | ---: |
| DE_KN_residential3 | 16.112 | 649,33 | 690,29 | 723,06 |
| DE_KN_residential4 | 33.240 | 2.254,30 | 2.403,37 | 2.500,17 |
| DE_KN_residential6 | 28.900 | 7.555,53 | 7.609,51 | 7.622,73 |

Auch innerhalb einer Viertelstunde können Bezug und Einspeisung wechseln. Unterschiede der Messgeräte und weitere Verbraucher können das Ergebnis beeinflussen. Diese drei Fälle illustrieren die Grenzen der Zeitauflösung. Sie sind keine vollständigen Jahresprognosen. Der Simulator behält die gemessenen Lastintervalle im Vergleich bei und verteilt den simulierten PV-Ertrag innerhalb einer Stunde gleichmäßig.

Für eine Kontrolle am eigenen Standort sind Haushaltsverbrauch, PV-Ertrag und Zählerdaten über denselben Zeitraum notwendig. Eine einzelne OpenDTU-Abfrage liefert einen Momentwert und den Tagesertrag. Aus einem solchen Messpunkt lässt sich kein belastbarer Jahresertrag hochrechnen.
