// Optional artwork build. These textures are prerendered once, never at runtime.
const { Resvg } = require('@resvg/resvg-js')
const fs = require('fs')
function draw(name,w,h,art,scale=1.6) {
 const svg = '<svg xmlns="http://www.w3.org/2000/svg" width="'+w+'" height="'+h+'" viewBox="0 0 '+w+' '+h+'">'+art+'</svg>'
 const renderer = new Resvg(svg,{fitTo:{mode:'zoom',value:scale},font:{loadSystemFonts:false,fontFiles:['scripts/Fast.ttf','assets/fonts/Heavy.ttf']}})
 fs.writeFileSync('assets/art/'+name+'.png',renderer.render().asPng())
}
const color = (id,cols,vertical=true)=>'<linearGradient id="'+id+'" x2="'+(vertical?0:1)+'" y2="'+(vertical?1:0)+'">'+cols.map((c,i)=>'<stop offset="'+i/(cols.length-1)+'" stop-color="'+c+'"/>').join('')+'</linearGradient>'
const glow='<filter id="glow" x="-60%" y="-60%" width="220%" height="220%"><feGaussianBlur stdDeviation="4"/></filter>'
const spark=(x,y,r=1)=>'<g transform="translate('+x+' '+y+') scale('+r+')" fill="white"><path d="M0 -16 Q1 -1 32 0Q1 1 0 16 Q-1 1 -32 0 Q-1 -1 0 -16Z"/><circle r="4" filter="url(#glow)"/></g>'
const repeat=(n,fn)=>Array.from({length:n},(_,i)=>fn(i)).join('')
const mirror= (w,s)=>s+'<g transform="translate('+w+' 0) scale(-1 1)">'+s+'</g>'
const checks=(x,y,s,rows,cols)=>'<g transform="translate('+x+' '+y+') skewX(-20)">'+repeat(rows,j=>repeat(cols,i=>'<rect x="'+s*i+'" y="'+s*j+'" width="'+s+'" height="'+s+'" fill="'+((i+j)%2?'#00184b':'#fff')+'"/>'))+'</g>'
// The two lines have independent baselines to clear the stacked accents
// over ĐỐ and the dot under Ự, including at the small in-race size.
draw('title',320,170,`
<defs>${glow}${color('w',['#fff','#fff','#d8f6ff','#83d7ff'])}${color('y',['#fff6a5','#ffe635','#ffca00','#ff8600'])}</defs>
<g transform="rotate(-3 160 85)">
${checks(237,31,13,4,6)}<path fill="#073888" d="M25 65 L270 63 L233 129 L12 131 L41 114 L1 110 L67 100Z"/>
<path fill="#17dbff" d="M36 31 H155 L108 79 H7L59 68 H18L72 56 H8L91 48Z"/>
${[['GIẢI ĐỐ',44,76,56,1.12,'w'],['“TRÍ LỰC”',12,138,61,1.04,'y']].map(([word,x,y,f,sx,id])=>`<g transform="translate(${x} ${y}) scale(${sx} 1)" font-family="Exo 2" font-style="italic" font-weight="900" font-size="${f}" letter-spacing="-1" stroke-linejoin="round">
${[[7,12,'#041641'],[3,12,'#051847'],[0,10,'#04236a'],[0,3,id=='y'?'#ff8d00':'#008aff'],[0,0,'url(#'+id+')']].map(([dy,t,c])=>`<text x="0" y="${dy}" stroke="${c}" stroke-width="${t}" fill="${c}">${word}</text>`).join('')}</g>`).join('')}
${spark(88,36,.6)}${spark(197,96,.5)}</g>`,2.5)
const hex='M91 28H909 Q934 28 946 47 L982 108 Q990 123 979 140 L957 170 Q946 185 925 185 H75 Q54 185 43 170 L21 140 Q10 123 18 108 L54 47 Q66 28 91 28Z'
draw('question',1000,210,`
<defs>${glow}${color('rim',['#e3ffff','#03ecff','#027ae8','#2cdcff','#beffff'])}
${color('surface',['#1554bb','#05327d','#082468','#071f5a','#0b429e'])}
${color('glass',['#39caff','#187eff','#0241cc','#116afe'])}
${color('sides',['#3190ff','#00359c','#03c6ff'])}
<pattern id="dot" width="5" height="5" patternUnits="userSpaceOnUse"><circle cx="2" cy="2" r="0.85" fill="#50bfff" opacity=".38"/></pattern></defs>
<path d="${hex}" transform="translate(0 10)" fill="#032280" stroke="#208df9" stroke-width="6"/>
<path d="${hex}" fill="none" stroke="#05ffff" stroke-width="20" filter="url(#glow)"/>
<path d="${hex}" fill="url(#surface)" stroke="url(#rim)" stroke-width="9"/>
<path d="${hex}" fill="url(#dot)" stroke="#007bff" stroke-width="3" transform="translate(5 4) scale(.99 .96)"/>
${mirror(1000,`<path d="M8 100 L46 39 Q55 21 79 21 H292L281 32H87Q68 32 58 47L20 109Z" fill="url(#sides)"/>
<path d="M20 100L55 44 Q63 30 78 30H290" stroke="#c7ffff" stroke-width="4" fill="none"/>
<path d="M32 144L54 172Q60 180 78 180H218" stroke="#87ffff" stroke-width="4" fill="none"/>
<path d="M58 93 L45 116 L58 139 M72 93 L59 116 L72 139 M86 93 L73 116 L86 139" stroke="#26a1ff" stroke-width="6" fill="none" opacity=".73"/>
${repeat(4,i=>'<path d="M'+(282+i*22)+' 22h16l-10 16h-16z" fill="#ffcf16" stroke="#fff170" stroke-width="1"/>')}`)}
<path d="M393 5H607Q621 5 626 15L632 27Q636 34 630 43L620 57Q616 64 606 64H394Q384 64 380 57L370 43Q364 34 368 27 L374 15 Q379 5 393 5Z" fill="#072776" transform="translate(0 5)"/>
<path d="M393 5H607Q621 5 626 15L632 27Q636 34 630 43L620 57Q616 64 606 64H394Q384 64 380 57L370 43Q364 34 368 27 L374 15 Q379 5 393 5Z" fill="url(#glass)" stroke="url(#rim)" stroke-width="4"/>
${spark(163,28)}${spark(949,69,.72)}${spark(800,186,.8)}${spark(423,6,.65)}`)
const colors=[
['#00d5ff','#00faff','#0085fa','#0755ee','#043cac','#071961','#d5ffff'],
['#ff9a00','#ffdc00','#ff9400','#ff7600','#be4500','#6c2203','#fffdb7'],
['#ba4fff','#fc6aff','#9b31ff','#8810f7','#5713bd','#2c096b','#fff1ff']]
colors.forEach(([edge,neon,hi,mid,base,low,white],i)=>{
const face='M54 69H306Q317 69 324 83L339 110Q344 119 341 130L330 160Q326 171 314 171H46Q34 171 30 160L19 130Q16 119 21 110L36 83Q43 69 54 69Z'
draw('gate'+i,360,300,`
<defs>${glow}
${color('plate',[hi,mid,base,low])}
${color('face',[mid,base,base,low])}
${color('medal',[white,edge,mid,base])}
${color('metal',['#def8ff','#7fa5ed','#133578','#3b5797','#0b245a','#051336','#5679ae','#051943'])}
${color('post',['#233773','#96b4ea','#365398','#152250','#1a3a6b','#439ada','#112960'],false)}
${color('light',[low,base,hi,neon,white],false)}
<pattern id="tech" width="4" height="4" patternUnits="userSpaceOnUse"><circle cx="1" cy="1" r=".7" fill="#fff" opacity=".2"/></pattern>
</defs>
${mirror(360,`
<!-- Heavy side rails, colored portal light strips, inner tunnel -->
<path d="M10 286 V124 Q10 107 19 90L43 58Q50 47 65 47H181V164H75Q48 181 48 210V286Z" fill="url(#post)" stroke="${low}" stroke-width="3"/>
<path d="M28 286 L38 244V173H75L62 205V284Z" fill="${low}"/>
<path d="M8 285V139Q8 111 21 88L41 58Q49 43 65 43H181V61H62L25 130V285Z" fill="url(#metal)"/>
<path d="M9 271V131Q9 111 23 89L45 58Q51 48 65 48H181" fill="none" stroke="${neon}" stroke-width="6"/>
<path d="M23 275V198L43 164H75L44 200V285H23Z" fill="url(#light)"/>
<path d="M42 281V209Q42 191 66 173H181" fill="none" stroke="${neon}" stroke-width="21" filter="url(#glow)"/>
<path d="M42 281V209Q42 191 66 173H181" fill="none" stroke="${white}" stroke-width="5"/>
<path d="M4 286V262L15 249H30V282Z" fill="url(#post)"/>
<path d="M15 210V178L10 172V129" fill="none" stroke="${edge}" stroke-width="6"/>
<path d="M23 110L49 62Q54 50 71 50H181V102Z" fill="url(#plate)"/>
<path d="M62 54 H177" stroke="${white}" stroke-width="4"/>
<path d="M58 58 H177" stroke="${neon}" stroke-width="5"/>
<path d="M6 281H56L60 289H3Z" fill="${low}"/><path d="M9 284H53" stroke="${neon}" stroke-width="3"/>
`)}
<path d="${face}" fill="url(#plate)" stroke="${low}" stroke-width="9"/>
<path d="${face}" fill="url(#face)" stroke="${neon}" stroke-width="7"/>
<path d="${face}" fill="url(#tech)" stroke="${white}" stroke-width="2"/>
<path d="M43 82L317 82L325 96 H35 Z" fill="#fff" opacity=".05"/>
<circle cx="180" cy="55" r="47" fill="${low}"/>
<circle cx="180" cy="51" r="47" fill="${neon}" filter="url(#glow)"/>
<circle cx="180" cy="51" r="43" fill="url(#medal)" stroke="${white}" stroke-width="4"/>
<circle cx="180" cy="51" r="39" fill="url(#plate)" stroke="${edge}" stroke-width="3"/>
<path d="M144 48Q144 17 180 14Q215 15 216 48Q179 35 144 48Z" fill="white" opacity=".12"/>
${spark(153,17,.75)}${spark(296,170,.56)}${spark(47,76,.69)}
`)
})
draw('cup',88,88,`<defs>${color('gold',['#ce5b00','#ffbc00','#fff393','#ffdd00','#ffa400','#ea6700'],false)}${color('base',['#3387e5','#0b286d'])}</defs>
<g stroke-linejoin="round" stroke="#af4300" stroke-width="3">
<path d="M27 12 H7Q7 42 34 43 M61 12H81Q81 42 54 43" fill="none" stroke="#ffb400" stroke-width="8"/>
<path d="M37 45H51V56L61 68H27L37 56Z" fill="url(#gold)"/>
<path d="M20 7H68Q69 52 44 53Q19 52 20 7Z" fill="url(#gold)"/>
<rect x="16" y="4" width="56" height="7" rx="3" fill="#ffdd24" stroke="#fff38c" stroke-width="2"/>
<rect x="20" y="66" width="48" height="17" rx="4" fill="url(#base)" stroke="#193676"/>
<rect x="31" y="69" width="26" height="11" rx="2" fill="url(#gold)" stroke="none"/>
<path d="M44 16L48 25L58 26L51 33L53 43L44 38L35 43L37 33L30 26L40 25Z" fill="#f90" stroke="#ffff95" stroke-width="2"/></g>`)
draw('heart',64,60,`<defs>${color('red',['#ff94b3','#ff3260','#ff0038','#be002e'])}</defs>
<path d="M32 55Q4 36 4 20C4 5 21 -1 32 13C43 -1 60 5 60 20Q60 36 32 55Z" stroke="#fc78a9" stroke-width="3" fill="url(#red)"/>
<path d="M11 21Q12 11 21 12" stroke="#ffe9ef" stroke-width="5" stroke-linecap="round" fill="none"/>`)
draw('aura',256,256,'<defs><radialGradient id="a"><stop stop-color="white"/><stop offset=".45" stop-color="white" stop-opacity=".5"/><stop offset="1" stop-color="white" stop-opacity="0"/></radialGradient></defs><circle cx="128" cy="128" r="128" fill="url(#a)"/>',1)
const mark=fs.readFileSync('scripts/brand.svg','utf8').replace(/<svg[^>]+>/,'').replace('</svg>','')
draw('brand',1496,313,'<g transform="translate(-74,-448)">'+mark+'</g>',0.55)
// Rasterize from vector outlines at each density. The narrow variants are
// for small projected sizes, keeping the thin counters open in motion.
for(const width of [96,128,160,192,224,288,352,480,640]) {
  draw('plate'+width,900,210,`<defs>${color('rim',['#b8eeff','#2c61bc','#13245a','#66c8ff'])}</defs>
  <rect x="4" y="4" width="892" height="202" rx="31" fill="white" stroke="url(#rim)" stroke-width="8"/>
  <g transform="translate(36 18) scale(.5535) translate(-74 -448)">${mark}</g>`,width/900)
}
// The compact two-line signature reads from farther away on vertical fabric.
const py=mark.slice(mark.indexOf('<path d="M74'),mark.indexOf('<path id="t"'))
const talents=mark.slice(mark.indexOf('<path id="t"'),mark.indexOf('</g>'))
for(const px of [64,104,168,256]) draw('banner'+px,112,284,`<defs>
${color('silk',['#06389e','#004fee','#1436bd','#0829ad','#0a42e4','#0878ff'])}
${color('ribbon',['#c8e8ff','#fff','#add4ff'])}
${color('fold',['#09295a','#fff','#98b4ff','#fff','#bccfff','#ecffff'],false)}
</defs>
<rect width="112" height="284" fill="url(#silk)"/>
<g opacity=".075">${checks(-4,-5,21,3,9)}</g>
<path d="M0 221L112 140V284H0Z" fill="#006fff"/>
<path d="M0 267Q80 225 112 156V235L57 284H0Z" fill="url(#ribbon)"/>
<path d="M71 284L112 247V260L86 284Z" fill="#67efff"/>
<path d="M89 284L112 264V284Z" fill="#0433a9"/>
<g fill="#fff" fill-rule="evenodd">
<g transform="translate(12 82) scale(.146) translate(-74 -448)">${py}</g>
<g transform="translate(12 134) scale(.097) translate(-662 -572)">${talents}</g>
</g>
<rect width="112" height="284" fill="url(#fold)" opacity=".075"/>
<path d="M3 0V284M109 0V284M0 280H112" fill="none" stroke="#a5ceff" opacity=".6"/>
<path d="M0 3H112" stroke="#63a6ff" stroke-width="6"/>`,px/112)
for(const px of [52,84,128,196]) draw('jersey'+px,270,220,`<defs>
${color('jersey',['#b4c0e1','#f0f3ff','#ffffff','#eff7ff','#d2dff7','#919fb9'])}
${color('side',['#4262a0','#96a6d0','#ffffff','#e5eaff','#bfcdee','#657fa2'],false)}
</defs>
<path d="M30 42L73 5Q134 19 198 5L240 42Q234 102 265 170L243 213Q133 221 26 213L6 170Q38 100 30 42Z" fill="url(#jersey)"/>
<path d="M30 42L73 5Q134 19 198 5L240 42Q234 102 265 170L243 213Q133 221 26 213L6 170Q38 100 30 42Z" fill="url(#side)" opacity=".45"/>
${mirror(270,`<path d="M27 213L13 176L63 196L23 164L42 141Q49 171 100 190L61 184L77 194L57 197L112 210L64 204L75 213Z" fill="#647ca2" opacity=".34"/>
<path d="M22 165L69 198L49 168L87 184L49 153L82 167L30 104Z" fill="#fff" opacity=".71"/>
<path d="M30 42L76 6L119 21L80 13L70 26L43 28Z" fill="#b8cce6"/>
<path d="M38 65L111 49L80 71L50 70Z" fill="#fff"/>`)}
<g fill="#073572" fill-rule="evenodd" transform="translate(45 64) scale(.296) translate(-74 -448)">${py}</g>`,px/270)
