// SPDX-License-Identifier: MPL-2.0
// Query the real host implementation with the Studio codec, including
// the case where a speaker is connected and audio plays on the panel.
import assert from 'node:assert/strict'
import {execFileSync} from 'node:child_process'
import {readFileSync,writeFileSync,mkdtempSync,rmSync} from 'node:fs'
import {join} from 'node:path'
import {studioModule} from './studio.mjs'

const {frame,parseOutputStatus}=await studioModule('link')
const host='app/build/host'
const work=mkdtempSync(join(host,'output-'))
const request=(id,bad=false)=>{
  const packet=frame(15,id,[],2)
  if (bad) packet[9]^=1
  return 'sysex '+packet.map(x=>x.toString(16).padStart(2,'0')).join(' ')
}
try {
  const script=join(work,'routes.txt')
  writeFileSync(script,`wait 600
sysex_log out:routes.bin
${request(0)}
tap GLO
${request(1,true)}
${request(2)}
tap EDIT
turn K3 1
turn K3 1
turn ALGO 1
press GLO
wait 750
release GLO
wait 60
expect bt_page 1
expect link 1
bta add Speaker
turn K2 1
wait 1100
tap SEL
wait 450
turn K4 1
tap PLAY
${request(3)}
turn K3 -1
${request(4)}
bta drop Speaker
wait 120
${request(5)}
tap PLAY
tap GLO
${request(6)}
expect store_writes 0
sysex_log off
`)
  execFileSync(join(host,'sol-1_host'),[script,work])
  const data=readFileSync(join(work,'routes.bin'))
  assert.equal(data.length,14*4)
  const results=[2,3,4,5].map((id,i)=>parseOutputStatus(data.subarray(i*14,i*14+14),id))
  const off={schema:1,playing:false,autoConnect:false,view:false,dash:false,control:false,bluetoothOutput:false,state:0}
  const connected={schema:1,playing:true,autoConnect:true,view:true,dash:true,control:true,bluetoothOutput:true,state:7}
  assert.deepEqual(results,[off,connected,{...connected,bluetoothOutput:false},{...connected,bluetoothOutput:false,state:10}])
  console.log('Studio and firmware agree on Link gating, VIEW, DASH, BT output, suspended audio and lost link')
} finally { rmSync(work,{recursive:true,force:true}) }
