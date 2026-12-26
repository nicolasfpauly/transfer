const fs=require('fs'),r=n=>fs.readFileSync(n);
eval(r('codec.js').toString()+';global.run=stream')
let stock=r('../r246.op1'),target=r('../Transfer-2.0.0-HK27.op1');
const targetHeader=target.subarray(0,17)
let a=run(stock,26368000);console.log('decode',r('a.raw').equals(a))
let p=run(target,r('b.raw').length,null,true);console.log('trace',p.length)
let b=run(r('b.raw'),r('b.raw').length,p);console.log('encode',target.equals(b),b.length);if(!target.equals(b))throw Error("Encoder mismatch");fs.writeFileSync('plan.gz',require('zlib').gzipSync(p,{level:9}))
