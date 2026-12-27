// Workshop coins buy access to the comparison bench only. A model is
// neither a sale item nor an appliance on the player's installation.
export const collection={id:'labCollection',lab:true,name:'Weitere Speicher und Mikrowechselrichter',icon:'BatteryCharging',price:10000,
  kind:'Jackery, CONOW, APsystems und weitere Vergleichsgeräte außerhalb des Sortiments',
  pairs:[
   {name:'Jackery + priwatt',models:['hp2000ultra','avocadoorbitm']},
   {name:'CONOW CBE + Lyra',models:['conowcbe2000pro','conowlyra2500pro']},
   {name:'Indevolt + AC Pro',models:['indevolt3000pro','streamacpro']},
   {name:'Solakon + Maxxicharge',models:['solakonone','maxxicharge5v2']},
   {name:'SolMate + Jackery',models:['solmate3','hp2000ultra']}
  ],
  inverters:[
   {name:'APsystems + Growatt',models:['ez1m','neo800mx'],inv:true},
   {name:'Envertech + Deye',models:['evt800b','sunm80g4'],inv:true}
  ]}
export const hall={id:'labHall',lab:true,name:'Ruhmeshalle',icon:'Trophy',price:10000,
 kind:'Frühere Speichergenerationen von Anker, Zendure und Hoymiles im 3D-Vergleich',
 pairs:[
  {name:'Solarbank 2 Pro + AC',models:['sb2pro','sb2ac']},
  {name:'E1600 + Hyper 2000',models:['sb1','hallhyper2000']},
  {name:'PVHub 1200 + 2000',models:['pvhub1200','pvhub2000']},
  {name:'MS-A2 + Solarbank 2 AC',models:['msa2','sb2ac']}
 ]}
export const labPasses=[collection,hall]
// Either former purchase pays for the complete collection. Keep the
// original receipts, including profiles that bought both separately.
const legacy=['labInverters','labBatteries']
export const labPass=id=>legacy.includes(id)?collection:labPasses.find(p=>p.id===id)
export function labUnlocked(profile,id){
 const pass=labPass(id),owned=profile?.owned
 return !!pass&&Array.isArray(owned)&&(owned.includes(pass.id)||pass===collection&&legacy.some(k=>owned.includes(k)))
}
