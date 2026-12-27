// Public sources only. Forum links describe the question, never a product approval.
// Evidence and scope of each paraphrase are in research/garage27/customer-questions.md.
const ref=(title,url)=>({title,url})
const forum=(title,path)=>ref('Photovoltaikforum · '+title,'https://www.photovoltaikforum.com/thread/'+path)
const reddit=(community,title,path)=>ref('Reddit · '+title,'https://www.reddit.com/r/'+community+'/comments/'+path+'/')
const balcony=(title,path)=>reddit('Balkonkraftwerk',title,path)
const cars=(title,path)=>reddit('Elektroautos',title,path)
const solar=ref('evcc · PV-Laden','https://docs.evcc.io/de/features/solar-charging/')
const plan=ref('evcc · Ladepläne','https://docs.evcc.io/de/features/plans/')
const battery=ref('evcc · Hausbatterie','https://docs.evcc.io/de/features/battery/')
const storage=ref('Verbraucherzentrale · Batteriespeicher','https://www.verbraucherzentrale.de/wissen/energie/erneuerbare-energien/lohnen-sich-batteriespeicher-fuer-photovoltaikanlagen-24589')
const balconyFAQ=ref('Verbraucherzentrale · Steckersolar','https://www.verbraucherzentrale.de/wissen/energie/erneuerbare-energien/faq-zu-steckersolargeraeten-das-sind-die-haeufigsten-fragen-86652')
const dayJob=cars('Laden nach der Arbeit','1voh9zm/wie_ladet_ihr_euer_eauto')
const slowCharge=cars('Langsames Laden mit PV','1tin8gs')
const emergency=balcony('Notstromausgang im Alltag','1ycr8i9/frage_zum_notstromausgang')

