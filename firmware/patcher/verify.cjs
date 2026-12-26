const fs=require('fs'),assert=require('assert/strict');
const text=fs.readFileSync('Transfer-2.0.0.html','utf8');
const build=Function(text.split('<script id="engine" type="text/plain">')[1].split('</script>')[0]+';return build')();
(async()=>{let input=fs.readFileSync('../r246.op1');
await assert.rejects(build(input.subarray(0,123)),/unmodified/);
input[2000]^=1;await assert.rejects(build(input),/unmodified/);input[2000]^=1;
let result=await build(input,console.log);assert(fs.readFileSync('../Transfer-2.0.0-HK27.op1').equals(result));console.log('Verified byte for byte')})()
