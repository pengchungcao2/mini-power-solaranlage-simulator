// Average input during a simulated ON interval, not a nameplate rating or a
// measured profile. Footprints include a stand for smaller tabletop devices.
// Sync additions with UE5/Tools/SyncAppliances.mjs. Never renumber saved kinds.
const at=(hour,minute)=>hour+minute/60
export const additions={
 microwave:['Mikrowelle',1200,62,49,12,at(12,5)],
 toaster:['Toaster',1000,46,36,7,at(7,4)],
 coffee:['Kaffeemaschine',900,46,46,at(7,5),at(7,11)],
 blender:['Standmixer',450,43,38,at(8,10),at(8,13)],
 rice:['Reiskocher',520,46,42,at(11,30),12],
 fryer:['Heißluftfritteuse',1250,48,48,18,at(18,20)],
 freezer:['Gefriertruhe',25,99,66,0,24],
 hob:['Induktionsplatte',1200,57,51,at(17,45),at(18,10)],

 laptop:['Laptop',50,75,53,9,16],
 monitor:['Monitor',25,70,44,9,17],
 printer:['Drucker',20,57,46,10,at(10,10)],
 router:['WLAN-Router',12,42,36,0,24],
 phone:['Handy am Ladegerät',10,35,33,21,23],
 tablet:['Tablet',12,40,36,19,21],
 shredder:['Aktenvernichter',250,44,33,15,at(15,5)],
 nas:['Netzwerkspeicher',22,42,40,0,24],
 desklight:['Schreibtischlampe',8,44,41,17,21],

 console:['Spielkonsole',140,60,44,18,20],
 stereo:['Stereoanlage',45,93,42,19,22],
 projector:['Beamer',190,53,42,20,22],
 radio:['Radiowecker',3,41,32,0,24],
 speaker:['Smart Speaker',5,34,32,0,24],
 aquarium:['Aquarium',55,86,44,0,24],
 sewing:['Nähmaschine',60,68,49,14,15],
 treadmill:['Laufband',750,75,154,17,at(17,30)],
 piano:['Digitalpiano',25,137,45,16,at(16,45)],

 hairdryer:['Haartrockner',1600,47,38,at(7,15),at(7,25)],
 shaver:['Elektrorasierer',15,36,33,at(7,25),at(7,30)],
 toothbrush:['Elektrozahnbürste',3,35,31,20,22],
 iron:['Bügeleisen',500,111,41,14,at(14,30)],
 vacuum:['Staubsauger',600,59,57,10,at(10,30)],
 robot:['Saugroboter',35,47,56,11,at(12,30)],
 instant:['Durchlauferhitzer',18000,62,47,7,at(7,6)],
 boiler:['Warmwasserboiler',1500,56,54,12,13],
 straightener:['Glätteisen',45,42,38,at(7,30),at(7,40)],

 aircon:['Mobile Klimaanlage',980,52,55,14,18],
 purifier:['Luftreiniger',30,38,38,9,21],
 humidifier:['Luftbefeuchter',24,39,39,20,7],
 dehumidifier:['Luftentfeuchter',285,45,38,10,14],
 heater:['Heizlüfter',1500,40,33,6,7],
 heatpump:['Wärmepumpe',1800,69,67,6,10],
 wallbox:['Wallbox',11000,60,46,at(12,30),14],
 ebike:['E-Bike am Ladegerät',120,62,46,12,16],
 pump:['Umwälzpumpe',18,48,40,5,22],

 // Optional example days and estimated input while ON. Sources and
 // assumptions for the next three groups are in research/garage27/devices.md.
 gardenpump:['Gartenpumpe',500,54,34,17,at(17,30)],
 rainpump:['Regenfasspumpe',350,39,35,18,at(18,20)],
 pondpump:['Teichpumpe',35,42,36,0,24],
 poolpump:['Poolfilterpumpe',180,72,48,10,16],
 pressurewash:['Hochdruckreiniger',1300,44,40,11,at(11,20)],
 mower:['Elektro-Rasenmäher',950,52,108,16,at(16,30)],
 hedge:['Heckenschere',350,103,39,16,at(16,20)],
 mowdock:['Mähroboter am Dock',55,59,80,11,14],
 floodlight:['LED-Außenstrahler',14,36,36,20,23],

 drillpress:['Tischbohrmaschine',450,57,58,14,at(14,10)],
 anglegrinder:['Winkelschleifer',550,57,42,at(14,10),at(14,20)],
 sander:['Exzenterschleifer',170,51,43,15,at(15,30)],
 jigsaw:['Stichsäge',350,51,43,at(14,30),at(14,45)],
 print3d:['3D-Drucker',80,65,68,9,15],
 shopvac:['Nass-/Trockensauger',950,52,55,16,at(16,15)],
 compressor:['Druckluftkompressor',1250,66,42,14,at(14,12)],
 solder:['Lötstation',25,58,43,19,at(19,45)],
 toolcharge:['Werkzeug-Akku',55,41,38,12,13],

 blanket:['Heizdecke',43,78,79,20,22],
 footwarm:['Fußwärmer',45,43,42,19,20],
 massage:['Massagesitzauflage',18,65,62,20,at(20,15)],
 hearing:['Hörgeräte-Ladebox',1,34,34,22,1],
 oxygen:['Sauerstoffkonzentrator',280,49,44,0,24],
 scooter:['E-Mobil am Ladegerät',130,67,125,22,2],
 bread:['Brotbackautomat',150,53,47,9,13],
 egg:['Eierkocher',400,39,38,at(7,10),at(7,18)],
 waffle:['Waffeleisen',650,42,41,15,at(15,20)]
}

// Keep the familiar nine models on the first UE page. All groups are
// non-overlapping so a catalogue count never includes a device twice.
export const applianceGroups={
 Klassiker:['fridge','tv','dish','washer','lamp','oven','pc','fan','dryer'],
 Küche:['kettle','microwave','toaster','coffee','blender','rice','fryer','freezer','hob'],
 'Büro & Netz':['laptop','monitor','printer','router','phone','tablet','shredder','nas','desklight'],
 Freizeit:['console','stereo','projector','radio','speaker','aquarium','sewing','treadmill','piano'],
 'Bad & Pflege':['hairdryer','shaver','toothbrush','iron','vacuum','robot','instant','boiler','straightener'],
 Haustechnik:['aircon','purifier','humidifier','dehumidifier','heater','heatpump','wallbox','ebike','pump'],
 'Garten & Wasser':['gardenpump','rainpump','pondpump','poolpump','pressurewash','mower','hedge','mowdock','floodlight'],
 Werkstatt:['drillpress','anglegrinder','sander','jigsaw','print3d','shopvac','compressor','solder','toolcharge'],
 'Alltag & Pflege':['blanket','footwarm','massage','hearing','oxygen','scooter','bread','egg','waffle']
}
