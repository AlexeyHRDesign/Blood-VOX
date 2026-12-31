const fs=require("node:fs"),{Resvg}=require("../tools/node_modules/@resvg/resvg-js")
fs.mkdirSync('build/assets',{recursive:true})
const version=fs.readFileSync('app/package.blood','utf8').match(/version:\s*"(\d+\.\d+\.\d+)"/)?.[1]
if(!version)throw new Error("Missing package version")
fs.writeFileSync("build/assets/version.txt",version)
const icons={0xe720:"microphone",0xe82d:"book-2",0xe765:"keyboard",0xe7f4:"app-window",0xe950:"cpu",
0xe774:"world",0xe962:"mouse",0xe8c1:"language",0xe8c8:"copy",0xe74d:"trash",0xe70d:"chevron-down"}
const masks=[]
for (const [code,name] of Object.entries(icons)){
 const svg=fs.readFileSync('resources/icons/'+name+'.svg','utf8').replaceAll('currentColor','#fff')
 for(const n of [10,12,15,16,17,18,20,24,26,30,32,34,36,40,48,64]){
    const image=new Resvg(svg,{fitTo:{mode:'width',value:n}}).render()
    const alpha=image.pixels.filter((v,i)=>i%4===3)
    masks.push(Buffer.from([code&255,code>>8,n]),alpha)
 }
}
fs.writeFileSync('build/assets/icons.bin',Buffer.concat(masks))
const tables=['ai','cg','modeling','programming','vibecoding'].map(name=>fs.readFileSync('resources/dictionaries/'+name+'.tsv','utf8').trimEnd().split(/\r?\n/).slice(1).map(l=>name+"\t"+l))
const rows=[]
for(let i=0;i<Math.max(...tables.map(t=>t.length));i++)for(const t of tables)if(t[i])rows.push(t[i])
fs.writeFileSync("build/assets/terms.tsv",rows.join("\n"))
const images=[16,24,32,48,64,128,256].map(n=>new Resvg(fs.readFileSync('resources/blood-vox.svg','utf8'),{fitTo:{mode:'width',value:n}}).render().asPng())
const header=Buffer.alloc(6+16*images.length)
header.writeUInt16LE(1,2);header.writeUInt16LE(images.length,4)
let offset=header.length
images.forEach((png,i)=>{
 const p=6+16*i
 header[p]=header[p+1]=png.readUInt32BE(16)&255
 header.writeUInt16LE(1,p+4);header.writeUInt16LE(32,p+6);header.writeUInt32LE(png.length,p+8);header.writeUInt32LE(offset,p+12)
 offset+=png.length
})
fs.writeFileSync('build/assets/vox.ico',Buffer.concat([header,...images]))
const logo=new Resvg(fs.readFileSync('resources/blood-vox.svg','utf8'),{fitTo:{mode:'width',value:128}}).render().pixels
for(let i=0;i<logo.length;i+=4)if(logo[i+3])for(let j=0;j<3;j++)logo[i+j]=Math.min(255,Math.round(logo[i+j]*255/logo[i+3]))
fs.writeFileSync('build/assets/mark.rgba',logo)
