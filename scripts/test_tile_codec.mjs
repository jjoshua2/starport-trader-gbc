// Exhaustive mask and malformed-stream checks for all art generators.
import assert from 'node:assert/strict';
import {packByteMasks,packTileMasks,unpackMasks} from './tile_codec.mjs';
for(let mask=0;mask<256;mask++){
  const bytes=Array.from({length:8},(_,i)=>mask&(1<<i)?i+1:0);
  assert.deepEqual(packByteMasks(bytes),[mask,...bytes.filter(Boolean)]);
  assert.deepEqual(unpackMasks(packByteMasks(bytes),8,1,8),bytes);
}
for(let mask=0;mask<16;mask++){
  const bytes=Array.from({length:64},(_,i)=>mask&(1<<(i>>4))?i+1:0);
  assert.deepEqual(packTileMasks(bytes),[mask,...bytes.filter(Boolean)]);
  assert.deepEqual(unpackMasks(packTileMasks(bytes),64,16,4),bytes);
}
for(const [unit,units,pack] of [[1,8,packByteMasks],[16,4,packTileMasks]]){
  assert.deepEqual(pack([]),[]);
  assert.throws(()=>pack([1]));
  assert.throws(()=>pack(Array(unit*units).fill(256)));
  assert.throws(()=>unpackMasks([],unit*units,unit,units));
  assert.throws(()=>unpackMasks([1],unit*units,unit,units));
  assert.throws(()=>unpackMasks([0,0],unit*units,unit,units));
  const multi=Array.from({length:unit*units*13},(_,i)=>i%5?0:i%251+1);
  assert.deepEqual(unpackMasks(pack(multi),multi.length,unit,units),multi);
}
assert.throws(()=>unpackMasks([16],64,16,4));
console.log("PASS: all 256 byte masks, 16 tile masks, multi-block and malformed stream guards");
