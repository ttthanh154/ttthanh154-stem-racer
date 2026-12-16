// Optional source artwork for the winner's gantry. Run from repository root.
const { Resvg } = require('@resvg/resvg-js')
const fs = require('fs')
const gradient=(id,colors)=>'<linearGradient id="'+id+'" x1="0" x2="0" y1="0" y2="1">'+colors.map((color,i)=>'<stop offset="'+i/(colors.length-1)+'" stop-color="'+color+'"/>').join('')+'</linearGradient>'
const mirror=s=>s+'<g transform="translate(800 0) scale(-1 1)">'+s+'</g>'
const plate='M93 14H707L788 125V166L716 281H84L12 166V125Z'
const letters=[[15,19,'#06113c'],[9,14,'#bd5000'],[5,12,'#ff8a00'],[0,10,'#ffc100'],[0,6,'#fff4b6'],[0,0,'url(#foil)']].map(([y,w,c])=>
    '<text x="397" y="'+(207+y)+'" font-family="Exo 2" font-style="italic" font-weight="900" font-size="171" letter-spacing="-1" text-anchor="middle" stroke="'+c+'" stroke-linejoin="round" stroke-width="'+w+'" fill="'+c+'">FINISH</text>').join('')
const svg=`<svg xmlns="http://www.w3.org/2000/svg" width="800" height="300" viewBox="0 0 800 300">
<defs>
${gradient('foil',['#ffffff','#ffffff','#fff9ce','#ffe14d','#ffbe07'])}
${gradient('alloy',['#fffcc2','#ff9b00','#ffde20','#fff8a8','#cb5400','#ffe778'])}
${gradient('cobalt',['#059efa','#103eaa','#071746','#092063','#158cde'])}
${gradient('racing',['#2147b4','#103797','#082065','#061746','#0e2d74'])}
<pattern id="dots" width="6" height="6" patternUnits="userSpaceOnUse"><circle cx="2" cy="2" r="1.2" fill="#438dde" opacity=".46"/></pattern>
</defs>
<path d="${plate}" stroke="#000f3d" stroke-width="19" stroke-linejoin="round" transform="translate(0 7)"/>
<path d="${plate}" fill="url(#cobalt)" stroke="url(#alloy)" stroke-width="17" stroke-linejoin="round"/>
<path d="${plate}" fill="none" stroke="#664120" stroke-width="3"/>
<path d="${plate}" fill="url(#racing)" stroke="#58ddff" stroke-width="4" transform="translate(19 14) scale(.9525 .9)"/>
<path d="${plate}" fill="url(#dots)" transform="translate(19 14) scale(.9525 .9)"/>
${mirror(`<path d="M115 32H348L330 45H128L109 65H88Z" fill="#00caff"/>
<path d="M118 31L303 31" stroke="#ceffff" stroke-width="4"/>
<path d="M94 259H337L322 245H169L149 233H79Z" fill="#0573ea"/>
<path d="M139 260H291" stroke="#6bfbff" stroke-width="4"/>
<path d="M48 117L67 117 85 148 67 179 48 179 66 148Z M73 117L92 117 110 148 92 179 73 179 91 148Z" fill="url(#alloy)"/>
<path d="M17 170L79 270H125" fill="none" stroke="#ffef72" stroke-width="6"/>
<path d="M32 102L95 14H236" fill="none" stroke="#ffffed" stroke-width="6"/>`)}
<path d="M325 247H475L452 266H348Z" fill="#001440"/>
<path d="M368 253H432" stroke="#9fffff" stroke-width="5"/>
${letters}</svg>`
const scene=new Resvg(svg,{fitTo:{mode:'zoom',value:1.5},font:{loadSystemFonts:false,fontFiles:['scripts/Fast.ttf']}})
fs.writeFileSync('assets/art/finish.png',scene.render().asPng())
