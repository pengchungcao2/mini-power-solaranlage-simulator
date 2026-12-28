// Avoid expanding a large, embedded mesh or texture into an array of
// individual characters. The fallback covers browsers without fromBase64.
export function sceneBytes(encoded){
 if(Uint8Array.fromBase64)return Uint8Array.fromBase64(encoded)
 const text=atob(encoded),out=new Uint8Array(text.length)
 for(let i=0;i<text.length;i++)out[i]=text.charCodeAt(i)
 return out
}
