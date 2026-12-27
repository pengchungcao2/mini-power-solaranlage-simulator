import sites from './weather-sites.json' with {type:'json'}
import {CITIES} from './energy.js'

// These are the requested city coordinates, not the coordinates of the
// separate DWD stations used for the historical German benchmarks.
const locations=new Map(sites.map(site=>[site.id,site]))
const presets=sites.slice(0,27)
const regions=sites.filter(site=>site.bounds?.length===4)
const german=presets.slice(0,10)
const european=presets.filter(s=>s.rank>0).sort((a,b)=>a.rank-b.rank)
export const weatherSite=id=>locations.get(id)??sites[0]
export const siteCoordinates=({lat,lon})=>Math.abs(lat).toFixed(4)+'° '+(lat<0?'S':'N')+' · '+Math.abs(lon).toFixed(4)+'° '+(lon<0?'W':'E')
export const powerSource='NASA POWER 2021–2025'
export function weatherSource({city,weather='normal'},dated=true){
 const station=CITIES.find(s=>s.id===city)?.dwd
 if(station&&/^dwd\d{4}$/.test(weather))return 'DWD '+weather.slice(3)
 return station&&(!dated||weather!=='normal')?'DWD 2005–2024':powerSource
}

export function siteSelect(id,attribute){
 const current=weatherSite(id)
 let selected=false
 const group=(title,list)=>'<optgroup label="'+title+'">'+list.map(row=>{
  const active=!selected&&row===current
  if(active)selected=true
  return '<option value="'+row.id+'"'+(active?' selected':'')+'>'+row.name+'</option>'
 }).join('')+'</optgroup>'
 // A German city listed twice always resolves to one stable saved ID.
 return '<select aria-label="Standort" data-weather-select '+attribute+'>'+
  group('Deutschland',german)+group('Europa',european)+
  (selected?'':'<option data-grid selected value="'+current.id+'">'+current.name+'</option>')+'</select>'
}

export function nearestSite(lat,lon){
 if(!Number.isFinite(lat)||Math.abs(lat)>90||!Number.isFinite(lon)||Math.abs(lon)>180)return null
 const rad=Math.PI/180
 function measure(site){
  const h=Math.sin((site.lat-lat)*rad/2)**2+Math.cos(lat*rad)*Math.cos(site.lat*rad)*Math.sin((site.lon-lon)*rad/2)**2
  const km=12742.0176*Math.asin(Math.sqrt(Math.min(1,h)))
  return {site,km,lat,lon}
 }
 let best=null
 for(const site of presets){
  const point=measure(site)
  if(!best||point.km<best.km)best=point
 }
 if(best.km<=5)return best
 if(lat<34||lat>71||lon< -11||lon>35){
  // The outermost EU regions have separate, closed coverage boxes.
  const region=regions.find(({bounds:[south,north,west,east]})=>
   lat>=south&&lat<=north&&lon>=west&&lon<=east)
  return region?measure(region):null
 }
 // 46 × 37 one-degree cells, row-major from the northwest. Interior
 // boundaries belong to the east/south cell. Include both outer edges.
 const column=Math.min(45,Math.floor(lon)+11)
 const row=Math.min(36,71-Math.ceil(lat))
 const grid=locations.get('eu'+String(46*row+column+1).padStart(4,'0'))
 return grid?measure(grid):null
}

