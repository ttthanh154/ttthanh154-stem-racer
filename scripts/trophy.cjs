// Render with node scripts/trophy.cjs from the project root.
// Gold shell, pressed metal emblem and carbon plinth share the stadium lights.
const {Resvg} = require('@resvg/resvg-js')
const fs = require('fs')
const many = (n, fn) => Array.from({length:n}, (_,i) => fn(i)).join('')
const mirror = body => body+'<g transform="translate(720) scale(-1 1)">'+body+'</g>'
const gradient = (id, stops, x2=1, y2=0) =>
  '<linearGradient id="'+id+'" x2="'+x2+'" y2="'+y2+'">'+stops.split(' ').map(s=>{
    const [x,color]=s.split(':')
    return '<stop offset="'+x+'%" stop-color="#'+color+'"/>'
  }).join('')+'</linearGradient>'
const path = (d,c,more='')=>'<path d="'+d+'" fill="'+c+'" '+more+'/>'
const stroke = (d,c,w,attrs='')=>path(d,'none','stroke="'+c+'" stroke-width="'+w+'" '+attrs)
const ring = (r,c)=>'<circle cx="360" cy="265" r="'+r+'" fill="'+c+'"/>'
const body='M139 61L581 61Q576 209 553 298Q519 433 406 483H314Q201 433 167 298Q144 209 139 61Z'
const defs=`
<defs>
${gradient('cup','0:fff7b3 2:ffc024 5:9f3303 8:e67b00 15:ffce0a 22:ffea66 32:fffed6 36:ffea6f 49:ffb307 62:ffcf1e 76:e36b03 86:9c3903 92:da6600 97:ffc81a 100:fff9b0')}
${gradient('metal','0:ffde42 3:fff5a7 6:b94b00 12:ffb500 20:fff792 24:ffffff 29:fff7ae 31:ffdc51 40:ffd329 55:e07a02 65:ffdf40 72:fff27f 80:ffb209 88:ba4200 94:ff9603 99:ffe94c 100:fffcca')}
${gradient('rim','0:fffcbe 12:fff896 29:ffe11c 53:ffad02 60:f57f00 85:d96200 100:8c2500',0,1)}
${gradient('inside','0:fff49e 4:ffa200 14:b34800 40:a63800 56:e37601 77:ffca25 85:ffc709 93:f79509 100:7e3102')}
${gradient('shadow','0:ffd800 30:f27d06 68:b23c02 77:692105 85:a44103 100:ffbf02',0,1)}
${gradient('handle','0:fff6a3 11:fffacb 17:ffbe02 34:cb5301 44:fff277 52:fffeb6 62:ffa500 73:ffb800 84:f28201 100:932600',0,1)}
${gradient('grip','0:fffcea 10:ffe345 18:e86301 40:ffcf17 60:ffc600 75:e37900 89:7a1800 100:ffcf00',1,.1)}
${gradient('bevel','0:ffb816 12:ffffff 30:fff5b8 43:fff578 54:ffcf1d 57:f89e00 74:ce5901 87:a33800 100:ffbc01',.27,1)}
${gradient('navy','0:0c153d 9:304778 16:526691 22:233869 23:172650 55:0b1332 61:10193b 82:040a1e 87:2e4378 96:405889 100:091631')}
${gradient('band','0:263567 16:131c44 52:070b21 82:121834 100:263567',0,1)}
${gradient('chrome','0:2a4c8d 10:c2e2ff 16:6883bc 36:345190 64:132453 75:385c9b 93:99cee9 100:1e2c5a')}
<radialGradient id="enamel" cx=".3" cy=".14" r=".86">
  <stop stop-color="#367bf9"/><stop offset=".58" stop-color="#0a3695"/><stop offset=".94" stop-color="#091950"/><stop offset="1" stop-color="#020b2c"/>
</radialGradient>
<pattern id="carbon" width="16" height="16" patternUnits="userSpaceOnUse" patternTransform="skewX(-30)">
  <rect width="8" height="8" fill="#455496"/><rect x="8" y="8" width="8" height="8" fill="#455496"/>
</pattern>
<clipPath id="cup-silhouette"><path d="${body}"/></clipPath>
</defs>`
const handles=mirror(`
  <path d="M221 367C104 338 69 223 73 174Q75 146 115 164L189 191L195 91C105 90 54 59 13 108Q-1 131 14 192Q54 371 234 424Z" fill="url(#grip)" stroke="#8c3100" stroke-width="7"/>
  <path d="M171 113Q118 106 70 107C-19 123 70 335 221 367L213 391Q93 353 39 222C-24 54 80 87 167 96Z" fill="url(#shadow)"/>
  <path d="M204 351Q93 300 69 171Q63 141 99 146L177 174L192 131Q46 71 48 160Q68 308 222 375Z" fill="url(#inside)"/>
  <path d="M207 354Q87 296 69 171Q64 139 97 146L153 161" fill="none" stroke="#ffd338" stroke-width="5"/>
  <path d="M215 408C105 370 25 257 14 153Q8 77 96 84L173 88L172 137L86 125Q35 122 49 189C72 287 151 352 209 369Z" fill="url(#handle)" stroke="#ffb713" stroke-width="4"/>
  <path d="M37 191Q19 101 92 108L163 114L162 142L86 128Q40 125 49 185Q68 315 222 376L204 383Q75 325 37 191" fill="url(#rim)"/>
  <path d="M180 388Q62 321 37 189Q27 111 94 111L159 116" fill="none" stroke="#fff3a2" stroke-width="4"/>
  <path d="M16 157Q11 78 96 86L165 91" fill="none" stroke="#fffde2" stroke-width="6"/>
  <path d="M82 96Q13 103 28 183Q37 230 65 264Q20 106 82 96" fill="white" opacity=".88"/>
  <path d="M112 312Q145 344 202 366L204 377Q145 350 112 312" fill="#fffdca"/>
`)
const shell=`
${path(body,'url(#cup)','stroke="#9a3b00" stroke-width="5"')}
<g clip-path="url(#cup-silhouette)">
  <path d="M134 56H598L582 177Q359 107 130 194Z" fill="#ffec7d" opacity=".26"/>
  <path d="M136 65Q360 123 584 65L584 96Q360 201 136 113Z" fill="url(#shadow)" opacity=".74"/>
  <path d="M139 63Q173 353 311 413Q175 385 139 63" fill="#fff087" opacity=".6"/>
  <path d="M573 102Q539 341 449 413Q574 358 573 102" fill="#ffde44" opacity=".7"/>
  <path d="M160 85C158 116 176 223 206 291Q178 172 189 97" fill="white" opacity=".68"/>
  <path d="M199 115Q203 257 259 367Q229 259 247 122Z" fill="#ffffcd" opacity=".7"/>
  <path d="M484 390Q531 303 546 107L509 130Q506 264 484 390" fill="#bc4200" opacity=".54"/>
  <path d="M122 269Q355 466 598 239L516 503L183 514Z" fill="url(#shadow)" opacity=".55"/>
  ${mirror(many(4,i=>`<path d="M${164+29*i} 257Q${182+25*i} 397 ${318+9*i} 484L${324+8*i} 484Q${208+20*i} 395 ${164+29*i} 257" fill="#ffe45c" opacity=".56"/>`))}
  <path d="M155 275Q360 550 568 270Q496 424 360 445Q221 423 155 275" fill="#ffeba5" opacity=".38"/>
  <path d="M258 446Q356 452 478 415L390 508H328Z" fill="#802202" opacity=".58"/>
  <path d="M160 239Q207 430 360 455Q518 432 560 239Q521 442 360 461Q200 439 160 239" fill="#fff38b"/>
</g>
<path d="M126 54H594V76C594 150 126 150 126 76Z" fill="url(#metal)" stroke="#b35500" stroke-width="5"/>
<path d="M126 61C131 124 589 124 594 61L594 73C589 140 131 140 126 73Z" fill="url(#rim)" opacity=".75"/>
<ellipse cx="360" cy="55" rx="233" ry="48" fill="url(#metal)" stroke="#fff6a9" stroke-width="6"/>
<ellipse cx="360" cy="54" rx="213" ry="34" fill="url(#inside)" stroke="#db6900" stroke-width="3"/>
<path d="M150 54C168 6 541 6 570 55C511 20 216 20 150 54" fill="#fff1a2"/>
<path d="M164 68Q222 75 329 72C428 68 470 56 564 61Q504 88 345 88Q238 88 164 68" fill="#ffeb83" opacity=".75"/>
<path d="M126 55C143 110 558 126 594 54C591 118 145 131 126 55" fill="#fffef2"/>
`
const laurel=mirror(`
  <path d="M207 199Q156 338 322 412Q350 426 383 437L389 428Q355 413 334 410Q181 349 207 199" fill="#a64200"/>
  <path d="M210 199Q166 342 325 406L388 430Q346 409 316 397Q177 333 210 199" fill="#fff09a"/>
  ${many(9,i=>{
    const a=(i*10.5+15)*Math.PI/180, x=360-153*Math.sin(a), y=256+155*Math.cos(a)
    return `<g transform="translate(${x},${y}) rotate(${-90+180*a/Math.PI}) scale(${1.09-i*.041})">
      <path d="M0 9Q-37 6 -43 -34Q-9 -30 0 0Q-1 -23 16 -43Q31 -9 0 9" fill="#aa4900" stroke="#aa4900" stroke-width="4"/>
      <path d="M0 5Q-37 2 -43 -38Q-9 -34 0 -4Q-1 -27 16 -47Q31 -13 0 5" fill="url(#bevel)"/>
      <path d="M0 5L-43 -38Q-9 -34 0 5M0 5L16 -47Q31 -13 0 5" fill="#ffc10e"/>
      <path d="M0 1L-43 -38Q-9 -34 0 1M0 1L16 -47Q18 -14 0 1" fill="#fffad1" opacity=".8"/>
    </g>`
  })}
`)
const vertices = Array.from({length:10},(_,i)=>{
  const a=(i*2-5)*Math.PI/10
  const r=i%2?41:89
  return (360+r*Math.cos(a))+','+(270+r*Math.sin(a))
})
const star='M'+vertices.join('L')+'Z'
const badge=`
${ring(117,'#a13e00')}
${ring(112,'url(#bevel)')}
${ring(105,'url(#metal)')}
${ring(99,'#8d3802')}
${ring(96,'url(#enamel)')}
<path d="M264 267A96 96 0 0 1 453 243Q396 214 264 267" fill="white" opacity=".15"/>
${path(star,'#761e00','transform="translate(0 6)" stroke="#261632" stroke-width="6" stroke-linejoin="round"')}
${path(star,'url(#metal)','stroke="#fffed6" stroke-width="5" stroke-linejoin="round"')}
${many(10,i=>path('M360 270L'+vertices[i]+'L'+vertices[(i+1)%10]+'Z',
  ['#ffda1f','#fff47b','#ffad05','#ffe450','#c45b00','#fff89e','#ffb004','#ffec53','#ffdf24','#fffcc0'][i]))}
${stroke(star,'url(#bevel)',4,'stroke-linejoin="round"')}
`
const collar = (x,y,w,h) => `<g transform="translate(${x},${y})">
  <rect width="${w}" height="${h}" rx="${h/2}" fill="url(#metal)" stroke="#974101" stroke-width="3"/>
  <path d="M4 ${h*.38}L10 1H${w-12}L${w-4} ${h*.38}Z" fill="#fff4b8" opacity=".69"/>
  <path d="M3 ${h*.63}H${w-3}L${w-11} ${h-1}H8Z" fill="#c75700" opacity=".41"/>
</g>`
const stem=`
<path d="M286 466H434Q370 543 423 594Q461 630 498 631L490 656H230L222 631Q259 630 297 594Q350 543 286 466" fill="url(#metal)" stroke="#a93101" stroke-width="4"/>
${mirror('<path d="M294 481Q386 582 234 635Q360 602 332 517L324 480Z" fill="url(#shadow)" opacity=".65"/><path d="M244 634Q322 604 329 566Q337 609 244 634" fill="#fff9ae"/>')}
${collar(268,461,184,20)}
${collar(299,480,122,15)}
<path d="M307 493H413L419 520H301Z" fill="url(#navy)"/>
${collar(295,518,130,14)}
${collar(210,627,300,22)}
`
const plinth=`
<path d="M131 807L145 762L164 680L199 645H521L556 680L575 762L589 807L551 831H169Z" fill="url(#navy)" stroke="#070a23" stroke-width="7"/>
<path d="M140 794L181 773H539L580 794L548 817H172Z" fill="url(#chrome)"/>
<path d="M165 677H555L574 777L537 792H183L146 777Z" fill="url(#navy)"/>
<path d="M138 781L184 795H536L582 781L585 793L535 806H185L135 794Z" fill="url(#metal)"/>
<path d="M200 684H520L534 783H186Z" fill="url(#band)"/>
<path d="M200 684H520L534 783H186Z" fill="url(#carbon)" opacity=".3"/>
<path d="M163 679H557L527 692H193Z" fill="url(#chrome)"/>
<path d="M165 677L195 648H525L555 677L521 681H199Z" fill="url(#navy)"/>
<path d="M172 662L202 671H518L548 662L554 670L522 677H198L166 670Z" fill="url(#metal)"/>
<path d="M226 721L244 705H476L494 721V754L476 771H244L226 754Z" fill="url(#metal)" stroke="#643105" stroke-width="4"/>
<path d="M236 724L248 713H472L484 724V751L472 762H248L236 751Z" fill="#070d25"/>
<g transform="translate(290 717) skewX(-20)">
${many(2,j=>many(8,i=>`<rect x="${i*20}" y="${j*20}" width="20" height="20" fill="${(i+j)%2?'#0e1a38':'url(#bevel)'}"/>`))}
</g>
${mirror('<path d="M170 709L193 701L182 772L157 767Z" fill="#070d25"/><path d="M173 710L182 706L172 761L162 758Z" fill="url(#rim)"/><circle cx="256" cy="737" r="7" fill="url(#chrome)"/>')}
`
const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="720" height="840">
${defs}${handles}${shell}${laurel}${badge}${plinth}${stem}</svg>`
fs.writeFileSync('assets/art/trophy.png',new Resvg(svg).render().asPng())
