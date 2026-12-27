const meter=group(unit.frame)
 if(items.some(item=>item.meter)){
  // Closed meter body, display and indicator; the third carton carries the same order item.
  soft(meter,0,0,0,.088,.104,.049,0xdbe4df)
  box(meter,0,.018,.025,.067,.034,.004,0x0d2937)
  const screen=print(160,64,(ctx,w,h)=>{
   ctx.fillStyle='#153040';ctx.fillRect(0,0,w,h);ctx.fillStyle='#88ffdb'
   ctx.font='bold 36px Arial';ctx.textAlign='center'
   ctx.fillText(order.receipt.meterLan?'LAN':['solix','solix4'].includes(d.id)?'GEN 2':'FUNK',w/2,43)
  })
  box(meter,0,.018,.028,.059,.025,.002,screen)
  box(meter,-.028,-.017,.026,.008,.008,.003,0x0ab59f)
  for(let i=0;i<5;i++)box(meter,-.006+i*.007,-.021,.025,.003,.012,.002,iron)
  pack(meter)
 }
