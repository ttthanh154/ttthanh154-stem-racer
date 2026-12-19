// Run node scripts/icon.cjs with @resvg/resvg-js installed.
// Compose each size directly from the original car and the sponsor paths.
const {Resvg}=require('@resvg/resvg-js')
const fs=require('node:fs')
const path=require('node:path')
const asset=name=>path.join(__dirname,'../assets/art',name+'.png')
const kart=fs.readFileSync(asset('kart')).toString('base64')
const brand=fs.readFileSync(path.join(__dirname,'brand.svg'),'utf8')
const paths=brand.match(/<(?:path|use) [^>]+\/>/g)
function logo(x,y,width,compact) {
  const scale=width/(compact?605:1496)
  return `<g transform="translate(${x} ${y}) scale(${scale}) translate(-74 -448)"
     fill="#073572" fill-rule="evenodd">${(compact?paths.slice(0,2):paths).join('')}</g>`
}
function render(size) {
  const scene=`<svg xmlns="http://www.w3.org/2000/svg" width="${size}" height="${size}" viewBox="0 0 512 512">
    <image href="data:image/png;base64,${kart}" width="512" height="512"/>
    ${logo(218,205,76,true)}
    <path d="M133 303H379L364 355H148Z" fill="#fff" stroke="#082e71" stroke-width="3"/>
    ${size>=128?logo(158,308,196,false):logo(212,306,88,true)}
    </svg>`
  return new Resvg(scene).render().asPng()
}
fs.writeFileSync(asset('appIcon'),render(96))
fs.writeFileSync(asset('kartBadge'),render(320))
const sizes=[16,24,32,48,64,128,256]
const header=Buffer.alloc(6+16*sizes.length)
header.writeUInt16LE(1,2)
header.writeUInt16LE(sizes.length,4)
let offset=header.length
const layers=sizes.map((w,i)=>{
  const png=render(w)
  const at=6+16*i
  header[at]=header[at+1]=w&255
  header.writeUInt16LE(1,at+4)
  header.writeUInt16LE(32,at+6)
  header.writeUInt32LE(png.length,at+8)
  header.writeUInt32LE(offset,at+12)
  offset+=png.length
  return png
})
fs.writeFileSync(path.join(__dirname,'kart.ico'),Buffer.concat([header,...layers]))
