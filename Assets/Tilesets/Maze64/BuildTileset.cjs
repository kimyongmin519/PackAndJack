// Shared vector geometry generates every variant; no AI-redrawn tile variations.
// Run with Node.js: node BuildTileset.cjs
const fs = require('node:fs');
const path = require('node:path');
const zlib = require('node:zlib');
const assert = require('node:assert/strict');
const root = __dirname;
const size = 64, columns = 6, count = 18;
const palette = { floor: [65, 67, 72], wall: [157, 159, 164], ink: [15, 16, 18], mark: [73, 75, 80] };
const hex = rgb => '#' + rgb.map(c => c.toString(16).padStart(2, '0')).join('');
const put = (name, data) => fs.writeFileSync(path.join(root, name), data);

// Trace the union of a central square and identical cardinal connection arms.
// N=1, E=2, S=4, W=8. Arms extend beyond the cell so no seam end-cap is drawn.
function contour(mask) {
  const occupied = new Set(['1,1']);
  if (mask & 1) occupied.add('1,0');
  if (mask & 2) occupied.add('2,1');
  if (mask & 4) occupied.add('1,2');
  if (mask & 8) occupied.add('0,1');
  const edges = new Map();
  const add = (a,b) => edges.set(a.join(','), b);
  for (const cell of occupied) {
    const [x,y] = cell.split(',').map(Number);
    if (!occupied.has(`${x},${y-1}`)) add([x,y],[x+1,y]);
    if (!occupied.has(`${x+1},${y}`)) add([x+1,y],[x+1,y+1]);
    if (!occupied.has(`${x},${y+1}`)) add([x+1,y+1],[x,y+1]);
    if (!occupied.has(`${x-1},${y}`)) add([x,y+1],[x,y]);
  }
  const coords = [-12, 14, 50, 76];
  const start = [...edges.keys()][0];
  const points = [];
  let key = start;
  do {
    points.push(key.split(',').map(v => coords[+v]));
    key = edges.get(key).join(',');
  } while (key !== start);
  return points.filter((p,i) => {
    const a=points[(i+points.length-1)%points.length], b=points[(i+1)%points.length];
    return (p[0]-a[0])*(b[1]-p[1]) !== (p[1]-a[1])*(b[0]-p[0]);
  });
}
function rounded(points) {
  const poly=[], commands=[];
  for (let i=0; i<points.length; i++) {
    const p=points[i], a=points[(i+points.length-1)%points.length], b=points[(i+1)%points.length];
    const radius=5;
    const towards=q=>{const d=Math.hypot(q[0]-p[0],q[1]-p[1]);return [p[0]+(q[0]-p[0])*radius/d,p[1]+(q[1]-p[1])*radius/d];};
    const from=towards(a), to=towards(b);
    commands.push(`${i?'L':'M'}${from.join(',')} Q${p.join(',')} ${to.join(',')}`);
    for(let step=0;step<=8;step++) {
      const t=step/8, u=1-t;
      poly.push([u*u*from[0]+2*u*t*p[0]+t*t*to[0],u*u*from[1]+2*u*t*p[1]+t*t*to[1]]);
    }
  }
  return {poly, d:commands.join(' ')+' Z'};
}
const shapes=Array.from({length:16},(_,mask)=>rounded(contour(mask)));
function classify(x,y,poly) {
  let inside=false, distance2=Infinity;
  for(let i=0,j=poly.length-1;i<poly.length;j=i++) {
    const a=poly[j],b=poly[i],dx=b[0]-a[0],dy=b[1]-a[1];
    if((a[1]>y)!==(b[1]>y) && x<(b[0]-a[0])*(y-a[1])/(b[1]-a[1])+a[0]) inside=!inside;
    const t=Math.max(0,Math.min(1,((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy||1)));
    distance2=Math.min(distance2,(x-a[0]-t*dx)**2+(y-a[1]-t*dy)**2);
  }
  return distance2<=2.5**2 ? palette.ink : inside ? palette.wall : palette.floor;
}
function rasterTile(id) {
  const pixels=Buffer.alloc(size*size*3);
  for(let y=0;y<size;y++) for(let x=0;x<size;x++) {
    const sum=[0,0,0];
    for(let sy=0;sy<4;sy++) for(let sx=0;sx<4;sx++) {
      let rgb=palette.floor;
      if(id>=1 && id<=16) rgb=classify(x+(sx+.5)/4,y+(sy+.5)/4,shapes[id-1].poly);
      if(id===17 && x>=24 && x<40 && y>=31 && y<33) rgb=palette.mark;
      for(let c=0;c<3;c++) sum[c]+=rgb[c];
    }
    for(let c=0;c<3;c++) pixels[(y*size+x)*3+c]=Math.round(sum[c]/16);
  }
  return pixels;
}
const tiles=Array.from({length:count},(_,id)=>rasterTile(id));
function crc32(buf) {
  let crc=0xffffffff;
  for(const b of buf) {crc^=b;for(let i=0;i<8;i++)crc=(crc>>>1)^((crc&1)?0xedb88320:0);}
  return (crc^0xffffffff)>>>0;
}
function png(width,height,rgb) {
  const chunk=(name,data)=>{
    const body=Buffer.concat([Buffer.from(name),data]),out=Buffer.alloc(data.length+12);
    out.writeUInt32BE(data.length);body.copy(out,4);out.writeUInt32BE(crc32(body),out.length-4);return out;
  };
  const header=Buffer.alloc(13);header.writeUInt32BE(width);header.writeUInt32BE(height,4);header[8]=8;header[9]=2;
  const raw=Buffer.alloc((width*3+1)*height);
  for(let y=0;y<height;y++)rgb.copy(raw,y*(width*3+1)+1,y*width*3,(y+1)*width*3);
  return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',header),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]);
}
function compose(ids,width,height) {
  const output=Buffer.alloc(width*size*height*size*3);
  ids.forEach((id,index)=>{
    const tx=index%width,ty=Math.floor(index/width);
    for(let y=0;y<size;y++)tiles[id].copy(output,((ty*size+y)*width*size+tx*size)*3,y*size*3,(y+1)*size*3);
  });
  return output;
}
put('Maze64.png',png(384,192,compose(Array.from({length:count},(_,i)=>i),6,3)));
const defs=shapes.map((shape,mask)=>`<path id="wall-${mask}" d="${shape.d}" fill="${hex(palette.wall)}" stroke="${hex(palette.ink)}" stroke-width="5" stroke-linejoin="round"/>`).join('\n');
const uses=Array.from({length:count},(_,id)=>`<svg x="${id%6*64}" y="${Math.floor(id/6)*64}" width="64" height="64" viewBox="0 0 64 64" overflow="hidden"><rect width="64" height="64" fill="${hex(palette.floor)}"/>${id>=1&&id<=16?`<use href="#wall-${id-1}"/>`:id===17?`<path d="M24 32H40" stroke="${hex(palette.mark)}" stroke-width="2"/>`:''}</svg>`).join('\n');
put('Maze64.svg',`<svg xmlns="http://www.w3.org/2000/svg" width="384" height="192" viewBox="0 0 384 192"><defs>${defs}</defs>${uses}</svg>`);
const names=['Floor',...Array.from({length:16},(_,m)=>m===0?'Wall_Isolated':'Wall_'+['N','E','S','W'].filter((_,i)=>m&(1<<i)).join('')),'Floor_Detail'];
const tileXml=names.map((name,id)=>` <tile id="${id}" type="${id>=1&&id<=16?'Wall':'Floor'}"><properties><property name="name" value="${name}"/>${id>=1&&id<=16?`<property name="connections" type="int" value="${id-1}"/>`:''}</properties></tile>`).join('\n');
// Tiled order: top, top-right, right, bottom-right, bottom, bottom-left, left, top-left.
const wang=Array.from({length:16},(_,m)=>`   <wangtile tileid="${m+1}" wangid="${[m&1?1:0,0,m&2?1:0,0,m&4?1:0,0,m&8?1:0,0].join(',')}"/>`).join('\n');
put('Maze64.tsx',`<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" name="Maze64" tilewidth="64" tileheight="64" tilecount="18" columns="6" spacing="0" margin="0">
 <image source="Maze64.png" width="384" height="192"/>
${tileXml}
 <wangsets><wangset name="Wall connections" type="edge" tile="16"><wangcolor name="Wall" color="#9d9fa4" tile="16" probability="1"/>
${wang}
 </wangset></wangsets>
</tileset>
`);

// Build a small example from the exact same 18 raster tiles.
const width=21,height=13;
const cells=Array.from({length:height},()=>Array(width).fill(1));
let seed=314159;
const random=()=>{seed=(Math.imul(seed,1664525)+1013904223)>>>0;return seed/2**32;};
const visit=(x,y)=>{
  cells[y][x]=0;
  const dirs=[[0,-2],[2,0],[0,2],[-2,0]].map(d=>({d,r:random()})).sort((a,b)=>a.r-b.r);
  for(const {d:[dx,dy]} of dirs){const nx=x+dx,ny=y+dy;if(nx>0&&nx<width-1&&ny>0&&ny<height-1&&cells[ny][nx]){cells[y+dy/2][x+dx/2]=0;visit(nx,ny);}}
};
visit(1,1);cells[0][1]=0;cells[height-1][width-2]=0;
const ids=[];
for(let y=0;y<height;y++)for(let x=0;x<width;x++) {
  if(!cells[y][x]) {ids.push(0);continue;}
  let m=0;
  for(const [dx,dy,bit] of [[0,-1,1],[1,0,2],[0,1,4],[-1,0,8]])if(cells[y+dy]?.[x+dx])m|=bit;
  ids.push(m+1);
}
put('Maze64_Example.png',png(width*size,height*size,compose(ids,width,height)));
const rows=Array.from({length:height},(_,y)=>ids.slice(y*width,(y+1)*width).map(id=>id+1).join(','));
put('Maze64_Example.tmx',`<?xml version="1.0" encoding="UTF-8"?>
<map version="1.10" orientation="orthogonal" renderorder="right-down" width="${width}" height="${height}" tilewidth="64" tileheight="64" infinite="0" nextlayerid="2" nextobjectid="1">
 <tileset firstgid="1" source="Maze64.tsx"/>
 <layer id="1" name="Maze" width="${width}" height="${height}"><data encoding="csv">${rows.join(',\n')}</data></layer>
</map>
`);

// Verify every compatible pair's entire 64-pixel edge, not just its middle.
const connection=(id,bit)=>id>=1&&id<=16&&!!((id-1)&bit);
let pairs=0;
for(let a=0;a<count;a++)for(let b=0;b<count;b++)for(const dir of ['horizontal','vertical']) {
  if(connection(a,dir==='horizontal'?2:4)!==connection(b,dir==='horizontal'?8:1))continue;
  for(let p=0;p<size;p++) {
    const ai=dir==='horizontal'?(p*size+63)*3:(63*size+p)*3;
    const bi=dir==='horizontal'?(p*size)*3:p*3;
    assert(tiles[a].subarray(ai,ai+3).equals(tiles[b].subarray(bi,bi+3)),`Seam mismatch ${a}/${b}/${dir}/${p}`);
  }
  pairs++;
}
assert.equal(new Set(shapes.map(s=>s.d)).size,16);
assert.equal(ids.length,width*height);
const seen=new Set(['1,0']),queue=[[1,0]];
for(let i=0;i<queue.length;i++){const [x,y]=queue[i];for(const [dx,dy] of [[0,-1],[1,0],[0,1],[-1,0]]){const nx=x+dx,ny=y+dy,key=`${nx},${ny}`;if(cells[ny]?.[nx]===0&&!seen.has(key)){seen.add(key);queue.push([nx,ny]);}}}
assert(seen.has(`${width-2},${height-1}`),'Example exit unreachable');
assert.equal(seen.size,cells.flat().filter(v=>v===0).length);
const report={tileSize:[64,64],atlasSize:[384,192],tileCount:count,columns:6,spacing:0,margin:0,outlinePixels:5,connectionWidthPixels:41,compatibleEdgePairsChecked:pairs,edgePixelComparisons:pairs*64,seamMismatches:0,exampleSize:[width*size,height*size],exampleWalkableCells:seen.size,allExampleFloorCellsConnected:true};
put('Validation.json',JSON.stringify(report,null,2)+'\n');
put('TileIndex.json',JSON.stringify(names.map((name,id)=>({id,name,column:id%6,row:Math.floor(id/6),...(id>=1&&id<=16?{mask:id-1}:{})})),null,2)+'\n');
console.log(JSON.stringify(report,null,2));
