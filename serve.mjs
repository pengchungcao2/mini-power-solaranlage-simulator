import {createServer} from 'node:http'
import {readFile} from 'node:fs/promises'
const types=new Map([['index.html','text/html'],['icon.svg','image/svg+xml'],['solar.webmanifest','application/manifest+json'],['sw.js','text/javascript']])
const host='127.0.0.1',port=Number(process.env.PORT||4173)
const site=createServer(async(req,res)=>{
 const path=req.url.split('?')[0],file=path==='/'?'index.html':path.slice(1)
 if(!types.has(file)||!['GET','HEAD'].includes(req.method)){res.writeHead(404);res.end();return}
 try{
 const data=await readFile(new URL('./app/'+file,import.meta.url))
 res.writeHead(200,{'Content-Type':types.get(file)+'; charset=utf-8','Content-Length':data.length,'Cache-Control':'no-cache','X-Content-Type-Options':'nosniff'})
 res.end(req.method==='HEAD'?undefined:data)
 }catch{res.writeHead(404);res.end()}
})
site.listen(port,host,()=>console.log('Mini Power Solaranlage Simulator 2027  http://'+host+':'+site.address().port+'/'))
