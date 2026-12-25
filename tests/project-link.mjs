import { readFileSync, writeFileSync } from 'node:fs'
import { execFileSync } from 'node:child_process'
import { strict as assert } from 'node:assert'
import { webcrypto } from 'node:crypto'
import { studioModule } from './studio.mjs'
if (!globalThis.crypto) globalThis.crypto=webcrypto
const { exchangeProject }=await studioModule('projectLink')
const { frame }=await studioModule('link')
const { projectBackup }=await studioModule('project')
const dir='app/build/host/'
function run(script) {
  writeFileSync(dir+'wire.txt','wait 600\nsysex_log out:wire.bin\n'+script+'wait 100\nexpect store_writes 0\nsysex_log off\n')
  execFileSync(dir+'sol-1_host',[dir+'wire.txt',dir],{stdio:'pipe'})
  const packets=[]
  let bytes=readFileSync(dir+'wire.bin')
  while(bytes.length){
    const n=bytes.indexOf(247)+1
    assert.ok(n)
    packets.push(bytes.subarray(0,n))
    bytes=bytes.subarray(n)
  }
  return packets
}
const wire=b=>'sysex '+Buffer.from(b).toString('hex').match(/../g).join(' ')+'\nwait 25\n'
const get=wire(frame(10,1,[0,0,0,0,0,0,0],3))
assert.equal(run(get).length,0)
const begin='tap GLO\n'
const token=run(begin+get)[0].subarray(12,17)
const project=projectBackup(readFileSync(dir+'project.bin'),1).data
let read='',write=''
for(let off=0;off<project.length;off+=96){
  const i=off/96,args=[i&127,i>>7,...token]
  read+=wire(frame(10,1,args,3))
  write+=wire(frame(11,1,[...args,...Array.from(project.slice(off,off+96)).flatMap(b=>[b&15,b>>4])],3))
}
const replies=run(begin+read+write+'expect events 8\n')
assert.equal(replies.length,312)
assert.ok(replies.every(b=>b[11]===0))
const input=new EventTarget()
const pair={input,output:{send(b){
  const d=Uint8Array.from(replies.shift())
  assert.equal(d[9],b[9])
  d[d.length-2]=(d[d.length-2]+d[8]-b[8])&127
  d[8]=b[8]
  input.dispatchEvent(Object.assign(new Event('midimessage'),{data:d}))
}}}
const signal=new AbortController().signal
const snapshot=await exchangeProject(pair,signal)
await exchangeProject(pair,signal,project,snapshot.revision)
assert.equal(replies.length,0)
assert.equal(run(begin+'turn K1 -5\n'+write.split('wait 25')[0])[0][11],1)
console.log('SLP1 read, RAM upload, permissions and revision conflict verified')
