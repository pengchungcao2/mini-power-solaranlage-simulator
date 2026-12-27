import {Settings} from 'lucide'

// Keep the clock check independent of the settings UI and its renderer.
export const settingsOpen=()=>globalThis.document?.getElementById?.('mp-settings')?.open===true

const svg=([tag,attrs,children=[]])=>'<'+tag+' '+Object.entries(attrs).map(([k,v])=>k+'="'+v+'"').join(' ')+'>'+children.map(svg).join('')+'</'+tag+'>'
export const settingsIcon=icon=>svg(icon).replace('<svg ','<svg aria-hidden="true" ')
const gear=settingsIcon(Settings)
export function settingsButton(label=false){
 return '<button type="button" class="bt mp-options'+(label?'':' round')+'" data-settings-open aria-haspopup="dialog" aria-keyshortcuts="F10" aria-label="Einstellungen" title="Einstellungen · F10">'+gear+(label?'<span>Einstellungen</span>':'')+'</button>'
}
