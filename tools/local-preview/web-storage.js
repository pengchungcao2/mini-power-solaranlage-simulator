// Scope reads as well as writes, including profile, manual slots, lab drafts and UI preferences.
export const id='mp-europa-1004-web-v1'
const localKey=key=>'private-preview/'+id+'/'+key
export const privateStorage={
 getItem:key=>globalThis.localStorage.getItem(localKey(key)),
 setItem:(key,value)=>globalThis.localStorage.setItem(localKey(key),value),
 removeItem:key=>globalThis.localStorage.removeItem(localKey(key))
}
