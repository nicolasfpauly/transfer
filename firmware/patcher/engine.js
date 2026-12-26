// SPDX-License-Identifier: GPL-3.0-or-later
const official='c5315218f825f143b415ca554516541898abee843d3a236df0b54c04e1fb13a9';
const expected='__TARGET_SHA__';
async function hash(bytes){
 const d=await crypto.subtle.digest('SHA-256',bytes);
 return Array.from(new Uint8Array(d),x=>x.toString(16).padStart(2,'0')).join('');
}
async function unpack64(data){
 const bytes=Uint8Array.from(atob(data),c=>c.charCodeAt(0));
 return new Uint8Array(await new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer());
}
async function build(input,progress){
 const wrong='Choose the unmodified OP-1 original R246 file (op1_246.op1).';
 if(input.length!==13039128||await hash(input)!==official)throw Error(wrong);
 progress(12,'Unpacking R246');
 const a=stream(input,26368000),b=new Uint8Array(__RAW_LEN__);
 progress(35,'Applying Transfer 2.0.0');
 const patch=await unpack64(delta64),v=new DataView(patch.buffer);
 let i=0,j=0;
 function word(){let w=v.getUint32(i,true);i+=4;return w}
 while(i<patch.length){
  let n=word();b.set(patch.subarray(i,i+n),j);i+=n;j+=n;
  if(i===patch.length)break;
  let from=word(),count=word();b.set(a.subarray(from,from+count),j);j+=count
 }
 if(j!==b.length)throw Error('Incomplete patch');
 const dest=new DataView(b.buffer);
 for(let [offset,target,ranges] of jobs){
  for(let [start,end,fade] of ranges){
   b.set(a.subarray(offset+2*start,offset+2*(end+1)),target);
   target+=2*(end-start+1);
   if(fade&&end-start+1>64)for(let k=0;k<64;k++){
    const at=target-128+k*2;
    dest.setInt16(at,Math.round(dest.getInt16(at,true)*(63-k)/63),true)
   }
  }
 }
 if(await hash(b)!=='__RAW_SHA__')throw Error('Package check failed');
 progress(60,'Packing the firmware');
 const out=stream(b,b.length,await unpack64(plan64));
 progress(95,'Checking the final SHA-256');
 if(await hash(out)!==expected)throw Error('Firmware check failed');
 return out;
}
