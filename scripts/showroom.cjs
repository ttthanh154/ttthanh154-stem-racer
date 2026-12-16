// Rebuild the home scene from the project root with node scripts/showroom.cjs.
// Only the nonmoving set is baked. The vehicle and light effects run in C++.
const fs = require('fs')
const {Resvg} = require('@resvg/resvg-js')
const repeat=(n,fn)=>Array.from({length:n},(_,i)=>fn(i)).join('')
let seed=292831
const random=()=>((seed=Math.imul(1664525,seed)+1013904223>>>0)/4294967296)
const pick=a=>a[Math.floor(random()*a.length)]
const rect=(x,y,w,h,c,a=1)=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" fill="'+c+'" opacity="'+a+'"/>'
const path=(d,c,a=1)=>'<path d="'+d+'" fill="'+c+'" opacity="'+a+'"/>'
const line=(d,c,w,a=1)=>'<path d="'+d+'" fill="none" stroke="'+c+'" stroke-width="'+w+'" opacity="'+a+'"/>'
const ring=(x,y,rx,ry,c,a=1)=>'<ellipse cx="'+x+'" cy="'+y+'" rx="'+rx+'" ry="'+ry+'" fill="'+c+'" opacity="'+a+'"/>'
let defs=''
function grad(name,stops,axis='down'){
 const tag=axis==='radial'?'radialGradient':'linearGradient'
 defs+='<'+tag+' id="'+name+'" '+(axis==='right'?'x2="1" y2="0"':axis==='down'?'x2="0" y2="1"':'')+'>'+
   stops.map(([offset,c,a])=>'<stop offset="'+offset+'" stop-color="'+c+'" stop-opacity="'+(a??1)+'"/>').join('')+'</'+tag+'>'
 return 'url(#'+name+')'
}
const halo=(name,c)=>grad(name,[[0,c],[.29,c,.55],[.67,c,.16],[1,c,0]],'radial')
const ice=halo('ice','#37edff'),blue=halo('blue','#008bff'),lilac=halo('lilac','#8634ff')
const flare=(x,y,r,c)=>ring(x,y,2.6*r,r,c,.92)+ring(x,y,2*r,1.35,'#ffffff',.9)+ring(x,y,2.5,2.5,'#ffffff')
let art=rect(0,0,1600,900,grad('sky',[[0,'#04092d'],[.27,'#0c2983'],[.53,'#1f86f5'],[.69,'#6a36de'],[1,'#000b2a']]))
art+=ring(1190,425,661,465,blue,.92)+ring(1512,447,529,364,lilac,.95)
art+=ring(966,514,662,416,ice,.96)
art+=repeat(175,()=>ring(460+random()*1140,random()*430,.5+random(),.5+random(),'#c8efff',random()*.8))
art+=repeat(14,()=> {
 const x=400+random()*1320,y=110+random()*323
 return line('M'+x+' '+y+'l-200 31','#84faff',.5+random(),random()*.16)
})
// Layered towers, sky bridges, luminous windows and rooftop beacons.
for(let layer=0;layer<3;layer++) {
 let x=330
 while(x<1600) {
   const w=Math.round((22+random()*47)*(1+.21*layer))
   const tall=Math.abs(x-1080)/520
   const y=525-Math.round((57+random()*144+tall*random()*191)*(1-layer*.17))
   const b=x+w,base=['#193d9a','#102472','#07184e'][layer]
   const tint=pick(['#3acaff','#7586ff','#48fdff','#bc98ff','#64baff'])
   let tower=rect(x,y,w,575-y,base)+rect(x,y,w*.31,575-y,'#388dff',.23)+rect(x,y,w,3,tint,.67)
   tower+=rect(x+w*.32,y,w*.047,575-y,tint,.52)
   if(random()>.55) {
      tower+=rect(x+w*.16,y-10,w*.67,10,base)+rect(x+w*.4,y-27,w*.27,17,base)
      tower+=rect(x+w*.54,y-56,2,42,tint,.7)+ring(x+w*.54,y-57,1.7,1.7,'#ffe7cb')
   }
   if(random()>.7) tower+=rect(x+w*.78,y+5,3,(538-y)*.63,tint,.94)+rect(x+w*.86,y+5,1,(538-y)*.63,tint,.84)
   for(let j=y+9;j<555;j+=9){
      for(let i=x+5;i<b-4;i+=8) if(random()>.36) tower+=rect(i,j,4,2,random()>.91?'#ffdbb3':tint,.18+.7*random())
   }
   art+='<g opacity="'+(.3+.29*layer)+'">'+tower+'</g>'
   x=b+2+Math.round(random()*12)
 }
}
art+=ring(1110,533,813,149,blue)+ring(1485,518,427,198,lilac,.86)
// Two banked skyway segments. The cyan and violet strips meet behind the car.
for(const [d,c,c2] of [['M350 294 Q720 506 1100 525','#27ebff','#08a6ff'],['M1660 336 Q1465 469 1120 522','#f18aff','#8035ff']]) {
 for(const [dy,col,w,alpha] of [[44,'#060f36',54,1],[27,'#233e93',35,.86],[10,'#b8f1ff',3,1],[13,c2,8,.97],[11,c,3,1],[38,c2,4,.93],[50,'#526fe0',3,.6],[63,c,2,.86]]) {
   art+='<g transform="translate(0,'+dy+')">'+line(d,col,w,alpha)+'</g>'
 }
}
art+=rect(0,525,1600,52,'#071a49')+rect(0,524,1600,3,'#8cceff')
art+=rect(0,533,1600,5,'#0456ed')+rect(0,544,1600,1,'#3c88ff')
for(let i=0;i<22;i++)art+=rect(i*77,553,65,6,i%5?'#3281fc':'#cbf7ff',.87)
// Pit floor. Perspective seams, reflections and a luminous edge.
art+=rect(0,567,1600,333,grad('floor',[[0,'#1551a4'],[.2,'#172573'],[.69,'#081139'],[1,'#040825']]))
art+=ring(1130,604,800,107,blue,.74)+ring(1524,635,381,230,lilac,.53)
for(let i=-16;i<=14;i++){
 const x=1100+i*66
 art+=line('M'+x+' 567 L'+(1100+i*292)+' 903','#4b8bea',2,.36)
 if(i%3===2)art+=line('M'+x+' 567 L'+(1100+i*292)+' 903','#7adcff',6,.44)
}
for(const y of [577,601,645,734,888])art+=rect(0,y,1600,1.5,'#4898ec',.31)
art+=ring(1100,737,558,167,blue,.62)+ring(1097,811,407,92,ice,.23)
for(const [x,y] of [[699,493],[1541,437],[1379,520],[848,530]]) art+=flare(x,y,33,ice)
// The turntable has a polished deck, a bevel, a recessed band and illuminated skirt.
const metal=grad('metal',[[0,'#18397e'],[.12,'#376cbc'],[.18,'#0a275a'],[.38,'#194480'],[.63,'#0b1e4b'],[.84,'#422785'],[1,'#190e43']],'right')
const rim=grad('rim',[[0,'#11beff'],[.3,'#94ffff'],[.67,'#18d9ff'],[1,'#ca85ff']],'right')
const deck=grad('deck',[[0,'#318eff'],[.27,'#2250a7'],[.65,'#0c2863'],[1,'#163886']])
const ellipse=(dy,r,c)=>ring(1100,680+dy,r,r*.283,c)
art+=ellipse(39,440,'#040b2a')+ellipse(33,441,metal)+ellipse(28,442,rim)+ellipse(24,442,'#070e2e')+ellipse(13,442,metal)
art+=ellipse(6,440,'#030b28')+ellipse(1,440,'#1990fb')+ellipse(-1,440,rim)+ellipse(-4,438,'#081341')+ellipse(-5,427,metal)
art+=ellipse(-5,405,'#06143c')+ellipse(-5,402,rim)+ellipse(-5,392,'#094ab6')+ellipse(-5,386,'#83f7ff')+ellipse(-5,383,deck)
art+=ring(1090,656,425,126,ice,.58)
for(let i=0;i<132;i++) {
 const t=i*Math.PI/66, x=Math.cos(t),y=.283*Math.sin(t)
 const at=r=>(1100+x*r)+' '+(675+y*r)
 art+=line('M'+at(i%3?413:407)+' L'+at(425),i%3?'#49c9ff':'#ddffff',i%3?2:4,.89)
}
for(const x of [765,1000,1366]){
 const y=675+Math.sqrt(1-((x-1100)/400)**2)*112
 art+=flare(x,y,23,ice)
}
// A dark diagonal fade keeps the menu readable, even on small laptops.
art+=rect(0,0,1600,900,grad('shade',[[0,'#030822'],[.19,'#051134',.99],[.32,'#061547',.95],[.44,'#031449',.53],[.57,'#021442',0],[1,'#0a1557',0]],'right'))
art+=ring(379,264,540,413,blue,.28)
for(let i=0;i<6;i++){
 const x=150+i*106
 art+=path('M'+x+' 0h55l-490 900h-55Z','#356dff',.042)
 art+=line('M'+(x+64)+' 0l-490 900','#507bda',2,.13)
}
art+=path('M0 0H543L0 708Z','#0d1956',.26)
art+=rect(0,0,1600,900,grad('vignette',[[0,'#01051d',.42],[.23,'#02092c',0],[.78,'#02092c',0],[1,'#02071e',.56]]))
const svg='<svg xmlns="http://www.w3.org/2000/svg" width="1600" height="900" viewBox="0 0 1600 900"><defs>'+defs+'</defs>'+art+'</svg>'
function save(name,svg,width) {
  const pic=new Resvg(svg,{fitTo:{mode:'width',value:width}})
  fs.writeFileSync('assets/art/'+name+'.png',pic.render().asPng())
}
save('showroom',svg,1920)
save('brandLight',fs.readFileSync('scripts/brand.svg','utf8').replace('#073572','#f6fdff'),720)