// A save carries the matched ID only. Exact input coordinates stay in
// memory for this editor session and never enter exports or storage.
const matches=new WeakMap()
const matchOf=p=>matches.get(p)?.site.id===p.city?matches.get(p):null
export function keepSiteMatch(before,after){
 const match=matchOf(before)
 if(match&&match.site.id===after.city)matches.set(after,match)
 return after
}
const distance=km=>km.toLocaleString('de-DE',{minimumFractionDigits:1,maximumFractionDigits:1})+' km'
export function siteDetails(p,planning=false){
 const match=matchOf(p)
 return '<span translate="no">'+siteCoordinates(weatherSite(p.city))+(match?' · '+distance(match.km):'')+'</span>'+
  '<b translate="no">'+(planning?powerSource:weatherSource(p))+'</b>'
}
export function sitePicker(p,planning=false){
 return '<button type="button" class="site-match" data-site-open aria-haspopup="dialog" title="Koordinaten">'+
  '<svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" aria-hidden="true">'+
  '<path d="M12 1V6M12 18v5M1 12H6M18 12H23"/><circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="2"/></svg>'+
  '<span>Koordinaten</span><span data-site-details>'+siteDetails(p,planning)+'</span></button>'
}
function decimal(text){
 const raw=text.trim().replace('−','-').replace(',','.')
 return /^[+-]?(?:\d+(?:\.\d*)?|\.\d+)$/.test(raw)?Number(raw):NaN
}
export function wireSites(root,project){
 let applying=false
 root.addEventListener('change',e=>{
  if(!applying&&e.target.hasAttribute('data-weather-select')){
   matches.delete(project())
   e.target.querySelector('option[data-grid]:not(:checked)')?.remove()
  }
 },true)
 root.addEventListener('click',event=>{
  const open=event.target.closest?.('[data-site-open]')
  if(!open)return
  const select=root.querySelector('[data-weather-select]'),p=project()
  if(!select||!p)return
  const prior=matchOf(p),site=weatherSite(p.city)
  const dialog=document.createElement('dialog')
  dialog.className='weather-match'
  dialog.setAttribute('aria-labelledby','weather-match-title')
  const field=(title,key)=>'<label>'+title+'<input type="text" autocomplete="off" spellcheck="false" maxlength="24" data-point="'+key+
   '" value="'+(prior?.[key]??site[key])+'"></label>'
  dialog.innerHTML='<h2 id="weather-match-title">Koordinaten</h2><p>West und Süd mit Minuszeichen.</p>'+
   '<div class="point-fields">'+field('Breitengrad','lat')+field('Längengrad','lon')+'</div>'+
   '<div class="point-note" aria-live="polite"><div data-point="match"><span>Wetterreferenz</span>'+
   '<strong data-point="name"></strong><span>Entfernung</span> <b data-point="distance" translate="no"></b>'+
   '<span data-point="position" translate="no"></span></div>'+
   '<span data-point="outside" hidden>Für diesen Ort fehlen Wetterdaten. Bitte wähle eine Stadt.</span>'+
   '<span data-point="bad" hidden>Bitte Breite von −90 bis 90 und Länge von −180 bis 180 eingeben.</span></div>'+
   '<p>Bis 5 km gilt der Stadtwert, sonst der regionale Wetterwert.</p>'+
   '<p translate="no">'+powerSource+'</p><div class="point-actions"><button type="button" data-point="cancel">Abbrechen</button>'+
   '<button type="button" data-point="apply">Standort übernehmen</button></div>'
  const get=key=>dialog.querySelector('[data-point="'+key+'"]')
  const latitude=get('lat'),longitude=get('lon'),apply=get('apply')
  function update(){
   const lat=decimal(latitude.value),lon=decimal(longitude.value)
   const valid=Math.abs(lat)<=90&&Math.abs(lon)<=180
   const match=nearestSite(lat,lon)
   apply.disabled=get('match').hidden=!match
   get('bad').hidden=valid
   get('outside').hidden=!valid||!!match
   if(match){
    get('name').textContent=match.site.name
    get('distance').textContent=distance(match.km)
    get('position').textContent=siteCoordinates(match.site)
   }
   return match
  }
  function save(){
   const match=update()
   if(!match||!select.isConnected)return
   dialog.close()
   applying=true
   try{
    matches.set(p,match)
    select.querySelector('option[data-grid]')?.remove()
    if(!presets.includes(match.site)){
     const option=new Option(match.site.name,match.site.id)
     option.dataset.grid=''
     select.add(option)
    }
    select.value=match.site.id
    select.dispatchEvent(new Event('change',{bubbles:true}))
   }finally{applying=false}
   root.querySelector('[data-site-open]')?.focus({preventScroll:true})
  }
  dialog.addEventListener('input',update)
  dialog.addEventListener('keydown',e=>{
   e.stopPropagation()
   if(e.key==='Enter'&&e.target.tagName==='INPUT'){e.preventDefault();save()}
  })
  dialog.addEventListener('close',()=>dialog.remove(),{once:true})
  get('cancel').onclick=()=>dialog.close()
  apply.onclick=save
  update()
  // Keep the dialog in the active modal lab. The planner is not modal.
  ;(root.matches('dialog')?root:document.body).append(dialog)
  dialog.showModal()
  latitude.select()
 })
}
