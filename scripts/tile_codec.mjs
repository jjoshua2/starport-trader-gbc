// Native GBC lossless tile codecs. SPDX-License-Identifier: GPL-2.0-or-later
// Pure build-time code; neither codec depends on a specific illustration.
// Byte-mask: 8 bytes/block, low bit first. Whole-tile: 4 tiles/block,
// 16 bytes/tile, low nibble first. No partial blocks or silent padding.
function format(unit,units){
  if(!((unit===1&&units===8)||(unit===16&&units===4)))throw Error("Unknown tile codec");
}
function validBytes(data){
  if(!Array.isArray(data)&&!(data instanceof Uint8Array))throw Error("Expected byte array");
  if(Array.from(data).some(v=>!Number.isInteger(v)||v<0||v>255))throw Error("Invalid byte");
}
export function unpackMasks(stream,outputBytes,unit,units){
  format(unit,units);validBytes(stream);
  if(!Number.isSafeInteger(outputBytes)||outputBytes<0||outputBytes%(unit*units))
    throw Error("Partial mask block");
  const out=[];let at=0;
  while(out.length<outputBytes){
    if(at>=stream.length)throw Error("Missing mask");
    const mask=stream[at++];
    if(mask>>units)throw Error("Reserved mask bits");
    for(let bit=0;bit<units;bit++){
      if(mask&(1<<bit)){
        if(at+unit>stream.length)throw Error("Truncated literals");
        for(let i=0;i<unit;i++)out.push(stream[at++]);
      }else for(let i=0;i<unit;i++)out.push(0);
    }
  }
  if(at!==stream.length)throw Error("Trailing mask bytes");
  return out;
}
function packMasks(data,unit,units){
  format(unit,units);validBytes(data);
  if(data.length%(unit*units))throw Error("Partial mask block");
  const out=[];
  for(let off=0;off<data.length;off+=unit*units){
    let mask=0;const literals=[];
    for(let bit=0;bit<units;bit++){
      const start=off+bit*unit;
      const part=Array.from(data.slice(start,start+unit));
      if(part.some(Boolean)){mask|=1<<bit;literals.push(...part);}
    }
    out.push(mask,...literals);
  }
  const decoded=unpackMasks(out,data.length,unit,units);
  if(decoded.some((b,i)=>b!==data[i]))throw Error("Mask roundtrip");
  return out;
}
export const packByteMasks=data=>packMasks(data,1,8);
export const packTileMasks=data=>packMasks(data,16,4);
