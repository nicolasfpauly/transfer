// GPL-3.0-or-later. LZMA1 for two fixed OP-1 packages only.
// Replay match choices, never stored literals, to reproduce the reference encoder.
function stream(input,size,plan=null,record=false){
 const enc=!!plan,raw=enc?input:new Uint8Array(size),out=enc?new Uint8Array(15000000):null;
 const choices=record?new Uint8Array(size):null;
 let cursor=17,idx=0,code=0,range=4294967295,low=0,cache=0,pending=1;
 if(enc)out.set(targetHeader);
 else for(let t=0;t<5;t++)code=code*256+input[cursor++];
 function shift(){
  if(low<0xff000000||low>=4294967296){
   let v=cache;
   do {out[cursor++]=v+(low>=4294967296?1:0);v=255}while(--pending);
   cache=(low>>>24);
  }
  pending++;low=(low<<8)>>>0;
 }
 let probs=new Uint16Array(22000).fill(1024);
 function bit(i,b){
  const p=probs[i],cut=i===0?(range>>>1):(range>>>11)*p;
  if(!enc)b=+(code>=cut);
  if(b){
   if(enc)low+=cut;else code-=cut;
   range=i?range-cut:cut;probs[i]=p-(p>>5)
  }else{range=cut;probs[i]=p+((2048-p)>>5)}
  if(range<16777216){
   range*=256;
   if(enc)shift();else code=code*256+input[cursor++];
  }
  return b;
 }
 function tree(base,n,v,reverse=false){
  let k=1,r=0;
  for(let t=0;t<n;t++){
   let s=reverse?t:n-1-t,b=bit(base+k,v>>>s&1);
   k=k*2+b;r+=b*(1<<s)
  }return r
 }
 function length(base,ps,n){
  if(!bit(base,+(n>=8)))return tree(base+2+ps*8,3,n)
  if(!bit(base+1,+(n>=16)))return 8+tree(base+34+ps*8,3,n-8)
  return 16+tree(base+66,8,n-16)
 }
 function put(v){while(v>=128){choices[idx++]=(v&127)|128;v>>>=7}choices[idx++]=v}
 function get(){let v=0,m=1,b;do{b=plan[idx++];v+=m*(b&127);m*=128}while(b&128);return v}
 let pos=0,state=0,reps=[0,0,0,0],next=enc?get():0,last=0;
 const lp=enc||input[4]===102?1:0;
 while(true){
  let ps=pos&3,key=state*4+ps;
  if(!bit(1+key,+(pos===next))){
   if(pos>=size)throw Error('Unexpected literal');
   let base=1600+768*(((pos&lp)<<3)+(pos?raw[pos-1]>>5:0)),k=1,match=state>=7,m=raw[pos-reps[0]-1],v=raw[pos];
   for(let t=7;t>=0;t--){
    let e=m>>t&1,b=bit(base+k+(match?(1+e)*256:0),v>>t&1);
    k=k*2+b;if(e!==b)match=false
   }
   raw[pos++]=k-256;state=state<4?0:state<10?state-3:state-6;continue
  }
  if(record)put(pos-last)
  let tok=enc?get():0,kind=tok%5,len=Math.floor(tok/5)+1,d=0;
  if(!bit(50+state,+(kind!==0))){
   len=length(250,ps,len-2)+2;
   state=state<7?7:10;
   let v=enc?get():0,h=31-Math.clz32(v);
   let slot=tree(930+64*Math.min(3,len-2),6,v<4?v:h*2+((v>>>(h-1))&1));
   d=slot;
   if(slot>=4){
    let count=(slot>>1)-1;
    d=(2+(slot&1))*2**count;
    if(slot<14)d+=tree(1200+d-slot-1,count,v-d,true)
    else{
     for(let i=count-1;i>=4;i--)d+=bit(0,v>>>i&1)*2**i;
     d+=tree(1400,4,v,true)
    }
   }
   reps.pop();reps.unshift(d);kind=0;
  }else{
   if(!bit(64+state,+(kind>1)))kind=1;
   else if(!bit(80+state,+(kind>2)))kind=2;
   else kind=3+bit(96+state,+(kind===4));
   if(kind===1&&!bit(120+key,+(len!==1))){len=1;state=state<7?9:11}
   else {len=length(580,ps,len-2)+2;state=state<7?8:11}
   d=reps[kind-1];if(kind>1){reps.splice(kind-1,1);reps.unshift(d)}
  }
  if(record){put((len-1)*5+kind);if(!kind)put(d)}
  if(d===4294967295)break;
  if(d>=pos||pos+len>size)throw Error('Bad match at '+pos)
  if(!enc)for(let j=0;j<len;j++){raw[pos]=raw[pos-1-d];pos++}
  else pos+=len
  last=pos;if(enc)next=pos+get()
 }
 if(pos!==size)throw Error('Size mismatch')
 if(enc){for(let i=0;i<5;i++)shift();return out.slice(0,cursor)}
 return record?choices.slice(0,idx):raw
}
