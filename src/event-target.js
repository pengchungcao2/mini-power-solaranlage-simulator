// Some taps target the text inside a label. Dismissing a view can
// also leave an event without a target that supports closest().
export function eventControl(event,selector){
 const node=event.target
 const el=node?.nodeType===3?node.parentElement:node
 return el?.closest?.(selector)??null
}
