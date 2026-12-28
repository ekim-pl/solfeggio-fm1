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
// Interrupt a half-written image. A late chunk must never complete it.
const packets=write.trim().split(/(?=sysex )/)
for (const interruption of ['usb unplug\nwait 50\nusb plug\n','wait 3100\n',
  'tap GLO\ntap GLO\n','tap PLAY\nwait 50\ntap PLAY\n']) {
  const out=run(begin+packets.slice(0,78).join('')+interruption+packets[78]+'expect events 0\n')
  assert.equal(out.at(-1)[11],1,interruption)
}
const damaged=Uint8Array.from(project)
damaged[500]^=1
const badPart=wire(frame(11,1,[5,0,...token,...Array.from(damaged.slice(480,576)).flatMap(b=>[b&15,b>>4])],3))
assert.equal(run(begin+write.replace(packets[5],badPart)+'expect events 0\n').at(-1)[11],3)
assert.equal(run(begin+packets[0]+get)[1][11],2)
assert.equal(run(begin+get+get)[1][11],2)
const reads=read.trim().split(/(?=sysex )/)
assert.equal(run(begin+reads.slice(0,-1).join('')+'turn K1 -5\n'+reads.at(-1))[155][11],1)
console.log('Transfer timeout, USB loss, playback, collision, corruption and local edits OK')

const dashboard = wire([240,125,83,79,76,68,1,1,79,247])
const concurrent = run(begin+'tap EDIT\nturn K3 1\nturn ALGO 1\nwait 150\n'+
  get+'wait 150\n'+dashboard+'wait 3100\n'+dashboard)
assert.deepEqual(concurrent.map(packet=>packet.length),[211,236])
console.log('Dashboard defers to active project read and resumes after timeout')

// Send an actual Composer project and read the complete snapshot back from RAM.
const composition=projectBackup(readFileSync(dir+'composer.bin'),1).data
let upload=''
for(let off=0;off<composition.length;off+=96){
  const i=off/96, data=Array.from(composition.slice(off,off+96)).flatMap(b=>[b&15,b>>4])
  upload+=wire(frame(11,1,[i&127,i>>7,...token,...data],3))
}
const revision=run(begin+upload).at(-1).subarray(12,17)
let readBack=''
for(let i=0;i<156;i++) readBack+=wire(frame(10,1,[i&127,i>>7,...revision],3))
const roundTrip=run(begin+upload+'expect project_mode 4\nexpect audible 33280\n'+readBack)
assert.equal(roundTrip.length,312)
assert.ok(roundTrip.every(b=>b[11]===0))
const returned=Uint8Array.from(roundTrip.slice(156).flatMap(packet=>{
  const nibbles=packet.subarray(17,-2)
  return Array.from({length:nibbles.length/2},(_,i)=>nibbles[2*i]+16*nibbles[2*i+1])
}))
const mismatch=returned.findIndex((byte,i)=>composition[i]!==byte)
assert.equal(mismatch,-1,'Composer snapshot changed at byte '+mismatch)
console.log('Composer project survived a full Studio Link write/read byte for byte')
