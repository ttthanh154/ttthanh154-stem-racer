// Night arena and foil title lettering. Build with node scripts/podium.cjs.
// Moving flags, lighting, sparks and kart are rendered independently in C++.
const { Resvg }=require('@resvg/resvg-js')
const fs=require('fs')
function render(name,w,h,art,zoom=1) {
 const svg='<svg xmlns="http://www.w3.org/2000/svg" width="'+w+'" height="'+h+'" viewBox="0 0 '+w+' '+h+'">'+art+'</svg>'
 const pic=new Resvg(svg,{fitTo:{mode:'zoom',value:zoom},font:{loadSystemFonts:false,fontFiles:['scripts/Fast.ttf','assets/fonts/Heavy.ttf']}})
 fs.writeFileSync('assets/art/'+name+'.png',pic.render().asPng())
}
let seed=383
const rnd=()=>((seed=Math.imul(1664525,seed)+1013904223>>>0)/4294967296)
const pick=a=>a[Math.floor(rnd()*a.length)]
const rep=(n,f)=>Array.from({length:n},(_,i)=>f(i)).join('')
const rect=(x,y,w,h,c,a=1)=>'<rect x="'+x+'" y="'+y+'" width="'+w+'" height="'+h+'" fill="'+c+'" opacity="'+a+'"/>'
const ellipse=(x,y,w,h,c,a=1)=>'<ellipse cx="'+x+'" cy="'+y+'" rx="'+w+'" ry="'+h+'" fill="'+c+'" opacity="'+a+'"/>'
const line=(d,c,w,a=1)=>'<path d="'+d+'" fill="none" stroke="'+c+'" opacity="'+a+'" stroke-width="'+w+'"/>'
const path=(d,c,a=1)=>'<path d="'+d+'" fill="'+c+'" opacity="'+a+'"/>'
const gradient=(id,colors,way='y')=>{
 let tag=way==='r'?'radialGradient':'linearGradient'
 return '<'+tag+' id="'+id+'" '+(way==='y'?'x2="0" y2="1"':way==='x'?'x2="1" y2="0"':'')+'>'+
 colors.map((c,i)=>'<stop offset="'+i/(colors.length-1)+'" stop-color="'+c[0]+'" stop-opacity="'+(c[1]??1)+'"/>').join('')+'</'+tag+'>'
}
const grad=(id,list,axis)=>gradient(id,list.map(c=>[c]),axis)
const glow=(id,c)=>gradient(id,[[c],[c,.52],[c,.12],[c,0]],'r')
const u=n=>'url(#'+n+')'
for(const [name,value] of [['champion','VÔ ĐỊCH'],['complete','VỀ ĐÍCH']]){
 const defs=gradient('foil',[['#fffaca'],['#fff790'],['#ffda34'],['#ff9b00'],['#ffcf09']])
 const letters=(y,w,c)=>'<text x="0" y="'+(132+y)+'" fill="'+c+'" stroke="'+c+'" stroke-width="'+w+'" >'+value+'</text>'
 render(name,760,234,'<defs>'+defs+'</defs><g transform="translate(382 39) skewX(-10) scale(1.10 1)" text-anchor="middle" font-family="Nunito" font-size="144" font-weight="1000" letter-spacing="-2" stroke-linejoin="round">'+
  letters(12,24,'#031137')+letters(4,23,'#1273e9')+letters(2,18,'#071e53')+letters(8,6,'#a4400b')+
  letters(4,6,'#ed6600')+letters(0,5,'#ffef6c')+letters(0,1,u('foil'))+'</g>',1.6)
}
const defs=[
 grad('sky',['#030727','#101664','#1542b8','#029cf4','#56ceff']),
 grad('deck',['#092c7a','#1457a4','#08235d','#050e37','#020a23']),
 grad('deckEdge',['#00072b','#143484','#030e35','#12336b','#03082e'],'x'),
 grad('pod',['#011c46','#0b46b0','#153e82','#041a56','#092562','#02082d'],'x'),
 grad('gold',['#b45907','#ffdc48','#fffbc6','#ffbc14','#fff3a2','#f6960c','#ffdb34'],'x'),
 glow('blue','#138bff'),glow('ice','#66fbff'),glow('violet','#b45cff'),glow('sun','#ffb832'),glow('spark','#ffffff')
].join('')
let s=rect(0,0,1600,570,u('sky'))
s+=ellipse(1320,314,635,452,u('violet'),.54)+ellipse(620,402,733,372,u('blue'))
s+=ellipse(856,425,690,406,u('ice'),.78)
s+=rep(420,()=>ellipse(rnd()*1600,rnd()*380,.45+rnd()*1.2,.62+rnd(),pick(['#b8dbff','#fabdff','#ffffff']),rnd()*.84))
const bowl=(x,d)=>d-126*Math.pow((x-800)/800,2)
for(let layer=0;layer<2;layer++) {
 const y=421+layer*68
 const curve=(h)=>'M-10 '+(y-126+h)+' Q800 '+(y+126+h)+' 1610 '+(y-126+h)
 s+=line(curve(0),'#071440',86)+line(curve(-38),'#46d4ff',5)+line(curve(-37),'#ffffff',1)
 s+=rep(90,i=>line('M'+i*18+' '+bowl(i*18,y-35)+' v68','#3a57a8',2,.35))
 s+=rep(5,row=>rep(264,i=>{
   let x=i*6.1+rnd()*5,h=bowl(x,y-26+row*10)+rnd()*6
   const col=pick(['#4dafff','#69e7ff','#af81ff','#ffc96f','#27d7ff','#ebfbff','#3277ae'])
   return ellipse(x,h,2.9,4.1,col,.18+rnd()*.64)+ellipse(x,h-4,2,2,'#bbd8ff',.35)
 }))
 s+=rep(90,()=>{let x=rnd()*1600,h=bowl(x,y-29+rnd()*35)
  return ellipse(x,h,20,16,u('blue'))+ellipse(x,h,8,8,u('spark'),.64)+ellipse(x,h,1.4,1.5,'white')})
 s+=line(curve(23),'#082265',16)+line(curve(17),'#0ba4ff',2)+line(curve(29),'#ffffff',1)
 s+=rep(98,i=>rect(i*17,bowl(i*17,y+23),12,3,pick(['#45beff','#fffcd6','#f5c852']),.64))
}
for(let flip of [0,1]){
 const group0=flip?'<g transform="translate(1600 0) scale(-1 1)">':'<g>'
 s+=group0
 // Three banks of high-output stadium lights on the curved outer roof.
 for(let i=0;i<3;i++){
  let x=i*164-10,y=bowl(x,366)
  s+='<g transform="translate('+x+' '+y+') rotate('+(14-3*i)+')">'+rect(-10,-14,150,39,'#031535')+rect(-10,-14,150,3,'#9cefff')
  s+=rep(10,k=>rep(2,j=>rect(k*14,-7+12*j,10,8,'#fcffff')+ellipse(k*14+5,-3+12*j,25,24,u('ice'),.7)))
  s+=ellipse(62,2,190,104,u('blue'),.65)+ellipse(62,2,141,53,u('spark'),.75)+ellipse(62,2,130,3,'#dcffff',.76)+'</g>'
 }
 s+=ellipse(72,385,300,280,u(flip?'violet':'blue'),.78)
 s+='</g>'
}
s+=rect(0,523,1600,377,u('deck'))
s+=ellipse(800,533,1022,90,u('blue'))+ellipse(817,655,918,275,u('ice'),.24)
for(let i=-13;i<=13;i++) s+=line('M'+(800+i*47)+' 524 L'+(800+i*214)+' 915','#3f89d5',1.2,.35)
for(let i=0;i<10;i++) s+=rect(0,534+i*i*4.34,1600,1.1,'#5899fc',.22)
for(let i=0;i<4;i++){
 let x=[142,718,1130,1458][i]
 s+=ellipse(x,542,140,145,u('blue'),.8)+ellipse(x,549,62,166,u('ice'),.71)+ellipse(x,540,82,3,'#beffff')
}
// Machined platform with polished top, radiating etched segments and deep golden bevel.
s+=ellipse(808,679,721,117,u('deckEdge'))+ellipse(808,660,721,114,u('gold'))+ellipse(808,657,721,113,'#031d49')
s+=ellipse(808,635,721,112,'#006cff')+ellipse(808,631,721,112,'#69efff')+ellipse(808,628,721,112,u('deck'))
s+=ellipse(784,584,706,114,u('ice'),.3)
for(let i=0;i<175;i++){
 let a=i*Math.PI*2/175
 s+=line('M'+(808+710*Math.cos(a))+' '+(628+109*Math.sin(a))+' l'+(-23*Math.cos(a))+' '+(-5*Math.sin(a)),i%5?'#3a81f5':'white',i%5?2:4,.9)
}
s+=ellipse(1080,604,419,100,u('blue'),.59)
s+=ellipse(501,641,301,79,u('gold'))+ellipse(501,636,301,78,u('pod'))
s+=rect(200,549,602,85,u('pod'))+ellipse(501,553,301,40,u('gold'))+ellipse(501,547,301,40,'#021544')
s+=ellipse(501,542,301,40,u('gold'))+ellipse(501,542,289,36,'#112969')
s+=ellipse(501,533,289,50,u('sun'),.88)+ellipse(501,543,180,24,u('sun'))
s+=ellipse(505,715,328,16,u('sun'),.65)+ellipse(1085,756,320,43,u('blue'))
s+=rect(0,745,1600,155,u("fade"))
render('podium',1600,900,'<defs>'+defs+gradient('fade',[['#000928',0],['#000928',.72],['#01071f',.92]])+'</defs>'+s)
for(const [name,value] of [['three','3'],['two','2'],['one','1'],['launch','XUẤT PHÁT!']]){
 const digit=name!=='launch',w=digit?292:888
 const defs=grad('chrome',digit?['#fff','#fff','#fff9bb','#ffd23b','#ff9e02']:['#fff','#eaffff','#7effd4','#0affac'])
 const letters=(y,t,c)=>'<text x="0" y="'+y+'" fill="'+c+'" stroke="'+c+'" stroke-width="'+t+'">'+value+'</text>'
 render(name,w,digit?318:210,'<defs>'+defs+'</defs><g transform="translate('+(w/2-12)+' '+(digit?246:148)+') skewX(-9)" text-anchor="middle" font-family="Nunito" font-size="'+(digit?289:118)+'" font-weight="1000" letter-spacing="-2" stroke-linejoin="round">'+letters(15,30,'#020f37')+letters(2,31,'#16ecff')+letters(2,24,'#031f59')+letters(9,6,digit?'#cb4c00':'#027a91')+letters(0,5,'#fffff6')+letters(0,2,u('chrome'))+'</g>',1.45)
}