export const garageFAQ=[
 {
  q:'Kann mein 800-W-Balkonkraftwerk das E-Auto allein laden?',
  a:'Bei 6 A braucht das Auto im Modell schon einphasig 1.380 W. Selbst ohne Hausverbrauch fehlen bei 800 W noch 580 W. Vergleiche „Nur PV-Überschuss“ mit „PV + Netz vor Abfahrt“. In der Ladebilanz siehst du, wie viel Solarstrom beim Laden tatsächlich mitfließt.',
  action:'pvonly',refs:[solar,balcony('Balkonstrom fürs Auto','1psc8oc')]
 },
 {
  q:'Ich speise 2 kW ein. Warum startet die dreiphasige Wallbox nicht?',
  a:'Dreiphasig beginnt die Ladung im Modell bei 4.140 W. Bei 2.000 W Überschuss reicht es für eine Phase. Teste beide Einstellungen bei gleicher Standzeit. Ob dein Auto und deine Wallbox eine Umschaltung erlauben, steht in den Geräteunterlagen.',
  action:'garage',refs:[solar,slowCharge]
 },
 {
  q:'Warum pausiert das Auto, sobald eine Wolke kommt oder der Backofen angeht?',
  a:'Zum Laden zählt, was nach Haushalt und Hausspeicher übrig bleibt. Sinkt die Leistung unter die Startschwelle, pausiert reines PV-Laden im Modell. Vergleiche den Tagesverlauf mit und ohne Backofen. Bei echten Anlagen können Schaltverzögerungen kurze Einbrüche überbrücken.',
  action:'pvonly',refs:[solar,cars('Ladeabbrüche bei Überschuss','1rkh84h')]
 },
 {
  q:'Zieht die Wallbox abends meinen Hausspeicher leer?',
  a:'Im Versuch bekommt das Auto nur direkten PV-Überschuss und je nach Modus Netzstrom. Ein echter Hausspeicher kann auch die Wallbox mitversorgen. Prüfe während des Ladens die Entladekurve. Eine Entladesperre setzt eine passende Batteriesteuerung voraus.',
  action:'garage',refs:[battery,forum('Wallbox und Hausspeicher','186135-goodwe-gw10k-et-hybrid-wechselrichter-sammelthread-erfahrungen/?pageNo=509')]
 },
 {
  q:'Ich bin tagsüber auf der Arbeit. Reicht der Solarstrom bis zur nächsten Abfahrt?',
  a:'Trage Fahrtage, Rückkehr und Abfahrt ein. Vergleiche einen Werktag mit einem freien Tag. „PV + Netz vor Abfahrt“ ergänzt fehlende Energie so spät wie möglich. Ein kurzes Ladefenster kann trotzdem zu knapp sein. Prüfe getrennt, ob das Ladeziel oder sogar die Fahrstrecke verfehlt wurde.',
  action:'reserve',refs:[plan,dayJob]
 },
 {
  q:'Ist der günstige Nachtstrom für meinen Arbeitsweg wirklich billiger?',
  a:'Gib dein Preisfenster und den tatsächlichen Preis je kWh ein. Vergleiche bei gleicher Fahrstrecke die Netzkosten mit dem Laden vor Abfahrt. Prüfe auch die gesamte Stromrechnung und entgangene Einspeisevergütung. Der Sonderpreis im Modell gilt nur für den Netzstrom des Autos.',
  action:'night',refs:[plan,forum('Nachtstrom und PV-Ladezeiten','214658-pv-anlagenneuling-mit-s%C3%BCdseite-sucht-ca-18kwp-und-30kwh-speicher-f%C3%BCr-e-auto/?pageNo=2')]
 },
 {
  q:'Die Wallbox zählt 10 kWh. Warum kommen im Auto nur 9 kWh an?',
  a:'Bei 90 % Ladewirkungsgrad geht in diesem Beispiel eine Kilowattstunde beim Laden verloren. Vergleiche „Wallbox“ und „Im Auto geladen“. Der tatsächliche Verlust hängt unter anderem von Fahrzeug und Ladeleistung ab. Gib den Fahrverbrauch ohne bereits eingerechnete Ladeverluste an.',
  action:'garage',refs:[ref('ADAC · Gemessene Ladeverluste','https://www.adac.de/rund-ums-fahrzeug/elektromobilitaet/laden/ladeverluste-elektroauto-studie/'),slowCharge]
 },
 {
  q:'Warum erkennt die Wallbox bei Nulleinspeisung keinen Überschuss?',
  a:'Eine Regelung, die nur die Einspeisung am Netzzähler auswertet, sieht bei 0 W kein Startsignal. Im Modell ist der rechnerische Überschuss bekannt. Prüfe, welche Messwerte Wechselrichter und Ladesteuerung tatsächlich austauschen. Lass vorgegebene Einspeisegrenzen unverändert.',
  action:'pvonly',refs:[solar,forum('Überschuss bei Nulleinspeisung','251087-%C3%BCberschussladen-bei-nulleinspeisung/')]
 },
 {
  q:'Waschmaschine und Geschirrspüler mittags zusammen starten oder nacheinander?',
  a:'Teste erst beide zur selben Zeit. Verschiebe dann nur den Geschirrspüler bei gleicher Laufzeit. Vergleiche Netzbezug und Einspeisung. Nacheinander lohnt sich, wenn gerade beide Geräte zusammen mehr Leistung brauchen, als die Anlage liefert, und später noch Sonne da ist.',
  action:'home',refs:[ref('SMA · Zeitlich flexible Verbraucher','https://manuals.sma.de/HM-20-ennexOS/de-DE/12983164683.html'),balcony('Überschuss im Haushalt nutzen','1kyqost')]
 },
 {
  q:'Wie trage ich die kWh vom Waschmaschinenlabel als Watt ein?',
  a:'Beispiel mit 50 kWh je 100 Eco-Wäschen und 2,5 Stunden pro Waschgang. Das sind 0,5 kWh je Wäsche und im Mittel 200 W. Trage 200 W für 2,5 Stunden ein. Kurze Heizspitzen sind darin geglättet. Der Zeitplan im Modell wiederholt sich täglich.',
  action:'home',refs:[ref('Verbraucherzentrale · Energielabel der Waschmaschine','https://www.verbraucherzentrale.de/wissen/energie/strom-sparen/beim-kauf-einer-waschmaschine-an-den-stromverbrauch-denken-5891'),balcony('Leistungsprofil beim Waschen und Spülen','1lkomvw')]
 },
 {
  q:'Der Kühlschrank läuft den ganzen Tag. Muss ich seine volle Leistung für 24 Stunden ansetzen?',
  a:'Nutze den gemessenen Tagesverbrauch als Mittelwert. Bei 0,72 kWh pro Tag sind das 720 Wh geteilt durch 24 Stunden, also 30 W. Wähle Dauerbetrieb. Ist der Kühlschrank schon im Verbrauchsprofil enthalten, zähle ihn kein zweites Mal. Für den Motorstart reicht ein Mittelwert allein nicht.',
  action:'home',refs:[ref('Anker SOLIX · Kühlschrank und Kompressor','https://www.ankersolix.com/de/blogs/portable-power/notstromaggregat-fuer-kuehlschrank-und-gefrierschrank'),forum('Grundlast und Kühlgeräte','166408-auslegung-von-balkonkraftwerken/')]
 },
 {
  q:'Reicht eine smarte Steckdose, um den Verbrauch der ganzen Wohnung zu regeln?',
  a:'Ein Smart Plug misst nur die angeschlossenen Geräte. Ein passendes Smart Meter am Netzanschluss erfasst den Austausch des gesamten Haushalts mit dem Netz. Vergleiche den Verbrauch eines Einzelgeräts mit dem Hausbedarf. Prüfe vor dem Kauf die Kompatibilität mit deinem Speicher.',
  action:'home',refs:[ref('Anker SOLIX · Smart Plug und Smart Meter Gen 2','https://www.ankersolix.com/de/products/a17x8312'),balcony('Smarte Steckdose statt Zähler','1v767ca')]
 },
 {
  q:'Seit dem Routerwechsel fehlen Messwerte. Ist der Speicher ausgefallen?',
  a:'Vergleiche den letzten Zeitstempel in der App mit dem lokalen Zähler. Bei Solarbank 2 E1600 Pro und Plus müssen Smart Meter und Speicher im selben WLAN sein. Im Test fällt nur die Anzeige aus. Ob ein echtes Gerät weiterregelt, hängt von seiner Verbindung und Steuerung ab.',
  action:'wifi',refs:[ref('Anker SOLIX · WLAN des Smart Meters','https://support.ankersolix.com/de/s/article/Erfordert-das-Smart-Meter-Zugang-zum-Internet-oder-muss-es-in-Bereichen-mit-Internetverbindung-installiert-werden'),forum('WLAN-Verlust am Smart Meter','228451-anker-solix-2-solarbank/?pageNo=179')]
 },
 {
  q:'Garantiert ein Smart Meter mit Speicher immer genau 0 W Einspeisung?',
  a:'Bei Hoymiles HiBattery regelt das System mit passendem Smart Meter möglichst nahe an null. Prüfe zuerst, ob in der App aktuelle Messwerte eintreffen und der richtige Betriebsmodus aktiv ist. Die rechnerische Grenze im Versuch sagt nichts über kurze Regelabweichungen am echten Zähler aus.',
  action:'devices',refs:[ref('Hoymiles · Smart Meter mit HiBattery','https://de.hoymiles.com/pages/how-to-pair-a-hoymiles-smart-meter-with-hibattery')]
 },
 {
  q:'Kann ich meinen vorhandenen Mikrowechselrichter beim Nachrüsten behalten?',
  a:'Bei einem passenden AC-Speicher kann der vorhandene Wechselrichter bleiben. Der SolarFlow 2400 AC+ von Zendure erfasst den Überschuss über einen kompatiblen Sensor oder Zähler. Die Module bleiben am PV-Wechselrichter. Prüfe die Freigabe für deine konkrete Kombination.',
  action:'devices',refs:[ref('Zendure · SolarFlow 2400 AC+','https://www.zendure.de/products/zendure-solarflow-2400-ac-plus'),balcony('Speicher bei vorhandenem Wechselrichter','1v1kws3')]
 },
 {
  q:'Kann ich einen älteren Erweiterungsakku mit einem neuen kombinieren?',
  a:'Prüfe zuerst die genaue Bezeichnung von Hauptgerät und Zusatzakkus. Anker erlaubt bei der Solarbank 3 E2700 Pro die Kombination aus BP1600 und BP2700. Für andere Modelle ist die jeweilige Freigabe entscheidend. Eine passende Kapazität im Vergleich genügt dafür nicht.',
  action:'devices',refs:[ref('Anker SOLIX · BP2700 und BP1600','https://www.ankersolix.com/de/products/a17c53z1-85sr')]
 },
 {
  q:'Der Akku ist morgens leer. Bringt ein zweiter Akku etwas?',
  a:'Prüfe zuerst den Vortag. War der Speicher voll und ging danach noch Strom ins Netz, könnte mehr Kapazität helfen. Wurde er kaum geladen, fehlt meist Solarstrom für den zweiten Akku. Vergleiche bei gleichem Verbrauch den jährlichen Netzbezug mit und ohne Erweiterung.',
  action:'devices',refs:[storage,balcony('Erweiterung abwägen','1rix8mi/erweiterungsbatterie_oder_nicht')]
 },
 {
  q:'Warum knickt die Leistung jeden Nachmittag zur gleichen Uhrzeit ein?',
  a:'Vergleiche an mehreren klaren Tagen die Uhrzeit des Einbruchs mit dem Schatten von Bäumen, Geländer oder Nachbarhaus. Prüfe auch, ob der Speicher gerade voll wird. Der Schattentest verringert die Leistung des gesamten Felds pauschal. Einzelne verschattete Zellen kann er nicht nachbilden.',
  action:'shade',refs:[balconyFAQ,forum('Täglicher Leistungseinbruch','181912-leistungseinbruch-balkonsolar/')]
 },
 {
  q:'Warum ist bei Stromausfall die Wohnung dunkel, obwohl der Akku voll ist?',
  a:'Ein netzgebundener Wechselrichter schaltet bei Netzausfall ab. Ein separater Notstromausgang kann einzelne Geräte versorgen. Für die Wohnung braucht es ein dafür ausgelegtes Ersatzstromsystem. Im Ausfalltest siehst du unter „Nicht versorgt“, wie viel Leistung ohne Ersatzstrom fehlt.',
  action:'outage',refs:[balconyFAQ,storage,emergency]
 },
 {
  q:'Wie lange laufen Kühlschrank und Router an einer Powerstation?',
  a:'Wähle die beiden Geräte aus und trage die tatsächliche Startladung ein. Vergleiche die Laufzeit mit und ohne Kühlschrank. Reserve, Eigenbedarf und Verluste verkürzen sie. Prüfe zusätzlich den Anlaufstrom des Kompressors und die zulässige Spitzenleistung der Powerstation. Der Test verwendet Mittelwerte.',
  action:'backup',refs:[ref('Anker SOLIX · Anlaufleistung und Laufzeit','https://www.ankersolix.com/de/blogs/portable-power/notstromaggregat-fuer-kuehlschrank-und-gefrierschrank'),emergency]
 }
]
