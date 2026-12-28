import catalog from './lab-home-catalog.js'
import {config} from './rules.js'
import {previewRetrofit} from './retrofit.js'
import {investmentCents} from './economics.js'
import {branchSummary} from './purchase.js'
import {fromGame} from './lab-project.js'
import {createLiveCompare} from './lab-live-compare.js'

// Single-use handoff between the price card and the full comparison. Only
// retain one read-only result per game. Once handed off, the player owns
// both timelines and may change dates and weather without changing a quote.
const pending=new WeakMap()
function preparedQuote(game,offer){
 // Check the whole serializable game and offer before surveying two
 // installations again. A new placement, reading, schedule or payment
 // must invalidate the result. Unserializable snapshots skip this cache.
 let key
 try{key=JSON.stringify([game,offer])}catch{}
 const prior=pending.get(game)
 if(key&&prior?.key===key)return prior
 const next=previewRetrofit(game,offer)
 if(!next)return null
 const source=fromGame(game,config(game),catalog)
 const upgrade={kind:offer.kind==='ac'&&offer.pack?'pack':offer.kind,cents:offer.cents,initial:investmentCents(game),
  proposed:fromGame(next,config(next),catalog)}
 if(offer.branchVersion)upgrade.branches=branchSummary(game.dev,offer)
 const live=createLiveCompare(source,catalog,game,false,upgrade)
 const entry={key,source,live,summary:live.returnYear}
 if(key)pending.set(game,entry)
 return entry
}

// Read the policy actually used for these numbers, including restored defaults.
export function quoteFigures(game,offer){
 const entry=preparedQuote(game,offer)
 if(!entry?.summary)return null
 const storage=entry.live.lanes.some(l=>l.capacity>0)
 return {...entry.summary,days:entry.live.days,storage,paused:entry.source.storageMode==='direct',
  reserve:storage&&game.settings?.mode==='backup'?entry.source.reserve:null}
}
export function quoteTest(game,offer,open=false){
 const entry=preparedQuote(game,offer)
 if(!entry)return null
 if(!open)return entry.summary
 pending.delete(game)
 return {source:entry.source,live:entry.live}
}
