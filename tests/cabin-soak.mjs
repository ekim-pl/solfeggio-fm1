// SPDX-License-Identifier: MPL-2.0
import assert from 'node:assert/strict'
import { execFileSync } from 'node:child_process'
import { mkdtempSync, readFileSync, rmSync, symlinkSync, writeFileSync } from 'node:fs'
import { devNull } from 'node:os'
import { join } from 'node:path'
import { studioModule } from './studio.mjs'

const { frame, getFrame, parseSessionReport } = await studioModule('link')
const mixed = process.argv.includes('--mixed')
const storm = process.argv.includes('--storm')
const host = 'app/build/host'
const work = mkdtempSync(join(host, 'cabin-soak-'))
const sysex = (bytes) => 'sysex ' + Buffer.from(bytes).toString('hex').match(/../g).join(' ')
const traffic = Array.from({ length: 60 }, (_, i) =>
  `tap HOME
tap ENV
tap ENV
turn K1 ${i % 2 === 0 ? -1 : 1}
${sysex(getFrame(i, 2))}
wait 30000`
).join('\n')

try {
  symlinkSync(devNull, join(work, 'sink'))
  const script = join(work, 'cabin-soak.txt')
  writeFileSync(script, `wait 600
${mixed ? 'turn PRESET 63\nwait 60\ntap SEL\nexpect mask 511' : ''}
tap ENV
tap ENV
turn K1 100
turn K2 100
turn K3 100
${mixed ? 'turn K4 100\nwait 60\nexpect cabin_tones 100' : ''}
turn SELECT 1
wait 60
turn K1 100
turn K2 100
turn K3 100
turn K4 100
turn ALGO 100
wait 60
expect wind 100
expect thunder 100
expect vinyl 100
expect tape 100
expect room 100
${storm ? 'tap SEQ\ntap EDIT\nkey 19 down\nwait 100\nkey 19 up\nexpect point 20\ntap EDIT' : ''}
usb_rec sink
sysex_log out:traffic.bin
tap PLAY
${traffic}
expect cabin_playing 1
expect link 0
expect screen 0
expect store_writes 0
tap PLAY
usb_recstop
tap GLO
${sysex(frame(13, 77, [], 2))}
sysex_log off
tap GLO
peakreset
wait 100
expect playing 0
expect link 0
expect peak_db_max -90
`)
  execFileSync(join(host, 'sol-1_host'), [script, work], { stdio: 'inherit' })
  const bytes = readFileSync(join(work, 'traffic.bin'))
  assert.equal(bytes.length, 123, 'Only the diagnostic request after local Link enable should get a reply')
  const run = parseSessionReport(bytes, 77)
  assert.equal(run.source, 'host')
  assert.ok(run.activeFrames >= 44100 * 1800)
  assert.equal(run.timerEnded, false)
  assert.equal(run.captureBlocks, run.activeBlocks)
  assert.equal(run.linkBlocks, 0)
  assert.equal(run.nineLayerBlocks, mixed ? run.activeBlocks : 0)
  assert.equal(run.allFxBlocks, mixed ? run.activeBlocks : 0)
  assert.equal(run.saturated, false)
  writeFileSync(join(host, storm ? 'storm-soak.json' : mixed ? 'cabin-mix-soak.json' : 'cabin-soak.json'), JSON.stringify(run, null, 2) + '\n')
  console.log(`Cozy Cabin host soak: ${run.activeFrames} frames, ${run.captureBlocks} capture blocks`)
} finally {
  rmSync(work, { recursive: true, force: true })
}
