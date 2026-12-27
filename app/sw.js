// The complete game is a single HTML file. Keep only the most recent successful response.
const storageName='solarwerk:'+self.registration.scope
const home=new URL('./index.html',self.registration.scope).href
const files=['./index.html','./solar.webmanifest','./icon.svg'].map(s=>new URL(s,self.registration.scope).href)
self.addEventListener('install',event=>event.waitUntil(caches.open(storageName).then(cache=>cache.addAll(files)).then(()=>self.skipWaiting())))
self.addEventListener('activate',event=>event.waitUntil(self.clients.claim()))
self.addEventListener('fetch',event=>{
 const req=event.request,u=new URL(req.url)
 if(req.method!=='GET'||u.origin!==location.origin)return
 const key=u.href===self.registration.scope?home:u.href
 if(!files.includes(key))return
 event.respondWith((async()=>{
  const cache=await caches.open(storageName)
  try{
   const fresh=await fetch(req)
   if(fresh.ok&&fresh.type==='basic'){try{await cache.put(key,fresh.clone())}catch{}}
   return fresh
  }catch{return (await cache.match(key))||Response.error()}
 })())
})