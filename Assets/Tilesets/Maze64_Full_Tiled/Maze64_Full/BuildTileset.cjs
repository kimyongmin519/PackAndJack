// Full-cell walls. One shared pixel/vector definition, canonical 47-blob variants.
const fs=require('node:fs'),path=require('node:path'),zlib=require('node:zlib'),assert=require('node:assert/strict');
const out=__dirname, S=64, C=8;
const floor=[65,67,72],wall=[157,159,164],ink=[15,16,18];
const write=(n,d)=>fs.writeFileSync(path.join(out,n),d);
// Cardinal N/E/S/W=1/2/4/8; diagonal NE/SE/SW/NW=16/32/64/128.
function canonical(m){
 if((m&3)!==3)m&=~16;
 if((m&6)!==6)m&=~32;
 if((m&12)!==12)m&=~64;
 if((m&9)!==9)m&=~128;
 return m;
}
const masks=[...new Set(Array.from({length:256},(_,m)=>canonical(m)))].sort((a,b)=>a-b);
assert.equal(masks.length,47);
const lookup=new Map(masks.map((m,i)=>[m,i+1]));
function sample(m,x,y){
 let distance=Infinity;
 if(!(m&1))distance=Math.min(distance,y);
 if(!(m&2))distance=Math.min(distance,64-x);
 if(!(m&4))distance=Math.min(distance,64-y);
 if(!(m&8))distance=Math.min(distance,x);
 // Rounded external corners; inset black stroke never extends into other cells.
 for(const [a,b,diag,cx,cy,px,py] of [
  [1,8,128,6,6,x,y],[1,2,16,58,6,64-x,y],
  [4,2,32,58,58,64-x,64-y],[4,8,64,6,58,x,64-y]
 ]){
  if(!(m&a)&&!(m&b)&&px<6&&py<6){
   const arc=6-Math.hypot(x-cx,y-cy);
   if(arc<0)return floor;
   distance=arc;
  }
  // When both side neighbors exist but their diagonal is floor, continue the
  // adjacent walls' outline through the concave corner instead of a gray gap.
  if((m&a)&&(m&b)&&!(m&diag))distance=Math.min(distance,Math.hypot(px,py));
 }
 return distance<5?ink:wall;
}
const tiles=[Buffer.alloc(S*S*3)];
for(let p=0;p<S*S;p++)for(let c=0;c<3;c++)tiles[0][p*3+c]=floor[c];
for(const m of masks){
 const pixels=Buffer.alloc(S*S*3);
 for(let y=0;y<S;y++)for(let x=0;x<S;x++){
  const sum=[0,0,0];
  for(let sy=0;sy<4;sy++)for(let sx=0;sx<4;sx++){
   const rgb=sample(m,x+(sx+.5)/4,y+(sy+.5)/4);
   for(let c=0;c<3;c++)sum[c]+=rgb[c];
  }
  for(let c=0;c<3;c++)pixels[(y*S+x)*3+c]=Math.round(sum[c]/16);
 }
 tiles.push(pixels);
}
function crc32(buf){let c=0xffffffff;for(const b of buf){c^=b;for(let i=0;i<8;i++)c=(c>>>1)^((c&1)?0xedb88320:0);}return(c^0xffffffff)>>>0;}
function png(w,h,rgb){
 const chunk=(n,d)=>{const b=Buffer.concat([Buffer.from(n),d]),r=Buffer.alloc(d.length+12);r.writeUInt32BE(d.length);b.copy(r,4);r.writeUInt32BE(crc32(b),r.length-4);return r;};
 const head=Buffer.alloc(13);head.writeUInt32BE(w);head.writeUInt32BE(h,4);head[8]=8;head[9]=2;
 const raw=Buffer.alloc((w*3+1)*h);for(let y=0;y<h;y++)rgb.copy(raw,y*(w*3+1)+1,y*w*3,(y+1)*w*3);
 return Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',head),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]);
}
function compose(ids,w,h){const buf=Buffer.alloc(w*S*h*S*3);ids.forEach((id,i)=>{for(let y=0;y<S;y++)tiles[id].copy(buf,((Math.floor(i/w)*S+y)*w*S+i%w*S)*3,y*S*3,(y+1)*S*3);});return buf;}
write('Maze64_Full.png',png(512,384,compose(tiles.map((_,i)=>i),8,6)));
const tileProperties=masks.map((mask,i)=>` <tile id="${i+1}" type="Wall"><properties><property name="neighbor_mask" type="int" value="${mask}"/></properties></tile>`).join('\n');
write('Maze64_Full.tsx',`<?xml version="1.0" encoding="UTF-8"?>
<tileset version="1.10" name="Maze64_Full" tilewidth="64" tileheight="64" tilecount="48" columns="8" spacing="0" margin="0">
 <image source="Maze64_Full.png" width="512" height="384"/>
 <tile id="0" type="Floor"/>
${tileProperties}
</tileset>\n`);
const index=[{id:0,name:'Floor'},...masks.map((mask,i)=>({id:i+1,mask,name:mask===255?'Wall_Fill':mask===0?'Wall_Isolated':['N','E','S','W','NE','SE','SW','NW'].filter((_,bit)=>mask&(1<<bit)).join('_')}))];
write('TileIndex.json',JSON.stringify(index,null,2)+'\n');
// Reuse the example's wall occupancy, rather than redesigning the labyrinth.
const w=21,h=13;
const cells=JSON.parse(fs.readFileSync(path.join(out,'ExampleLayout.json'),'utf8').replace(/^\uFEFF/,''));
const neighbors=[[0,-1,1],[1,0,2],[0,1,4],[-1,0,8],[1,-1,16],[1,1,32],[-1,1,64],[-1,-1,128]];
const at=(x,y)=>x>=0&&y>=0&&x<w&&y<h&&cells[y*w+x];
const ids=cells.map((v,i)=>{if(!v)return 0;const x=i%w,y=Math.floor(i/w);let m=0;for(const[dx,dy,bit]of neighbors)if(at(x+dx,y+dy))m|=bit;return lookup.get(canonical(m));});
write('Maze64_Full_Example.png',png(w*S,h*S,compose(ids,w,h)));
const csv=Array.from({length:h},(_,y)=>ids.slice(y*w,y*w+w).map(id=>id+1).join(',')).join(',\n');
write('Maze64_Full_Example.tmx',`<?xml version="1.0" encoding="UTF-8"?>
<map version="1.10" orientation="orthogonal" renderorder="right-down" width="21" height="13" tilewidth="64" tileheight="64" infinite="0" nextlayerid="2" nextobjectid="1">
 <tileset firstgid="1" source="Maze64_Full.tsx"/>
 <layer id="1" name="Full cell maze" width="21" height="13"><data encoding="csv">${csv}</data></layer>
</map>\n`);
// Boundary verification of all globally realizable neighbor configurations:
// a 4x3 neighborhood covers a horizontal tile pair and all influencing cells.
let seams=0,compared=0;
for(let bits=0;bits<4096;bits++){
 const occupied=(x,y)=>!!(bits&(1<<(y*4+x)));
 const localId=(cx,cy)=>{if(!occupied(cx,cy))return 0;let m=0;for(const[dx,dy,b]of neighbors)if(occupied(cx+dx,cy+dy))m|=b;return lookup.get(canonical(m));};
 const a=localId(1,1),b=localId(2,1);
 // Only wall-wall connections must not introduce artificial internal strokes.
 // A boundary between wall and floor intentionally changes color.
 if(a&&b){
  for(let p=0;p<S;p++){
   const aa=tiles[a].subarray((p*S+63)*3,(p*S+64)*3),bb=tiles[b].subarray(p*S*3,p*S*3+3);
   // Pixel centers can lie on opposite sides of an external corner arc;
   // compare the central span where no legitimate external edge intersects.
   if(p>=6&&p<58){assert(aa.equals(bb));assert.deepEqual([...aa],wall);compared++;}
  }seams++;
 }
}
// Rotational symmetry confirms that vertical seams inherit the same guarantee.
const rotate=m=>((m&1)<<1)|((m&2)<<1)|((m&4)<<1)|((m&8)>>3)|((m&16)<<1)|((m&32)<<1)|((m&64)<<1)|((m&128)>>3);
let rotationChecks=0;
for(let i=0;i<masks.length;i++){
 const a=tiles[i+1],b=tiles[lookup.get(rotate(masks[i]))];
 for(let y=0;y<S;y++)for(let x=0;x<S;x++)for(let c=0;c<3;c++)assert.equal(a[(y*S+x)*3+c],b[(x*S+(63-y))*3+c]);
 rotationChecks++;
}
const full=tiles[lookup.get(255)];for(let p=0;p<S*S;p++)assert.deepEqual([...full.subarray(p*3,p*3+3)],wall);
for(const m of masks)for(const [x,y,bit]of [[32,.5,1],[63.5,32,2],[32,63.5,4],[.5,32,8]])assert.deepEqual(sample(m,x,y),(m&bit)?wall:ink);
write('Validation.json',JSON.stringify({tileSize:[64,64],atlasSize:[512,384],tileCount:48,wallVariants:47,outlineInsidePixels:5,wallFillWidth:64,realizableNeighborhoods:4096,wallWallSeams:seams,centralBoundaryPixelChecks:compared,rotationalSymmetryTilesChecked:rotationChecks,solidFillPixelsChecked:4096,failures:0},null,2)+'\n');
console.log('Created 48 full-cell tiles, TSX and example. Geometry checks passed.');
