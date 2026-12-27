// Append after all existing Web entries. Native decor dimensions are
// depth × width × height in cm. Keep the existing Web plant under "green".
const entries=[
 ['sink','Spülenschrank',64,100,126],
 ['drawer','Schubladenschrank',64,52,92],
 ['counter','Arbeitsplatte',64,80,92],
 ['island','Kücheninsel',92,176,95],
 ['diningChair','Esszimmerstuhl',54,50,91],
 ['armchair','Sessel',92,90,91],
 ['rugTable','Couchtisch',66,110,53],
 ['tvBench','TV-Bank',44,152,62],
 ['sideboard','Sideboard',48,144,90],
 ['coat','Garderobe',40,88,182],
 ['singleBed','Einzelbett',205,96,98],
 ['nightstand','Nachttisch',46,48,54],
 ['dresser','Kommode',54,112,100],
 ['vanity','Waschtisch',56,92,188],
 ['shower','Dusche',90,90,205],
 ['bath','Badewanne',80,172,66],
 ['wc','WC',72,46,86]
]
export const decor=Object.fromEntries(entries.map(([id,label,d,w])=>[id,[label,0,w,d]]))
export const decorHeight=Object.fromEntries(entries.map(([id,,,,h])=>[id,h]))
export const decorGroups={
 Küchenmöbel:['sink','drawer','counter','island','table','diningChair'],
 Wohnen:['sofa','armchair','rugTable','tvBench','sideboard','coat','book','side','green'],
 Schlafen:['bed','singleBed','wardrobe','nightstand','dresser'],
 Bad:['vanity','shower','bath','wc']
}
